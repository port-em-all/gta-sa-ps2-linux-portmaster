// play.exe: starts the game on Windows. The first time it makes the game's files, in the folder game, from the image (.iso
// or .chd) of the player's PlayStation 2 disc: one in this folder, or one that the player chooses. The files of the PC
// version can be copied into game instead. The same as play.sh on Linux. The log of the last start: log.txt
// What is special about a game: its package/windows/game.h
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
static fs::path gFolder;	// the package's folder

// Starts a program of this folder without a console, in the folder IN; what it prints goes to a file
static HANDLE start(const std::wstring &program, const std::vector<std::wstring> &arguments, const wchar_t *log, const fs::path &in = gFolder);
static bool addFiles();	// the additions of the project to the PC version, from gamefiles to game
static bool fromDisc();	// are the game's files made from the disc?
static bool addSettings(const fs::path &to, const wchar_t *defaults, const char *known, const char *more = "");	// unless KNOWN is in TO

// Has TITLE, DISC (its name for people), DISC_ID, FILES_MB (what the import writes), NEEDS, IMPORT (more arguments for
// ps2import), prepare() and play()
#include "game.h"

static int say(const std::wstring &s, UINT icon) { return MessageBoxW(nullptr, s.c_str(), TITLE, icon | MB_SETFOREGROUND); }

static std::string
read(const fs::path &p)
{
	std::ifstream f(p, std::ios::binary);
	return std::string((std::istreambuf_iterator<char>(f)), {});
}
static std::wstring
lastLines(const fs::path &p, size_t bytes)
{
	std::string s = read(p);
	if(s.size() > bytes) s.erase(0, s.size() - bytes);
	std::wstring w(s.size(), 0);
	w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()));
	return w;
}

static HANDLE
start(const std::wstring &program, const std::vector<std::wstring> &arguments, const wchar_t *log, const fs::path &in)
{
	SECURITY_ATTRIBUTES inherit = { sizeof(inherit), nullptr, TRUE };
	HANDLE out = CreateFileW((gFolder / log).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, 0, nullptr);
	std::wstring line = L"\"" + (gFolder / program).wstring() + L"\"";
	for(const std::wstring &a : arguments) line += L" \"" + a + L"\"";	// no quotation marks in names, no \ at the end
	STARTUPINFOW s = { sizeof(s) };
	s.dwFlags = STARTF_USESTDHANDLES;
	s.hStdOutput = s.hStdError = out;
	PROCESS_INFORMATION p = {};
	const BOOL good = CreateProcessW((gFolder / program).c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, in.c_str(), &s, &p);
	CloseHandle(out);
	if(!good) return nullptr;
	CloseHandle(p.hThread);
	return p.hProcess;
}
static DWORD
wait(HANDLE process)
{
	DWORD code = 1;
	if(process == nullptr) return code;
	WaitForSingleObject(process, INFINITE);
	GetExitCodeProcess(process, &code);
	CloseHandle(process);
	return code;
}

static bool fromDisc() { return read(gFolder / L"game/additions.txt").compare(0, 9, "made from") == 0; }

static bool
addFiles()	// once for each version of the package
{
	std::error_code e;
	const fs::path from = gFolder / L"gamefiles", to = gFolder / L"game";
	std::vector<std::pair<std::wstring, uint64_t>> files;
	for(auto &f : fs::recursive_directory_iterator(from, e))
		if(f.is_regular_file(e)) files.push_back({ fs::relative(f.path(), from, e).wstring(), f.file_size(e) });
	std::sort(files.begin(), files.end());
	uint64_t sum = 14695981039346656037u;	// FNV-1a
	for(auto &[name, size] : files){
		for(wchar_t c : name) sum = (sum ^ c) * 1099511628211u;
		sum = (sum ^ size) * 1099511628211u;
	}
	const std::string list = std::to_string(sum);
	if(read(to / L"additions.txt") == list) return true;
	for(auto &[name, size] : files){
		fs::create_directories((to / name).parent_path(), e);
		SetFileAttributesW((to / name).c_str(), FILE_ATTRIBUTE_NORMAL);	// files copied from a CD can be read-only
		if(!CopyFileW((from / name).c_str(), (to / name).c_str(), FALSE)) return false;
	}
	std::ofstream f(to / L"additions.txt", std::ios::binary);
	f << list;
	f.close();
	return !f.fail();
}

static bool
addSettings(const fs::path &to, const wchar_t *defaults, const char *known, const char *more)
{
	if(read(to).find(known) != std::string::npos) return true;
	std::ofstream f(to, std::ios::app);
	f << read(gFolder / defaults) << more;
	f.close();
	return !f.fail();
}

static bool
complete()
{
	std::error_code e;
	for(const wchar_t *name : NEEDS)
		if(!fs::is_regular_file(gFolder / L"game" / name, e)) return false;
	return true;
}

static std::string
discId(const fs::path &image)
{
	if(wait(start(L"ps2disc.exe", { L"id", image.wstring() }, L"import.txt")) != 0) return "";
	const std::string id = read(gFolder / L"import.txt");
	return id.substr(0, id.find_first_of("\r\n"));
}
static bool
isImage(const fs::path &p)
{
	return _wcsicmp(p.extension().c_str(), L".iso") == 0 || _wcsicmp(p.extension().c_str(), L".chd") == 0;
}

static fs::path
findImage()	// any name will do: the disc says itself which one it is
{
	std::error_code e;
	for(auto &f : fs::directory_iterator(gFolder, e))
		if(f.is_regular_file(e) && isImage(f.path()) && discId(f.path()) == DISC_ID) return f.path();
	const std::wstring title = std::wstring(L"Choose the image of your disc: ") + DISC;
	if(say(std::wstring(L"The game needs the files of your own copy.\n\nPlayStation 2: press OK and choose the image (.iso or .chd) of your disc: ") +
		DISC + L".\n\nPC version: press Cancel, copy all files of the installed game into this folder, then start again:\n\n" +
		(gFolder / L"game").wstring(), MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) return {};
	while(true){
		wchar_t name[4096] = L"";
		OPENFILENAMEW o = { sizeof(o) };
		o.lpstrFilter = L"PlayStation 2 disc (*.iso, *.chd)\0*.iso;*.chd\0";
		o.lpstrTitle = title.c_str();
		o.lpstrFile = name;
		o.nMaxFile = 4096;
		o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER;
		if(!GetOpenFileNameW(&o)) return {};
		const std::string id = discId(name);
		if(id == DISC_ID) return name;
		say(std::wstring(L"This can't be used:\n\n") + name + L"\n\n" + (id.empty() ? L"" : L"It's another disc: ") + lastLines(gFolder / L"import.txt", 300) +
			L"\n\nThe game needs this one: " + DISC, MB_ICONWARNING);
	}
}

static bool
import()
{
	std::error_code e;
	const fs::path to = gFolder / L"unfinished";
	fs::remove_all(to, e);	// an import that was interrupted
	const fs::path image = findImage();
	if(image.empty()) return false;
	const fs::space_info room = fs::space(gFolder, e);
	if(!e && room.available < (FILES_MB + 100) << 20){
		say(L"Not enough free space. The game needs " + std::to_wstring(FILES_MB + 100) + L" MB on the drive of this folder:\n\n" + gFolder.wstring(), MB_ICONWARNING);
		return false;
	}
	IProgressDialog *dialog = nullptr;
	CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IProgressDialog, (void**)&dialog);
	if(dialog){
		dialog->SetTitle(TITLE);
		dialog->SetLine(1, L"Preparing the game from your disc. This is done once.", FALSE, nullptr);
		dialog->SetLine(2, image.c_str(), TRUE, nullptr);
		dialog->StartProgressDialog(nullptr, nullptr, PROGDLG_NORMAL | PROGDLG_AUTOTIME | PROGDLG_NOMINIMIZE, nullptr);
	}
	std::vector<std::wstring> arguments = { image.wstring(), to.wstring() };
	arguments.insert(arguments.end(), IMPORT.begin(), IMPORT.end());
	HANDLE process = start(L"ps2import.exe", arguments, L"import.txt");
	bool cancelled = false;
	while(process && WaitForSingleObject(process, 300) == WAIT_TIMEOUT){
		uint64_t made = 0;
		for(fs::recursive_directory_iterator i(to, e), end; !e && i != end; i.increment(e)){
			std::error_code e2;
			if(!i->is_regular_file(e2)) continue;
			const uint64_t size = i->file_size(e2);
			if(!e2) made += size;	// else the file has just been renamed
		}
		e.clear();
		if(!dialog) continue;
		dialog->SetProgress64(std::min(made >> 20, FILES_MB), FILES_MB);
		if(dialog->HasUserCancelled() && !cancelled){
			cancelled = true;
			TerminateProcess(process, 1);
		}
	}
	bool good = wait(process) == 0 && !cancelled;
	if(good){
		std::ofstream f(to / L"additions.txt", std::ios::binary);
		f << "made from the PlayStation 2's disc\n";
		f.close();
		good = !f.fail() && wait(start(L"ps2disc.exe", { L"put", to.wstring(), (gFolder / L"game").wstring(), L"data" }, L"import.txt")) == 0;
	}
	if(dialog){
		dialog->StopProgressDialog();
		dialog->Release();
	}
	if(good){
		say(L"The game is ready. The disc image isn't needed any more, you can delete it.", MB_ICONINFORMATION);
		return true;
	}
	fs::remove_all(to, e);
	if(!cancelled) say(L"The game's files could not be made:\n\n" + lastLines(gFolder / L"import.txt", 500), MB_ICONERROR);
	return false;
}

int WINAPI
wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	wchar_t self[4096];
	GetModuleFileNameW(nullptr, self, 4096);
	gFolder = fs::path(self).parent_path();
	SetCurrentDirectoryW(gFolder.c_str());
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	std::error_code e;
	const fs::path test = gFolder / L"cache" / L".test";
	fs::create_directories(gFolder / L"cache", e);
	fs::create_directories(gFolder / L"game", e);
	if(!std::ofstream(test)){
		say(L"This folder can't be written to. Move the game to another one, for example on the desktop:\n\n" + gFolder.wstring(), MB_ICONWARNING);
		return 1;
	}
	fs::remove(test, e);
	if(!complete() && !import()) return 1;
	if(!prepare()){
		say(L"The game's files could not be prepared. Is there room, and can this folder be written to?\n\n" + (gFolder / L"game").wstring(), MB_ICONERROR);
		return 1;
	}
	fs::remove(gFolder / L"log-before.txt", e);
	fs::rename(gFolder / L"log.txt", gFolder / L"log-before.txt", e);
	const ULONGLONG from = GetTickCount64();
	const DWORD code = wait(play());
	if(code != 0 && GetTickCount64() - from < 15000)
		say(L"The game could not start. If this is about Vulkan, a new driver for your graphics card may help. The end of log.txt:\n\n" + lastLines(gFolder / L"log.txt", 500), MB_ICONERROR);
	return code;
}
