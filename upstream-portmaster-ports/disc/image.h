// image.h: a disc image of the player's, .iso or .chd, read like a std::ifstream of its 2048 byte sectors. ps2disc uses
// it, and the games' ps2import when add.sh builds them. A .chd is unpacked with libchdr, by several threads at once.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <thread>
#include <vector>
#include "libchdr/include/libchdr/chd.h"

class DiscFile
{
	static constexpr uint64_t SECTOR = 2048;
	std::ifstream iso;
	std::vector<chd_file*> chd;	// one for each thread
	uint32_t hunkBytes = 0, stride = 0, start = 0, perHunk = 0;	// a hunk has sectors of `stride` bytes, the data at `start`
	uint64_t size = 0, at = 0;
	std::streamsize got = 0;
	bool bad = false;
	std::vector<uint8_t> last;	// the hunk that was read last
	int64_t lastHunk = -1;

	bool hunk(chd_file *c, uint32_t n, std::vector<uint8_t> &to)
	{
		to.resize(hunkBytes);
		return chd_read(c, n, to.data()) == CHDERR_NONE;
	}
	// the bytes of hunk n that belong to [at, at+size)
	void take(const std::vector<uint8_t> &h, uint32_t n, uint8_t *to, uint64_t from, uint64_t bytes)
	{
		for(uint32_t i = 0; i < perHunk; i++){
			uint64_t s = ((uint64_t)n*perHunk + i)*SECTOR, a = std::max(s, from), b = std::min(s+SECTOR, from+bytes);
			if(a < b) memcpy(to + (a-from), &h[i*stride + start + (a-s)], b-a);
		}
	}
	bool open(const std::filesystem::path &p)
	{
		unsigned threads = std::max(1u, std::min(std::thread::hardware_concurrency(), 4u));
		for(unsigned i = 0; i < threads; i++){
			chd_file *c;
			if(chd_open(p.string().c_str(), CHD_OPEN_READ, nullptr, &c) != CHDERR_NONE) return false;
			chd.push_back(c);
		}
		const chd_header *h = chd_get_header(chd[0]);
		hunkBytes = h->hunkbytes;
		// made as a DVD (2048), or as a CD with one track of data: its sectors are 2352 bytes and 96 more
		for(uint32_t s : { 2048u, 2448u }) for(uint32_t o : { 0u, 16u, 24u }){
			if(hunkBytes == 0 || hunkBytes%s || o+SECTOR > s) continue;
			uint32_t n = hunkBytes/s;
			if(!hunk(chd[0], 16/n, last)) return false;
			if(memcmp(&last[16%n*s + o + 1], "CD001", 5) != 0) continue;
			stride = s; start = o; perHunk = n;
			size = h->logicalbytes/s*SECTOR;
			lastHunk = 16/n;
			return true;
		}
		return false;
	}
public:
	DiscFile(const std::filesystem::path &p, std::ios::openmode) : iso(p, std::ios::binary)
	{
		char magic[8];
		if(!iso || !iso.read(magic, 8) || memcmp(magic, "MComprHD", 8) != 0) return;
		iso.close();
		iso.setstate(std::ios::failbit);
		bad = !open(p);
	}
	DiscFile(const DiscFile&) = delete;
	~DiscFile() { for(chd_file *c : chd) chd_close(c); }
	bool operator!() const { return chd.empty() ? !iso : bad; }
	void clear() { if(chd.empty()) iso.clear(); }
	void seekg(uint64_t to) { if(chd.empty()) iso.seekg(to); else at = to; }
	std::streamsize gcount() const { return chd.empty() ? iso.gcount() : got; }
	void read(char *to, std::streamsize wanted)
	{
		if(chd.empty()){
			iso.read(to, wanted);
			return;
		}
		got = 0;
		if(bad || wanted <= 0 || at >= size) return;
		uint64_t bytes = std::min<uint64_t>(wanted, size-at), each = perHunk*SECTOR;
		uint32_t first = at/each, end = (at+bytes-1)/each + 1;
		std::atomic<uint32_t> next(first);
		std::atomic<bool> good(true);
		auto work = [&](chd_file *c, std::vector<uint8_t> &h, bool keep) {
			for(uint32_t n; good && (n = next++) < end;){
				if(!(keep && lastHunk == n)){
					if(!hunk(c, n, h)){
						if(keep) lastHunk = -1;
						good = false;
						return;
					}
					if(keep) lastHunk = n;
				}
				take(h, n, (uint8_t*)to, at, bytes);
			}
		};
		std::vector<std::thread> pool;
		std::vector<std::vector<uint8_t>> own(chd.size());
		if(end-first >= 16)
			for(size_t i = 1; i < chd.size(); i++) pool.emplace_back(work, chd[i], std::ref(own[i]), false);
		work(chd[0], last, true);
		for(std::thread &t : pool) t.join();
		if(!good) return;	// nothing: the image is damaged or incomplete
		got = bytes;
		at += bytes;
	}
};
