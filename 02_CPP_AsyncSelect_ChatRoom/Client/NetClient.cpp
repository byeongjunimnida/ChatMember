// NetClient.cpp
#include "std.h"

CNetClient g_net;

#define WM_SOCKET           (WM_APP + 1)
#define IDT_CONNECT_TIMEOUT 1
#define IDT_HEARTBEAT       2
#define PONG_TIMEOUT_MS     (HEARTBEAT_SEC * 3 * 1000)  // PONG 이 15초 이상 없으면 끊긴 것으로 판단

static std::wstring SockErr(int code)
{
    wchar_t* msg = NULL;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, NULL, code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&msg, 0, NULL);
    std::wstring s = msg ? Validator::Trim(msg) : L"알 수 없는 오류";
    if (msg) LocalFree(msg);
    return FormatW(L"%s (코드 %d)", s.c_str(), code);
}

bool CNetClient::Init(HINSTANCE hInst)
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return false;

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ChatNetWindow";
    RegisterClassW(&wc);

    // 화면에 보이지 않는 메시지 전용 창
    m_hWnd = CreateWindowW(L"ChatNetWindow", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);
    SetWindowLongPtr(m_hWnd, GWLP_USERDATA, (LONG_PTR)this);
    return m_hWnd != NULL;
}

LRESULT CALLBACK CNetClient::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CNetClient* self = (CNetClient*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
    if (self)
    {
        if (msg == WM_SOCKET)
        {
            if ((SOCKET)wParam == self->m_sock)     // 닫힌 이전 소켓의 늦은 메시지는 무시
                self->OnSocket(WSAGETSELECTEVENT(lParam), WSAGETSELECTERROR(lParam));
            return 0;
        }
        if (msg == WM_TIMER)
        {
            self->OnTimer(wParam);
            return 0;
        }
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

//---------------------------------------------------------------------
// 연결 / 종료
//---------------------------------------------------------------------
bool CNetClient::Connect(const std::wstring& ip, int port, int timeoutMs)
{
    if (m_state != DISCONNECTED)
    {
        m_error = L"이미 연결 중입니다.";
        return false;
    }

    SOCKADDR_IN addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    if (InetPtonW(AF_INET, ip.c_str(), &addr.sin_addr) != 1)
    {
        m_error = L"IP 주소 형식이 올바르지 않습니다.";
        return false;
    }

    m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_sock == INVALID_SOCKET)
    {
        m_error = SockErr(WSAGetLastError());
        return false;
    }

    // WSAAsyncSelect 를 호출하면 소켓이 자동으로 논블로킹이 된다.
    WSAAsyncSelect(m_sock, m_hWnd, WM_SOCKET, FD_CONNECT | FD_READ | FD_WRITE | FD_CLOSE);

    if (connect(m_sock, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
    {
        m_error = SockErr(WSAGetLastError());
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
        return false;
    }

    m_state = CONNECTING;
    m_recv.Clear();
    m_sendBuf.clear();
    SetTimer(m_hWnd, IDT_CONNECT_TIMEOUT, timeoutMs, NULL);
    return true;
}

void CNetClient::Close()
{
    KillTimer(m_hWnd, IDT_CONNECT_TIMEOUT);
    KillTimer(m_hWnd, IDT_HEARTBEAT);
    if (m_sock != INVALID_SOCKET)
    {
        FlushSend();
        shutdown(m_sock, SD_BOTH);
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
    m_state = DISCONNECTED;
    m_pingMs = -1;
}

// 연결 실패/끊김 공통 처리
void CNetClient::Fail(const std::wstring& reason, bool wasConnected)
{
    m_error = reason;
    Close();
    if (!m_listener) return;
    if (wasConnected)
        m_listener->OnDisconnected(reason);
    else
        m_listener->OnConnected(false, reason);
}

//---------------------------------------------------------------------
// 소켓 이벤트
//---------------------------------------------------------------------
void CNetClient::OnSocket(int event, int error)
{
    switch (event)
    {
    case FD_CONNECT:
        KillTimer(m_hWnd, IDT_CONNECT_TIMEOUT);
        if (error)
        {
            Fail(L"서버에 연결할 수 없습니다.\n" + SockErr(error), false);
            return;
        }
        m_state = CONNECTED;
        m_lastPong = GetTickCount64();
        SetTimer(m_hWnd, IDT_HEARTBEAT, HEARTBEAT_SEC * 1000, NULL);
        if (m_listener) m_listener->OnConnected(true, L"");
        break;

    case FD_READ:
        if (error) { Fail(L"수신 오류 : " + SockErr(error), true); return; }
        OnRead();
        break;

    case FD_WRITE:
        FlushSend();
        break;

    case FD_CLOSE:
        Fail(error ? L"연결이 비정상 종료되었습니다. " + SockErr(error) : L"서버가 연결을 종료했습니다.", true);
        break;
    }
}

void CNetClient::OnRead()
{
    char buf[4096];
    int n = recv(m_sock, buf, sizeof(buf), 0);
    if (n == SOCKET_ERROR)
    {
        if (WSAGetLastError() != WSAEWOULDBLOCK)
            Fail(L"수신 오류 : " + SockErr(WSAGetLastError()), true);
        return;
    }
    if (n == 0) { Fail(L"서버가 연결을 종료했습니다.", true); return; }

    m_recv.Push(buf, n);
    std::vector<char> data;
    int r;
    while ((r = m_recv.Pop(data)) == 1)
    {
        CPacket pk(data.data(), (int)data.size());
        if (pk.Type() == PacketType::S_PONG)
        {
            uint32_t tick = 0;
            pk >> tick;
            m_lastPong = GetTickCount64();
            m_pingMs = (int)(GetTickCount() - tick);
        }
        if (m_listener) m_listener->OnPacket(pk);
        if (m_state != CONNECTED) return;     // 처리 중 연결이 닫혔으면 중단
    }
    if (r < 0)
        Fail(L"서버로부터 잘못된 데이터를 받았습니다.", true);
}

//---------------------------------------------------------------------
// 송신 : 보내지 못한 데이터는 버퍼에 두었다가 FD_WRITE 때 전송
//---------------------------------------------------------------------
bool CNetClient::Send(const CPacket& pk)
{
    if (m_state != CONNECTED)
    {
        m_error = L"서버에 연결되어 있지 않습니다.";
        return false;
    }
    m_sendBuf.insert(m_sendBuf.end(), pk.Data(), pk.Data() + pk.Size());
    FlushSend();
    return true;
}

void CNetClient::FlushSend()
{
    while (!m_sendBuf.empty() && m_sock != INVALID_SOCKET)
    {
        int n = send(m_sock, m_sendBuf.data(), (int)m_sendBuf.size(), 0);
        if (n == SOCKET_ERROR)
            return;     // WSAEWOULDBLOCK 이면 FD_WRITE 에서, 다른 오류면 FD_CLOSE 에서 처리
        m_sendBuf.erase(m_sendBuf.begin(), m_sendBuf.begin() + n);
    }
}

//---------------------------------------------------------------------
// 타이머 : 연결 타임아웃, 하트비트(PING)
//---------------------------------------------------------------------
void CNetClient::OnTimer(UINT_PTR id)
{
    if (id == IDT_CONNECT_TIMEOUT && m_state == CONNECTING)
    {
        Fail(L"연결 시간이 초과되었습니다.\n서버 주소와 실행 여부를 확인하세요.", false);
    }
    else if (id == IDT_HEARTBEAT && m_state == CONNECTED)
    {
        if (GetTickCount64() - m_lastPong > PONG_TIMEOUT_MS)
        {
            Fail(L"서버 응답이 없습니다. (하트비트 타임아웃)", true);
            return;
        }
        CPacket ping(PacketType::C_PING);
        ping << (uint32_t)GetTickCount();
        Send(ping);
    }
}
