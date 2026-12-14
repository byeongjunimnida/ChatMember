// Logger.cpp
#include "std.h"
#include <cstdarg>

CLogger g_log;

#define MAX_LOG_LINES 2000

void CLogger::Init(HWND hList)
{
    m_hList = hList;
    m_dir = Util::ExeDir() + L"logs\\";
    CreateDirectoryW(m_dir.c_str(), NULL);
    SendMessage(m_hList, LB_SETHORIZONTALEXTENT, 1500, 0);
}

void CLogger::Write(const wchar_t* fmt, ...)
{
    wchar_t body[1024];
    va_list args;
    va_start(args, fmt);
    _vsnwprintf_s(body, _TRUNCATE, fmt, args);
    va_end(args);

    std::wstring line = Util::Now(L"%04d-%02d-%02d %02d:%02d:%02d") + L"  " + body;

    // 1) 화면 : 시:분:초만 표시
    if (m_hList)
    {
        if (SendMessage(m_hList, LB_GETCOUNT, 0, 0) >= MAX_LOG_LINES)
            SendMessage(m_hList, LB_DELETESTRING, 0, 0);
        std::wstring shortLine = line.substr(11);
        int idx = (int)SendMessage(m_hList, LB_ADDSTRING, 0, (LPARAM)shortLine.c_str());
        SendMessage(m_hList, LB_SETTOPINDEX, idx, 0);
    }

    // 2) 파일 : logs\server_YYYYMMDD.log (UTF-8, 이어쓰기)
    std::wstring path = m_dir + L"server_" + Util::Today() + L".log";
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (h != INVALID_HANDLE_VALUE)
    {
        std::string utf8 = Util::ToUtf8(line + L"\r\n");
        DWORD written;
        WriteFile(h, utf8.data(), (DWORD)utf8.size(), &written, NULL);
        CloseHandle(h);
    }
}
