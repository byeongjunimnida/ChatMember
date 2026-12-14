// NetClient.h - WSAAsyncSelect 기반 비동기 TCP 클라이언트
//
// 화면(대화상자)이 바뀌어도 연결은 유지되어야 하므로,
// 소켓 메시지는 "메시지 전용 숨은 창(HWND_MESSAGE)"이 받고
// 현재 화면(INetListener)으로 전달한다.
#pragma once

class INetListener
{
public:
    virtual ~INetListener() {}
    virtual void OnConnected(bool ok, const std::wstring& error) = 0;
    virtual void OnPacket(CPacket& pk) = 0;
    virtual void OnDisconnected(const std::wstring& reason) = 0;
};

class CNetClient
{
public:
    bool Init(HINSTANCE hInst);

    // 비동기 연결 : 결과는 OnConnected 로 통지 (timeoutMs 안에 연결되지 않으면 실패)
    bool Connect(const std::wstring& ip, int port, int timeoutMs = 5000);
    void Close();
    bool Send(const CPacket& pk);

    bool IsConnected() const  { return m_state == CONNECTED; }
    bool IsConnecting() const { return m_state == CONNECTING; }
    int  PingMs() const       { return m_pingMs; }
    std::wstring LastError() const { return m_error; }

    void SetListener(INetListener* l) { m_listener = l; }
    INetListener* Listener() const    { return m_listener; }

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void OnSocket(int event, int error);
    void OnTimer(UINT_PTR id);
    void OnRead();
    void FlushSend();
    void Fail(const std::wstring& reason, bool wasConnected);

    enum State { DISCONNECTED, CONNECTING, CONNECTED };

    HWND m_hWnd = NULL;
    SOCKET m_sock = INVALID_SOCKET;
    State m_state = DISCONNECTED;
    INetListener* m_listener = nullptr;
    CRecvBuffer m_recv;
    std::vector<char> m_sendBuf;
    std::wstring m_error;

    int m_pingMs = -1;
    ULONGLONG m_lastPong = 0;
};

extern CNetClient g_net;
