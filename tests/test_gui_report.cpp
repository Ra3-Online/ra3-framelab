// Execute the real GUI's local logging/report helpers only. No window, game,
// injection, remote thread, or game executable is created by this fixture.
#define UNICODE
#define _UNICODE
#include "../tools/gui/ra3fps_gui.cpp"
#include <cstdio>

static int passed=0,failed=0;
static void check(bool ok,const char* why) {
    if(ok) ++passed;else {++failed;std::printf("FAIL: %s\n",why);}
}
static std::vector<std::wstring> ownedFiles,ownedDirs;
static bool make_dir(const std::wstring& p) {
    if(!CreateDirectoryW(p.c_str(),NULL)) return false;
    ownedDirs.push_back(p);return true;
}
static void fixture_file(const std::wstring& p,const std::wstring& text) {
    HANDLE h=CreateFileW(p.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE) {check(false,"create owned input file");return;}
    ownedFiles.push_back(p);DWORD e=0;check(frgui::write_text(h,text,e),"write complete UTF-8 fixture");CloseHandle(h);
}
static std::string bytes(const std::wstring& p) {
    HANDLE h=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE) return "";
    LARGE_INTEGER n;if(!GetFileSizeEx(h,&n)||n.QuadPart>16*1024*1024) {CloseHandle(h);return "";}
    std::string b((size_t)n.QuadPart,'\0');DWORD got=0;
    bool ok=b.empty() || ReadFile(h,&b[0],(DWORD)b.size(),&got,NULL);CloseHandle(h);
    return ok && got==b.size() ? b : "";
}
static frgui::ReportResult save(const frgui::ReportContext& c) {
    auto r=frgui::save_report(c);if(!r.path.empty()) ownedFiles.push_back(r.path);return r;
}
static unsigned openedFolders=0;
static std::wstring openedPath;
static std::wstring ownedDesktop;
static HRESULT WINAPI owned_desktop_folder(HWND,int id,HANDLE,DWORD kind,LPWSTR path) {
    check(id==(CSIDL_DESKTOPDIRECTORY|CSIDL_FLAG_CREATE) && kind==SHGFP_TYPE_CURRENT,
          "GUI asks Windows for the current redirected Desktop instead of composing a user path");
    wcscpy_s(path,MAX_PATH,ownedDesktop.c_str());return S_OK;
}
static HRESULT WINAPI denied_desktop_folder(HWND,int,HANDLE,DWORD,LPWSTR) { return E_ACCESSDENIED; }
static HINSTANCE WINAPI owned_open_folder(HWND,LPCWSTR verb,LPCWSTR file,LPCWSTR args,LPCWSTR,INT show) {
    ++openedFolders;openedPath=file;
    check(std::wstring(verb)==L"open" && !args && show==SW_SHOWNORMAL,"folder opens through the shell API without command-string interpolation");
    return (HINSTANCE)42;
}

int main() {
    wchar_t cwd[1024];if(!GetCurrentDirectoryW(_countof(cwd),cwd)) return 2;
    const std::wstring root=frgui::join(cwd,L"report-fixture-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount()));
    if(!make_dir(root)) return 2;
    g_tempDir=root;
    g_auto=true; // fixture must never open Explorer or use the real Desktop
    SetEnvironmentVariableW(L"FLAB_REPORT_DIR",root.c_str());
    OpenLogFile();
    check(g_hLogFile!=INVALID_HANDLE_VALUE,"real GUI opens an owned log without launching a game");
    ownedFiles.push_back(g_report.guiLog);
    const std::wstring firstPath=g_report.guiLog;
    // 6,000 UTF-8 bytes previously exceeded the GUI's silent 4,096-byte buffer.
    const std::wstring longLine(2000,L'\x51B7');LogLine(longLine.c_str());
    CloseLogFile();
    const std::string first=bytes(firstPath);
    char version[64]={};
    const int versionBytes=WideCharToMultiByte(CP_UTF8,0,kGuiVersion,-1,version,sizeof version,NULL,NULL);
    check(versionBytes>1 && first.find(version)!=std::string::npos && first.size()>6000,
          "idle GUI log contains version and a complete long Chinese line");
    OpenLogFile();ownedFiles.push_back(g_report.guiLog);
    check(firstPath!=g_report.guiLog && bytes(firstPath)==first,
          "opening a second log cannot truncate an earlier same-second session");
    const std::wstring logs=frgui::join(root,L"logs");check(make_dir(logs),"create owned DLL log directory");
    const std::wstring native=frgui::join(logs,L"framelab-20261028-22222.log");
    fixture_file(native,L"NATIVE-START\r\nFREEZE shader=563BBFD0 pause=1\r\nNATIVE-END\r\n");
    fixture_file(frgui::join(logs,L"snapshot-22222-20261028-123000.log"),L"SNAPSHOT-CURRENT-PID\r\n");
    fixture_file(frgui::join(logs,L"crash-122222-20261028-123000.log"),L"OTHER-PID-DO-NOT-INCLUDE\r\n");
    fixture_file(frgui::join(logs,L"crash-999-22222-extra.log"),L"OTHER-PID-DO-NOT-INCLUDE\r\n");
    std::vector<std::pair<std::wstring,std::wstring>> listed;
    g_gamePid=22222;ListReports(&listed);
    check(listed.size()==1 && listed[0].second==L"snapshot-22222-20261028-123000.log",
          "GUI announcements list only this game PID, excluding old sessions and misleading filenames");
    g_gamePid=0;ListReports(&listed);
    check(listed.empty(),"idle GUI does not announce another game's reports as new failures");
    frgui::ReportContext c=g_report;c.gamePid=22222;c.targetFps=90;c.effects=true;c.groups=0x1FFA8FFF;
    c.capture=L"Offline fixture: no game process or remote call.";
    auto r=save(c);const std::string report=bytes(r.path);
    check(r.path.find(root+L"\\report-")==0 && c.outputDirectory==root,
          "configured report directory also owns GUI logs; runtime scratch directory is independent");
    check(!r.error && r.files==3 && r.missing==0,"report contains current GUI, DLL and snapshot logs");
    check(report.find("target FPS=90")!=std::string::npos && report.find("extra effects=1")!=std::string::npos &&
          report.find("NATIVE-START")!=std::string::npos && report.find("NATIVE-END")!=std::string::npos &&
          report.find("SNAPSHOT-CURRENT-PID")!=std::string::npos && report.find("END REPORT")!=std::string::npos,
          "single report includes settings, freeze data, complete sources and explicit end marker");
    check(report.find("OTHER-PID-DO-NOT-INCLUDE")==std::string::npos,"PID filtering excludes other sessions and misleading filenames");
    check(bytes(native).find("NATIVE-END")!=std::string::npos,"report collection leaves original logs unchanged");
    auto r2=save(c);check(!r2.error && r2.path!=r.path && bytes(r.path)==report,"repeated report export never overwrites a prior report");
    c.nativeLog=frgui::join(root,L"missing-native.log");r=save(c);
    check(!r.error && r.missing==1 && bytes(r.path).find("MISSING/UNREADABLE")!=std::string::npos,
          "missing source is visible instead of a false complete capture");
    c.nativeLog.clear();
    HANDLE locked=CreateFileW(native.c_str(),GENERIC_READ,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    r=save(c);check(locked!=INVALID_HANDLE_VALUE && !r.error && r.missing==1,"locked source yields explicit partial report");
    if(locked!=INVALID_HANDLE_VALUE) CloseHandle(locked);
    check(!frgui::is_game_log(L"framelab-20261028-122222.log",22222) &&
           frgui::is_game_log(L"snapshot-22222-20261028-123000.log",22222),"native PID formats match exactly");
    c.gamePid=0;r=save(c);
    check(!r.error && bytes(r.path).find("No game session")!=std::string::npos,
          "postmortem/local export works without querying or launching a game");
    c.gamePid=22222;
    c.nativeLog=frgui::join(root,L"large-native.log");
    fixture_file(c.nativeLog,L"LARGE-HEAD\r\n"+std::wstring(2*1024*1024,L'\x51B7')+L"\r\nLARGE-TAIL\r\n");
    r=save(c);const std::string clipped=bytes(r.path);
    check(!r.error && r.truncated==1 && clipped.find("TRUNCATED")!=std::string::npos &&
          clipped.find("LARGE-HEAD")!=std::string::npos && clipped.find("LARGE-TAIL")!=std::string::npos,
          "oversized log retains install head and recent tail with an explicit limit marker");
    check(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,clipped.data(),(int)clipped.size(),NULL,0)>0,
          "UTF-8 remains valid when a Chinese log is cut at head/tail byte limits");
    const std::wstring bad=frgui::join(root,L"bad-output");check(make_dir(bad),"create unwritable-output fixture parent");
    fixture_file(frgui::join(bad,L"reports"),L"A file, not a directory.");c.runtime=bad;c.outputDirectory.clear();
    r=save(c);check(r.error!=0,"invalid report destination cannot claim success");
    g_report.gamePid=0;g_report.capture=L"Offline export fixture.";
    g_auto=false;g_openLogFolder=owned_open_folder;
    ExportReport(false,L"Automatic export fixture; no remote calls");
    check(openedFolders==1 && openedPath==root,"successful GUI export automatically opens exactly its actual report folder");
    g_report.gamePid=22222;g_autoReportSaved=false;
    WndProc(NULL,WM_APP_DONE,0,0);WndProc(NULL,WM_APP_DONE,0,0);
    check(openedFolders==2 && g_autoReportSaved,"measurement completion automatically exports once without a live game capture");
    g_report.gamePid=0;
    WIN32_FIND_DATAW found;
    HANDLE h=FindFirstFileW(frgui::join(root,L"report-*.txt").c_str(),&found);
    if(h!=INVALID_HANDLE_VALUE) {
        do {frgui::add_unique(ownedFiles,frgui::join(root,found.cFileName));}while(FindNextFileW(h,&found));
        FindClose(h);
    }
    g_openLogFolder=ShellExecuteW;g_auto=true;
    SetEnvironmentVariableW(L"FLAB_REPORT_DIR",NULL);
    CloseLogFile();
    g_auto=false;ownedDesktop=root;g_desktopFolder=owned_desktop_folder;
    OpenLogFile();ownedFiles.push_back(g_report.guiLog);ownedDirs.push_back(frgui::join(root,L"Ra3FrameLab-日志"));
    check(g_report.outputDirectory==frgui::join(root,L"Ra3FrameLab-日志") &&
          g_report.guiLog.find(g_report.outputDirectory+L"\\gui-")==0,
          "normal GUI stores both logs and reports under the resolved Desktop, including a Chinese folder name");
    CloseLogFile();g_desktopFolder=denied_desktop_folder;
    OpenLogFile();ownedFiles.push_back(g_report.guiLog);ownedDirs.push_back(frgui::join(root,L"reports"));
    check(g_report.outputDirectory==frgui::join(root,L"reports") && bytes(g_report.guiLog).find("2147942405")!=std::string::npos,
          "unavailable Desktop falls back to owned runtime reports and records the exact destination error");
    CloseLogFile();g_desktopFolder=SHGetFolderPathW;
    // The file and directory names above are the exact paths created by this
    // fixture; no recursive deletion or directory enumeration is used.
    for(auto i=ownedFiles.rbegin();i!=ownedFiles.rend();++i) DeleteFileW(i->c_str());
    for(auto i=ownedDirs.rbegin();i!=ownedDirs.rend();++i) RemoveDirectoryW(i->c_str());
    std::printf("GUI report: %d passed, %d failed\n",passed,failed);
    return failed?1:0;
}
