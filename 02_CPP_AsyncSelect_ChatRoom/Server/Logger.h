// Logger.h - 화면(리스트박스) + 날짜별 파일 로그
#pragma once

class CLogger
{
public:
    void Init(HWND hList);
    void Write(const wchar_t* fmt, ...);
    std::wstring LogDir() const { return m_dir; }

private:
    HWND m_hList = NULL;
    std::wstring m_dir;
};

extern CLogger g_log;
#define LOG(...)  g_log.Write(__VA_ARGS__)
