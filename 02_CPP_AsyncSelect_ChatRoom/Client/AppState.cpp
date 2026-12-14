// AppState.cpp - 설정 파일 읽기/쓰기 (INI : GetPrivateProfileString)
#include "std.h"
#include <cstdarg>

AppState g_app;

static std::wstring IniPath()
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);
    std::wstring s(path);
    return s.substr(0, s.find_last_of(L'\\') + 1) + L"client.ini";
}

void AppState::Load()
{
    std::wstring ini = IniPath();
    wchar_t buf[128];
    GetPrivateProfileStringW(L"Server", L"IP", L"127.0.0.1", buf, 128, ini.c_str());
    ip = buf;
    port = GetPrivateProfileIntW(L"Server", L"Port", DEFAULT_PORT, ini.c_str());
    saveId = GetPrivateProfileIntW(L"Login", L"SaveId", 1, ini.c_str()) != 0;
    GetPrivateProfileStringW(L"Login", L"Id", L"", buf, 128, ini.c_str());
    savedId = buf;
}

void AppState::Save()
{
    std::wstring ini = IniPath();
    WritePrivateProfileStringW(L"Server", L"IP", ip.c_str(), ini.c_str());
    WritePrivateProfileStringW(L"Server", L"Port", std::to_wstring(port).c_str(), ini.c_str());
    WritePrivateProfileStringW(L"Login", L"SaveId", saveId ? L"1" : L"0", ini.c_str());
    WritePrivateProfileStringW(L"Login", L"Id", saveId ? savedId.c_str() : L"", ini.c_str());
}

std::wstring FormatW(const wchar_t* fmt, ...)
{
    wchar_t buf[1024];
    va_list args;
    va_start(args, fmt);
    _vsnwprintf_s(buf, _TRUNCATE, fmt, args);
    va_end(args);
    return buf;
}
