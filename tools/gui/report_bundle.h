#pragma once

// Local, bounded log collection. No process inspection, game launch or DLL load.
#include <windows.h>
#include <string>
#include <vector>

namespace frgui {
struct ReportContext {
    std::wstring version, exe, dll, guiLog, runtime, nativeLog, gameDir, capture, outputDirectory;
    DWORD guiPid = 0, gamePid = 0, logError = 0;
    int targetFps = 0;
    unsigned groups = 0;
    bool chassis = false, scroll = false, effects = false, recorder = false;
};
struct ReportResult { std::wstring path; DWORD error = 0; unsigned files = 0, missing = 0, truncated = 0; };

inline bool write_all(HANDLE file, const void* data, DWORD count, DWORD& error) {
    const char* p = (const char*)data;
    while (count) {
        DWORD n = 0;
        if (!WriteFile(file, p, count, &n, NULL) || !n) {
            error = GetLastError(); if (!error) error = ERROR_WRITE_FAULT;
            return false;
        }
        count -= n; p += n;
    }
    return true;
}
inline bool write_text(HANDLE file, const std::wstring& text, DWORD& error) {
    if (text.empty()) return true;
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), NULL, 0, NULL, NULL);
    if (!n) { error = GetLastError(); return false; }
    std::vector<char> utf8(n);
    if (WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), utf8.data(), n, NULL, NULL) != n) {
        error = GetLastError(); return false;
    }
    return write_all(file, utf8.data(), n, error);
}
inline std::wstring number(unsigned n) { return std::to_wstring(n); }
inline std::wstring join(const std::wstring& dir, const std::wstring& name) { return dir + L"\\" + name; }
inline bool has_log_suffix(const std::wstring& name) {
    return name.size() >= 4 && _wcsicmp(name.c_str() + name.size() - 4, L".log") == 0;
}
inline bool is_game_log(const std::wstring& name, DWORD pid) {
    if (!pid || !has_log_suffix(name)) return false;
    const std::wstring end = L"-" + number(pid) + L".log";
    if (name.compare(0, 9, L"framelab-") == 0)
        return name.size() >= end.size() && name.compare(name.size()-end.size(), end.size(), end) == 0;
    return name.compare(0,(L"crash-"+number(pid)+L"-").size(),L"crash-"+number(pid)+L"-")==0 ||
           name.compare(0,(L"snapshot-"+number(pid)+L"-").size(),L"snapshot-"+number(pid)+L"-")==0;
}
inline void add_unique(std::vector<std::wstring>& paths, const std::wstring& path) {
    if (path.empty()) return;
    for (const auto& p : paths) if (_wcsicmp(p.c_str(), path.c_str()) == 0) return;
    paths.push_back(path);
}
inline DWORD complete_utf8_prefix(const char* bytes,DWORD n) {
    if(!n) return 0;
    DWORD start=n-1;
    while(start && ((unsigned char)bytes[start]&0xC0)==0x80) --start;
    const unsigned char c=(unsigned char)bytes[start];
    const unsigned width=c<0x80 ? 1 : c>=0xF0 ? 4 : c>=0xE0 ? 3 : c>=0xC0 ? 2 : 1;
    return n-start<width ? start : n;
}

inline bool append_log(HANDLE output, const std::wstring& path, ReportResult& result) {
    if (!write_text(output, L"\r\n======== FILE: " + path + L" ========\r\n", result.error)) return false;
    const DWORD attr = GetFileAttributesW(path.c_str());
    HANDLE input = INVALID_HANDLE_VALUE;
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
        input = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    LARGE_INTEGER size;
    if (input == INVALID_HANDLE_VALUE || !GetFileSizeEx(input, &size)) {
        const DWORD why = attr!=INVALID_FILE_ATTRIBUTES && (attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))
            ? ERROR_CANT_ACCESS_FILE : GetLastError();
        if (input != INVALID_HANDLE_VALUE) CloseHandle(input);
        ++result.missing;
        return write_text(output, L"[MISSING/UNREADABLE] error=" + number(why) + L"\r\n", result.error);
    }
    const LONGLONG cap = 4*1024*1024, head = 128*1024;
    const bool clipped = size.QuadPart > cap;
    if (clipped) {
        ++result.truncated;
        if (!write_text(output, L"[TRUNCATED] first 128 KiB and last 3968 KiB; original bytes=" +
                         std::to_wstring(size.QuadPart) + L"\r\n", result.error)) { CloseHandle(input); return false; }
    }
    bool readable = true;
    const int parts = clipped ? 2 : 1;
    for (int part=0; part<parts && readable; ++part) {
        LARGE_INTEGER offset;
        offset.QuadPart = part ? size.QuadPart-(cap-head) : 0;
        if (part && !write_text(output, L"\r\n[... middle omitted ...]\r\n", result.error)) { CloseHandle(input); return false; }
        if (!SetFilePointerEx(input, offset, NULL, FILE_BEGIN)) { readable = false; break; }
        LONGLONG left = clipped ? (part ? cap-head : head) : size.QuadPart;
        bool first = true;
        while (left) {
            char bytes[32768]; DWORD got=0;
            const DWORD want = (DWORD)(left < sizeof bytes ? left : sizeof bytes);
            if (!ReadFile(input, bytes, want, &got, NULL) || !got) { readable=false; break; }
            DWORD begin=0;
            // A truncated tail may start inside a UTF-8 code point.
            if (part && first) while (begin<got && ((unsigned char)bytes[begin]&0xC0)==0x80) ++begin;
            first=false;
            DWORD finish=got;
            if(clipped && !part && left==got) finish=complete_utf8_prefix(bytes,got);
            if (!write_all(output, bytes+begin, finish-begin, result.error)) { CloseHandle(input); return false; }
            left -= got;
        }
    }
    CloseHandle(input);
    if (readable) ++result.files;
    else {
        ++result.missing;
        if (!write_text(output, L"\r\n[INCOMPLETE READ]\r\n", result.error)) return false;
    }
    return true;
}

inline ReportResult save_report(const ReportContext& c) {
    ReportResult result;
    const std::wstring dir = c.outputDirectory.empty() ? join(c.runtime, L"reports") : c.outputDirectory;
    if (!CreateDirectoryW(dir.c_str(), NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) {
        result.error=GetLastError(); return result;
    }
    SYSTEMTIME st; GetLocalTime(&st);
    HANDLE file=INVALID_HANDLE_VALUE;
    for (unsigned retry=0; retry<100; ++retry) {
        wchar_t name[128];
        _snwprintf_s(name, _countof(name), _TRUNCATE, L"report-%04u%02u%02u-%02u%02u%02u-%03u-%lu-%u.txt",
                     st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds,c.guiPid,retry);
        result.path=join(dir,name);
        file=CreateFileW(result.path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file!=INVALID_HANDLE_VALUE || GetLastError()!=ERROR_FILE_EXISTS) break;
    }
    if(file==INVALID_HANDLE_VALUE) {result.error=GetLastError();return result;}
    wchar_t settings[400];
    _snwprintf_s(settings,_countof(settings),_TRUNCATE,
        L"GUI PID=%lu; game PID=%lu; target FPS=%d; groups=0x%08X\r\nchassis=%d; scroll=%d; extra effects=%d; recorder armed=%d; GUI log write error=%lu\r\n",
        c.guiPid,c.gamePid,c.targetFps,c.groups,c.chassis,c.scroll,c.effects,c.recorder,c.logError);
    const std::wstring header=L"\uFEFFRa3 FrameLab diagnostic report\r\nVersion: "+c.version+
        L"\r\nGUI: "+c.exe+L"\r\nDLL: "+c.dll+L"\r\nGame directory: "+c.gameDir+
        L"\r\nRuntime directory: "+c.runtime+L"\r\nReport directory: "+dir+L"\r\n"+settings+L"Capture result: "+c.capture+
        L"\r\nCPU state observations do not prove correct GPU output or multiplayer synchronization.\r\n";
    bool ok=write_text(file,header,result.error);
    std::vector<std::wstring> paths;
    add_unique(paths,c.guiLog); add_unique(paths,c.nativeLog);
    std::vector<std::wstring> dirs;
    add_unique(dirs,join(c.runtime,L"logs"));
    const size_t slash=c.nativeLog.find_last_of(L"\\/");
    if(slash!=std::wstring::npos) add_unique(dirs,c.nativeLog.substr(0,slash));
    bool nativeListed=!c.nativeLog.empty(),limited=false;
    // Preserve DLL install/runtime diagnostics before adding crash/snapshot files.
    for(unsigned pass=0;pass<2;++pass) for(const auto& sourceDir:dirs) {
        WIN32_FIND_DATAW fd;
        HANDLE search=FindFirstFileW(join(sourceDir,L"*.log").c_str(),&fd);
        if(search!=INVALID_HANDLE_VALUE) {
            do {
                const std::wstring name=fd.cFileName;
                const bool native=name.compare(0,9,L"framelab-")==0;
                if(native!=(pass==0) || (fd.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
                   !is_game_log(name,c.gamePid)) continue;
                if(paths.size()>=64) {limited=true;break;}
                add_unique(paths,join(sourceDir,name));if(native) nativeListed=true;
            } while(FindNextFileW(search,&fd));
            FindClose(search);
        }
    }
    if(!c.gamePid && ok) {++result.missing;ok=write_text(file,L"[MISSING] No game session has been recorded by this GUI.\r\n",result.error);}
    if(c.gamePid && !nativeListed && ok) {
        ++result.missing;
        ok=write_text(file,L"[MISSING] No matching DLL runtime log found for this game PID.\r\n",result.error);
    }
    if(limited && ok) {++result.truncated;ok=write_text(file,L"[FILE LIMIT] At most 64 source logs; additional files omitted.\r\n",result.error);}
    for(const auto& p:paths) {if(ok) ok=append_log(file,p,result);}
    if(ok) ok=write_text(file,L"\r\n======== END REPORT ========\r\nCopied="+number(result.files)+
        L"; missing/incomplete="+number(result.missing)+L"; truncated="+number(result.truncated)+L"\r\n",result.error);
    if(ok && !FlushFileBuffers(file)) {result.error=GetLastError();ok=false;}
    CloseHandle(file);
    if(!ok && !result.error) result.error=ERROR_WRITE_FAULT;
    return result;
}
} // namespace frgui
