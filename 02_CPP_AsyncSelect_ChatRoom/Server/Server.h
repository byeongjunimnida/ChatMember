// Server.h - WSAAsyncSelect 기반 서버
//
// WSAAsyncSelect : 소켓 이벤트(FD_ACCEPT/FD_READ/FD_WRITE/FD_CLOSE)를 윈도우 메시지로 받는다.
//  -> 모든 처리가 UI 스레드 하나에서 순서대로 일어나므로 동기화(락)가 필요 없다.
#pragma once

// 서버 상태 변화를 화면에 알리기 위한 인터페이스
class IServerEvent
{
public:
    virtual ~IServerEvent() {}
    virtual void OnSessionChanged() = 0;
    virtual void OnMemberChanged() = 0;
};

class CServer
{
public:
    CServer();
    ~CServer();

    void Init(IServerEvent* ev);        // 회원 DB 로드 (프로그램 시작 시 1회)
    bool Start(HWND hWnd, int port);
    void Stop();
    bool IsRunning() const { return m_listen != INVALID_SOCKET; }

    // WM_SOCKET 처리
    void OnSocketMessage(WPARAM wParam, LPARAM lParam);
    // 하트비트 타임아웃 검사 (타이머)
    void CheckTimeout();

    // 관리자 기능 (서버 화면)
    void Notice(const std::wstring& msg);
    bool Kick(const std::wstring& id, const std::wstring& reason);
    void OnMemberDeleted(const std::wstring& id);
    void OnMemberGradeChanged(const std::wstring& id, int grade);

    // 조회
    const std::map<SOCKET, CSession*>& Sessions() const { return m_sessions; }
    CMemberDB& DB() { return m_db; }
    int LoginCount() const;
    int RoomUserCount(int room) const;
    int TotalChats() const { return m_totalChats; }
    ULONGLONG UptimeSec() const { return IsRunning() ? (GetTickCount64() - m_startTick) / 1000 : 0; }

private:
    // 소켓 이벤트
    void OnAccept();
    void OnRead(CSession* s);
    void OnWrite(CSession* s);
    void Close(CSession* s, const std::wstring& reason);

    // 전송
    void Send(CSession* s, const CPacket& pk);
    void SendRoom(int room, const CPacket& pk);
    void SendAllLogin(const CPacket& pk);
    void SendResult(CSession* s, PacketType req, bool ok, const std::wstring& msg);
    void SendNotice(CSession* s, int kind, const std::wstring& msg);
    void BroadcastRoomUsers(int room);
    void BroadcastRoomList();
    CSession* FindById(const std::wstring& id);

    // 패킷 처리
    void Dispatch(CSession* s, CPacket& pk);
    void OnSignup(CSession* s, CPacket& pk);
    void OnIdCheck(CSession* s, CPacket& pk);
    void OnLogin(CSession* s, CPacket& pk);
    void OnLogout(CSession* s);
    void OnRoomList(CSession* s);
    void OnRoomEnter(CSession* s, CPacket& pk);
    void LeaveRoom(CSession* s);
    void OnChat(CSession* s, CPacket& pk);
    void OnWhisper(CSession* s, CPacket& pk);
    void OnMemberList(CSession* s, CPacket& pk);
    void OnMemberInfo(CSession* s, CPacket& pk);
    void OnMemberUpdate(CSession* s, CPacket& pk);
    void OnPwChange(CSession* s, CPacket& pk);
    void OnWithdraw(CSession* s, CPacket& pk);
    void OnAdminGrade(CSession* s, CPacket& pk);
    void OnAdminBan(CSession* s, CPacket& pk);
    void OnAdminKick(CSession* s, CPacket& pk);
    void OnStats(CSession* s);

    MemberData ToData(const MemberRecord* m);

    HWND m_hWnd = NULL;
    SOCKET m_listen = INVALID_SOCKET;
    IServerEvent* m_event = nullptr;
    std::map<SOCKET, CSession*> m_sessions;
    CMemberDB m_db;
    ULONGLONG m_startTick = 0;
    int m_totalChats = 0;
};
