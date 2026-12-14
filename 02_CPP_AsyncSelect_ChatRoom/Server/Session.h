// Session.h - 접속한 클라이언트 1명의 상태
#pragma once

class CSession
{
public:
    explicit CSession(SOCKET s, const SOCKADDR_IN& addr)
        : sock(s), port(ntohs(addr.sin_port))
    {
        wchar_t buf[32];
        InetNtopW(AF_INET, &addr.sin_addr, buf, 32);
        ip = buf;
        connectTick = lastRecvTick = GetTickCount64();
    }

    std::wstring Address() const { return ip + L":" + std::to_wstring(port); }
    bool IsLogin() const { return !id.empty(); }
    bool IsAdmin() const { return grade == GRADE_ADMIN; }

    SOCKET sock;
    std::wstring ip;
    int port;

    CRecvBuffer recvBuf;            // 조각난 수신 데이터 누적
    std::vector<char> sendBuf;      // WSAEWOULDBLOCK 으로 못 보낸 데이터 (FD_WRITE 때 재전송)

    std::wstring id;                // 로그인 아이디 (비어 있으면 미로그인)
    std::wstring name;
    int grade = GRADE_NORMAL;
    int room = -1;                  // 입장한 방 번호 (-1 : 없음)

    ULONGLONG connectTick;
    ULONGLONG lastRecvTick;         // 하트비트 타임아웃 검사용
    int chatCount = 0;
    ULONGLONG lastChatTick = 0;     // 도배 방지
};
