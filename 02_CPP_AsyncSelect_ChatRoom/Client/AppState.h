// AppState.h - 프로그램 전역 상태 + 설정 파일(client.ini)
#pragma once

struct AppState
{
    // 설정 (client.ini 에 저장)
    std::wstring ip = L"127.0.0.1";
    int port = DEFAULT_PORT;
    bool saveId = true;
    std::wstring savedId;

    // 로그인 정보 (메모리에만 보관 : 자동 재접속 시 재로그인에 사용)
    MemberData me;
    std::wstring password;

    void Load();
    void Save();
};

extern AppState g_app;

// 공용 도우미
std::wstring FormatW(const wchar_t* fmt, ...);
