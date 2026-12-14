// Server.cpp - 네트워크 처리 (접속/수신/송신/종료)
// 패킷별 처리는 ServerHandler.cpp
#include "std.h"

CServer::CServer() {}

CServer::~CServer()
{
    Stop();
}

void CServer::Init(IServerEvent* ev)
{
    m_event = ev;
    m_db.Load(Util::ExeDir() + L"members.csv");
}

//---------------------------------------------------------------------
// 시작 / 종료
//---------------------------------------------------------------------
bool CServer::Start(HWND hWnd, int port)
{
    if (IsRunning()) return false;
    m_hWnd = hWnd;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        LOG(L"[오류] WSAStartup 실패");
        return false;
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET)
    {
        LOG(L"[오류] socket() : %s", Util::SocketError(WSAGetLastError()).c_str());
        WSACleanup();
        return false;
    }

    SOCKADDR_IN addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(s, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(s, SOMAXCONN) == SOCKET_ERROR)
    {
        LOG(L"[오류] bind/listen : %s", Util::SocketError(WSAGetLastError()).c_str());
        closesocket(s);
        WSACleanup();
        return false;
    }

    // 대기 소켓 : 접속 요청이 오면 WM_SOCKET(FD_ACCEPT) 메시지 발생
    if (WSAAsyncSelect(s, m_hWnd, WM_SOCKET, FD_ACCEPT | FD_CLOSE) == SOCKET_ERROR)
    {
        LOG(L"[오류] WSAAsyncSelect : %s", Util::SocketError(WSAGetLastError()).c_str());
        closesocket(s);
        WSACleanup();
        return false;
    }

    m_listen = s;
    m_startTick = GetTickCount64();
    m_totalChats = 0;
    LOG(L"[서버] 포트 %d 에서 시작", port);
    return true;
}

void CServer::Stop()
{
    if (!IsRunning()) return;

    // 접속자에게 종료 알림 후 정리
    CPacket pk(PacketType::S_NOTICE);
    pk << (int)NOTICE_WARN << L"서버가 종료됩니다. 이용해 주셔서 감사합니다.";
    for (auto& kv : m_sessions)
    {
        send(kv.first, pk.Data(), pk.Size(), 0);
        closesocket(kv.first);
        delete kv.second;
    }
    m_sessions.clear();

    closesocket(m_listen);
    m_listen = INVALID_SOCKET;
    WSACleanup();

    LOG(L"[서버] 중지");
    if (m_event) m_event->OnSessionChanged();
}

//---------------------------------------------------------------------
// 소켓 메시지 처리
//---------------------------------------------------------------------
void CServer::OnSocketMessage(WPARAM wParam, LPARAM lParam)
{
    SOCKET sock = (SOCKET)wParam;
    int event = WSAGETSELECTEVENT(lParam);
    int error = WSAGETSELECTERROR(lParam);

    if (sock == m_listen)
    {
        if (event == FD_ACCEPT && !error)
            OnAccept();
        return;
    }

    auto it = m_sessions.find(sock);
    if (it == m_sessions.end())
        return;         // 이미 정리된 소켓의 늦은 메시지
    CSession* s = it->second;

    if (error)
    {
        Close(s, L"소켓 오류 : " + Util::SocketError(error));
        return;
    }

    switch (event)
    {
    case FD_READ:  OnRead(s);                   break;
    case FD_WRITE: OnWrite(s);                  break;
    case FD_CLOSE: Close(s, L"클라이언트 종료"); break;
    }
}

void CServer::OnAccept()
{
    SOCKADDR_IN addr;
    int len = sizeof(addr);
    SOCKET s = accept(m_listen, (SOCKADDR*)&addr, &len);
    if (s == INVALID_SOCKET)
    {
        if (WSAGetLastError() != WSAEWOULDBLOCK)
            LOG(L"[오류] accept() : %s", Util::SocketError(WSAGetLastError()).c_str());
        return;
    }

    // accept 된 소켓은 대기 소켓의 속성을 물려받으므로 다시 이벤트 등록
    if (WSAAsyncSelect(s, m_hWnd, WM_SOCKET, FD_READ | FD_WRITE | FD_CLOSE) == SOCKET_ERROR)
    {
        closesocket(s);
        return;
    }

    CSession* session = new CSession(s, addr);
    m_sessions[s] = session;
    LOG(L"[접속] %s (현재 %d명)", session->Address().c_str(), (int)m_sessions.size());
    if (m_event) m_event->OnSessionChanged();
}

void CServer::OnRead(CSession* s)
{
    char buf[4096];
    int n = recv(s->sock, buf, sizeof(buf), 0);
    if (n == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK)
            Close(s, L"recv 오류 : " + Util::SocketError(err));
        return;
    }
    if (n == 0)
    {
        Close(s, L"클라이언트 종료");
        return;
    }

    s->lastRecvTick = GetTickCount64();
    s->recvBuf.Push(buf, n);

    // 버퍼에 완성된 패킷이 여러 개 있을 수 있으므로 반복
    std::vector<char> packet;
    SOCKET sock = s->sock;
    while (true)
    {
        int r = s->recvBuf.Pop(packet);
        if (r == 0) break;
        if (r < 0)
        {
            Close(s, L"비정상 패킷 크기 (프로토콜 위반)");
            return;
        }

        CPacket pk(packet.data(), (int)packet.size());
        Dispatch(s, pk);

        // 처리 중에 세션이 닫혔을 수 있다. (강퇴, 탈퇴 등)
        if (m_sessions.find(sock) == m_sessions.end())
            return;
    }
}

//[공부 메모] WSAAsyncSelect (0928_blocking 수업)
//  소켓이 자동으로 넌블로킹이 되기 때문에 send 가 WSAEWOULDBLOCK 으로 실패할 수 있다.
//  1. 못 보낸 데이터는 세션의 sendBuf 에 보관
//  2. 송신 버퍼가 비면 FD_WRITE 가 다시 오니까 그때 이어서 보낸다
//  1번 버전(스레드+블로킹)에서는 신경 안 써도 됐던 부분.
void CServer::OnWrite(CSession* s)
{
    // 보내지 못하고 쌓아둔 데이터 전송
    while (!s->sendBuf.empty())
    {
        int n = send(s->sock, s->sendBuf.data(), (int)s->sendBuf.size(), 0);
        if (n == SOCKET_ERROR)
        {
            if (WSAGetLastError() != WSAEWOULDBLOCK)
                Close(s, L"send 오류 : " + Util::SocketError(WSAGetLastError()));
            return;     // WOULDBLOCK : 다음 FD_WRITE 에서 계속
        }
        s->sendBuf.erase(s->sendBuf.begin(), s->sendBuf.begin() + n);
    }
}

void CServer::Close(CSession* s, const std::wstring& reason)
{
    SOCKET sock = s->sock;
    if (m_sessions.find(sock) == m_sessions.end())
        return;

    int room = s->room;
    bool wasLogin = s->IsLogin();
    std::wstring id = s->id;

    m_sessions.erase(sock);
    closesocket(sock);
    LOG(L"[종료] %s %s - %s", s->Address().c_str(), wasLogin ? (L"(" + id + L")").c_str() : L"", reason.c_str());
    delete s;

    if (wasLogin)
    {
        if (room >= 0)
        {
            CPacket pk(PacketType::S_NOTICE);
            pk << (int)NOTICE_INFO << (id + L"님이 퇴장하셨습니다.");
            SendRoom(room, pk);
            BroadcastRoomUsers(room);
        }
        BroadcastRoomList();
    }
    if (m_event) { m_event->OnSessionChanged(); m_event->OnMemberChanged(); }
}

// 일정 시간 동안 아무 패킷(PING 포함)도 보내지 않은 클라이언트 정리
void CServer::CheckTimeout()
{
    ULONGLONG now = GetTickCount64();
    std::vector<CSession*> dead;
    for (auto& kv : m_sessions)
        if (now - kv.second->lastRecvTick > TIMEOUT_SEC * 1000ULL)
            dead.push_back(kv.second);

    for (CSession* s : dead)
        Close(s, Util::Format(L"응답 없음 (%d초 타임아웃)", TIMEOUT_SEC));
}

//---------------------------------------------------------------------
// 전송
//---------------------------------------------------------------------
void CServer::Send(CSession* s, const CPacket& pk)
{
    // 이미 대기 중인 데이터가 있으면 순서를 지키기 위해 뒤에 붙인다.
    if (!s->sendBuf.empty())
    {
        s->sendBuf.insert(s->sendBuf.end(), pk.Data(), pk.Data() + pk.Size());
        return;
    }

    int n = send(s->sock, pk.Data(), pk.Size(), 0);
    if (n == SOCKET_ERROR)
    {
        if (WSAGetLastError() == WSAEWOULDBLOCK)
            n = 0;
        else
            return;     // 오류는 곧 FD_CLOSE 로 정리된다.
    }
    if (n < pk.Size())
        s->sendBuf.insert(s->sendBuf.end(), pk.Data() + n, pk.Data() + pk.Size());
}

void CServer::SendRoom(int room, const CPacket& pk)
{
    for (auto& kv : m_sessions)
        if (kv.second->IsLogin() && kv.second->room == room)
            Send(kv.second, pk);
}

void CServer::SendAllLogin(const CPacket& pk)
{
    for (auto& kv : m_sessions)
        if (kv.second->IsLogin())
            Send(kv.second, pk);
}

void CServer::SendResult(CSession* s, PacketType req, bool ok, const std::wstring& msg)
{
    CPacket pk(PacketType::S_RESULT);
    pk << (int)req << ok << msg;
    Send(s, pk);
}

void CServer::SendNotice(CSession* s, int kind, const std::wstring& msg)
{
    CPacket pk(PacketType::S_NOTICE);
    pk << kind << msg;
    Send(s, pk);
}

void CServer::BroadcastRoomUsers(int room)
{
    std::vector<CSession*> users;
    for (auto& kv : m_sessions)
        if (kv.second->IsLogin() && kv.second->room == room)
            users.push_back(kv.second);

    CPacket pk(PacketType::S_ROOM_USERS);
    pk << (int)users.size();
    for (CSession* u : users)
        pk << u->id << u->name << u->grade;
    SendRoom(room, pk);
}

void CServer::BroadcastRoomList()
{
    CPacket pk(PacketType::S_ROOM_LIST);
    pk << ROOM_COUNT;
    for (int i = 0; i < ROOM_COUNT; i++)
        pk << i << ROOM_NAMES[i] << RoomUserCount(i);
    SendAllLogin(pk);
}

CSession* CServer::FindById(const std::wstring& id)
{
    for (auto& kv : m_sessions)
        if (kv.second->id == id)
            return kv.second;
    return nullptr;
}

int CServer::LoginCount() const
{
    int n = 0;
    for (auto& kv : m_sessions)
        if (kv.second->IsLogin()) n++;
    return n;
}

int CServer::RoomUserCount(int room) const
{
    int n = 0;
    for (auto& kv : m_sessions)
        if (kv.second->IsLogin() && kv.second->room == room) n++;
    return n;
}

//---------------------------------------------------------------------
// 서버 관리자 기능
//---------------------------------------------------------------------
void CServer::Notice(const std::wstring& msg)
{
    CPacket pk(PacketType::S_NOTICE);
    pk << (int)NOTICE_ADMIN << msg;
    SendAllLogin(pk);
    LOG(L"[공지] %s", msg.c_str());
}

bool CServer::Kick(const std::wstring& id, const std::wstring& reason)
{
    CSession* s = FindById(id);
    if (!s) return false;
    SendNotice(s, NOTICE_WARN, reason);
    OnWrite(s);     // 남은 데이터 최대한 전송 후 종료
    Close(s, L"강제 퇴장 - " + reason);
    return true;
}

void CServer::OnMemberDeleted(const std::wstring& id)
{
    Kick(id, L"계정이 삭제되어 연결을 종료합니다.");
}

void CServer::OnMemberGradeChanged(const std::wstring& id, int grade)
{
    CSession* s = FindById(id);
    if (!s) return;
    s->grade = grade;
    SendNotice(s, NOTICE_INFO, std::wstring(L"회원 등급이 [") + GradeName(grade) + L"](으)로 변경되었습니다. 다시 로그인하면 반영됩니다.");
    if (s->room >= 0) BroadcastRoomUsers(s->room);
}

MemberData CServer::ToData(const MemberRecord* m)
{
    MemberData d = *m;          // 슬라이싱 : 비밀번호 해시는 복사되지 않는다.
    d.online = FindById(m->id) != nullptr;
    return d;
}
