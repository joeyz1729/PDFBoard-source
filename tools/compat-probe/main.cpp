// Developer-only, native Windows loader probe. No Qt initialization or user data.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>
#include <io.h>
#include <fcntl.h>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <map>

int wmain(int argc, wchar_t** argv)
{
    _setmode(_fileno(stdout), _O_U8TEXT);
    _setmode(_fileno(stderr), _O_U8TEXT);
    if (argc != 3) {
        std::fwprintf(stderr, L"Usage: CompatLoaderProbe <absolute runtime directory> <relative DLL>\n"
                             L"   or: CompatLoaderProbe --system-exports <ASCII import list>\n");
        return 2;
    }
    // This mode checks imports against the guest's actual system DLL exports.
    // It never searches application directories or executes application code.
    if (std::wstring(argv[1]) == L"--system-exports") {
        std::ifstream input{std::filesystem::path(argv[2])};
        if (!input) return 2;
        std::map<std::string, HMODULE> libraries;
        unsigned checked = 0, missing = 0;
        std::string line;
        while (std::getline(input, line)) {
            std::istringstream row(line);
            std::string dll, symbol, extra;
            if (!(row >> dll >> symbol) || (row >> extra)
                || dll.find_first_of("/\\:") != std::string::npos) {
                std::fwprintf(stderr, L"Invalid import-list row.\n");
                return 2;
            }
            auto found = libraries.find(dll);
            if (found == libraries.end())
                found = libraries.emplace(dll, LoadLibraryExA(dll.c_str(), nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)).first;
            ++checked;
            if (!found->second || !GetProcAddress(found->second, symbol.c_str())) {
                ++missing;
                std::wprintf(L"MISSING=%hs!%hs\n", dll.c_str(), symbol.c_str());
            }
        }
        for (const auto& library : libraries)
            if (library.second) FreeLibrary(library.second);
        std::wprintf(L"CHECKED=%u\nMISSING_COUNT=%u\n", checked, missing);
        return !checked ? 2 : missing ? 1 : 0;
    }
    const std::wstring root(argv[1]);
    const std::wstring relative(argv[2]);
    if (root.size() < 3 || root[1] != L':' || (root[2] != L'\\' && root[2] != L'/')
        || relative.find(L"..") != std::wstring::npos || relative.find(L':') != std::wstring::npos
        || relative.empty() || relative.front() == L'\\' || relative.front() == L'/') {
        std::fwprintf(stderr, L"Expected absolute local runtime and relative DLL path.\n");
        return 2;
    }
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    using RtlGetVersion = LONG (WINAPI*)(OSVERSIONINFOW*);
    const auto getVersion = reinterpret_cast<RtlGetVersion>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
    if (!getVersion || getVersion(&version) != 0) return 3;
    std::wprintf(L"OS=%lu.%lu.%lu\nARCH=x64\nRUNTIME=%ls\nDLL=%ls\n",
                 version.dwMajorVersion, version.dwMinorVersion, version.dwBuildNumber,
                 root.c_str(), relative.c_str());
    if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)) return 4;
    const auto cookie = AddDllDirectory(root.c_str());
    if (!cookie) return 4;
    const std::wstring path = root + L"\\" + relative;
    const auto module = LoadLibraryExW(path.c_str(), nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    const DWORD error = module ? ERROR_SUCCESS : GetLastError();
    std::wprintf(L"LOAD_ERROR=%lu\n", error);
    if (!module) {
        wchar_t message[2048]{};
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, error, 0, message, 2048, nullptr);
        std::wprintf(L"LOAD_MESSAGE=%ls\n", message);
    }
    if (module) FreeLibrary(module);
    RemoveDllDirectory(cookie);
    return module ? 0 : 1;
}
