// ps2disc: reads the player's own PlayStation 2 disc image (.iso or .chd) for the GTA ports. The image is only read.
//
//	ps2disc id DISC                         prints which disc it is, for example SLUS_214.23
//	ps2disc files DISC FOLDER [SKIP..]      the disc's files into a new folder, without the folders SKIP
//	ps2disc put FOLDER TARGET LAST          moves what is in FOLDER into TARGET, the entry LAST at the end:
//	                                        while it's missing, the game isn't complete
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include <strings.h>
#include <unistd.h>
#ifdef _WIN32
static void sync() {}
#endif
#include "image.h"

namespace fs = std::filesystem;
typedef std::vector<uint8_t> Bytes;
constexpr uint64_t SECTOR = 2048;

[[noreturn]] static void fail(const std::string &s) { throw std::runtime_error(s); }

struct File { std::string path; uint64_t at; uint32_t size; fs::path source; };

struct Disc
{
	DiscFile image;
	std::vector<File> files;
	bool folderMode = false;
	std::vector<std::pair<uint64_t, size_t>> ranges; // folder mode: synthetic sector offsets of files
	uint64_t nextAt = 0;
	std::ifstream folderIn;
	fs::path folderInPath;

	explicit Disc(const char *name) : image(name, std::ios::binary)
	{
		if(fs::is_directory(name)){
			folderMode = true;
			scanFolder(name, "", 0);
			std::sort(ranges.begin(), ranges.end(), [](const auto &a, const auto &b){ return a.first < b.first; });
			return;
		}
		if(!image) fail("the disc image can't be opened, or is incomplete");
		Bytes d = read(16*SECTOR, SECTOR);
		if(memcmp(&d[1], "CD001", 5) != 0) fail("this isn't a disc image (.iso or .chd)");
		walk(number(d, 156+2), number(d, 156+10), "", 0);
	}
	static uint32_t number(const Bytes &b, size_t p) { return b[p] | b[p+1]<<8 | b[p+2]<<16 | (uint32_t)b[p+3]<<24; }

	// A folder with the disc's extracted files: names become lower case with /, each file at a synthetic
	// sector-aligned offset (nothing is written; read() reads the file's own bytes through it).
	void scanFolder(const fs::path &dir, const std::string &prefix, int depth)
	{
		if(depth > 8) fail("the disc folder is too deep");
		std::vector<fs::directory_entry> entries;
		for(const auto &e : fs::directory_iterator(dir)) entries.push_back(e);
		std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b){
			return a.path().filename().string() < b.path().filename().string();
		});
		for(const auto &e : entries){
			std::string name = e.path().filename().string();
			if(name.empty() || name[0] == '.') continue;
			std::string key = name.substr(0, name.find(';'));
			for(char &c : key) c = char(tolower((unsigned char)c));
			if(key.empty() || key.find_first_of("/\\:\0", 4) != std::string::npos)
				fail("a file in the disc folder has an invalid name");
			if(e.is_directory()){
				scanFolder(e.path(), prefix + key + "/", depth + 1);
			}else if(e.is_regular_file()){
				const uint64_t size = fs::file_size(e.path());
				if(size > 0xffffffffull) fail("a file in the disc folder is too big");
				const size_t index = files.size();
				files.push_back({prefix + key, nextAt, uint32_t(size), e.path()});
				ranges.emplace_back(nextAt, index);
				nextAt += (size + SECTOR - 1) / SECTOR * SECTOR;
			}
		}
	}

	void read(uint64_t at, uint8_t *to, size_t size)
	{
		if(folderMode){
			if(size == 0) return;
			const auto it = std::upper_bound(ranges.begin(), ranges.end(), at,
				[](uint64_t a, const std::pair<uint64_t, size_t> &r){ return a < r.first; });
			if(it == ranges.begin()) fail("the disc folder is incomplete");
			const File &f = files[std::prev(it)->second];
			if(at < f.at || size > f.at + f.size - at) fail("the disc folder is incomplete");
			if(folderInPath != f.source){
				folderIn.close();
				folderIn.clear();
				folderIn.open(f.source, std::ios::binary);
				if(!folderIn) fail("can't open " + f.source.string());
				folderInPath = f.source;
			}
			folderIn.clear();
			folderIn.seekg(std::streamoff(at - f.at));
			folderIn.read(reinterpret_cast<char *>(to), std::streamsize(size));
			if(size_t(folderIn.gcount()) != size) fail("the disc folder is incomplete");
			return;
		}
		image.clear();
		image.seekg(at);
		image.read((char*)to, size);
		if((size_t)image.gcount() != size) fail("the disc image is damaged or incomplete");
	}
	Bytes read(uint64_t at, size_t size) { Bytes b(size); read(at, b.data(), size); return b; }

	void walk(uint32_t sector, uint32_t size, const std::string &path, int depth)
	{
		if(depth > 8 || size > 16<<20) fail("this isn't a valid disc image");
		Bytes d = read(sector*SECTOR, size);
		for(size_t p = 0; p < d.size();){
			size_t len = d[p];
			if(len == 0){	// entries don't cross sectors
				p = (p/SECTOR + 1)*SECTOR;
				continue;
			}
			if(len < 34 || p+len > d.size() || 33u+d[p+32] > len) fail("this isn't a valid disc image");
			std::string n((char*)&d[p+33], d[p+32]);
			uint32_t at = number(d, p+2), l = number(d, p+10);
			bool folder = d[p+25] & 2;
			p += len;
			if(n == std::string(1, '\0') || n == "\1") continue;
			n = n.substr(0, n.find(';'));
			// names become paths below: only plain ones
			if(n.empty() || n == "." || n == ".." || n.find_first_of("/\\:") != std::string::npos || n.find('\0') != std::string::npos)
				fail("a file on the disc has an invalid name");
			if(folder) walk(at, l, path+n+"/", depth+1);
			else files.push_back({ path+n, at*SECTOR, l });
		}
	}

	std::string id()
	{
		for(const File &f : files){
			if(strcasecmp(f.path.c_str(), "SYSTEM.CNF") != 0) continue;
			Bytes b = read(f.at, std::min<uint32_t>(f.size, 4096));
			std::string s(b.begin(), b.end());
			size_t boot = s.find("BOOT2"), from = boot == s.npos ? boot : s.find('\\', boot), to = from == s.npos ? from : s.find(';', from);
			if(to == s.npos || to-from > 32) break;
			s = s.substr(from+1, to-from-1);
			for(char c : s) if(!isalnum((unsigned char)c) && c != '_' && c != '.') fail("this isn't a PlayStation 2 disc");
			return s;
		}
		fail("this isn't a PlayStation 2 disc");
	}
};

static void
extract(Disc &disc, const fs::path &out, char **skip, int numSkip)
{
	if(fs::exists(out) && !fs::is_empty(out)) fail(out.string() + " isn't empty");
	Bytes buffer(4<<20);
	for(const File &f : disc.files){
		bool wanted = true;
		for(int i = 0; i < numSkip; i++)
			if(strncasecmp(f.path.c_str(), skip[i], strlen(skip[i])) == 0 && f.path[strlen(skip[i])] == '/') wanted = false;
		if(!wanted) continue;
		fs::path to = out/f.path;
		fs::create_directories(to.parent_path());
		FILE *o = fopen(to.string().c_str(), "wb");
		if(o == nullptr) fail("can't write " + to.string());
		setvbuf(o, nullptr, _IONBF, 0);
		bool good = true;
		for(uint32_t done = 0; good && done < f.size;){
			size_t n = std::min<size_t>(buffer.size(), f.size-done);
			disc.read(f.at+done, buffer.data(), n);
			good = fwrite(buffer.data(), 1, n, o) == n;
			done += n;
		}
		good = fclose(o) == 0 && good;
		if(!good) fail("can't write " + to.string() + " (no room left?)");
	}
}

static void
put(const fs::path &from, const fs::path &to)
{
	if(fs::is_directory(from) && fs::is_directory(to)){
		std::vector<fs::path> names;
		for(auto &e : fs::directory_iterator(from)) names.push_back(e.path().filename());
		for(auto &n : names) put(from/n, to/n);
		fs::remove(from);
	}else
		fs::rename(from, to);
}

int
main(int argc, char *argv[])
{
	std::string what = argc > 1 ? argv[1] : "";
	try{
		if(what == "id" && argc == 3){
			printf("%s\n", Disc(argv[2]).id().c_str());
		}else if(what == "files" && argc >= 4){
			Disc disc(argv[2]);
			extract(disc, argv[3], argv+4, argc-4);
		}else if(what == "put" && argc == 5){
			fs::path from(argv[2]), to(argv[3]), last(argv[4]);
			if(!fs::exists(from/last)) fail((from/last).string() + " is missing");
			fs::create_directories(to);
			sync();	// all of it is on the card before anything looks complete
			std::vector<fs::path> names;
			for(auto &e : fs::directory_iterator(from)) if(e.path().filename() != last) names.push_back(e.path().filename());
			for(auto &n : names) put(from/n, to/n);
			sync();
			put(from/last, to/last);
			fs::remove(from);
			sync();
		}else{
			fprintf(stderr, "Usage: %s id DISC | files DISC NEW_FOLDER [SKIP...] | put FOLDER TARGET LAST\nDISC is an .iso, a .chd, or a folder of the disc's files.\n", argv[0]);
			return 2;
		}
	}catch(const std::exception &e){
		fprintf(stderr, "Error: %s\n", e.what());
		return 1;
	}
	return 0;
}
