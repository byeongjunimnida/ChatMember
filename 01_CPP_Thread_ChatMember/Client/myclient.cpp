// myclient.cpp - TCP 클라이언트 네트워크 모듈
#include "std.h"

static SOCKET g_sock = INVALID_SOCKET;
static HWND g_hNotify = NULL;
static HANDLE g_hThread = NULL;
static volatile LONG g_connected = FALSE;
static volatile LONG g_userClose = FALSE;      // 사용자가 직접 끊었는지
static WCHAR g_error[256] = L"";
static CRITICAL_SECTION g_sendCs;
static bool g_csInit = false;

static unsigned long __stdcall RecvThread(void* p);

//---------------------------------------------------------------------
// 오류 메시지 저장
//---------------------------------------------------------------------
static void SetError(const WCHAR* where, int code)
{
    WCHAR* pMsg = NULL;
    FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
        NULL, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&pMsg, 0, NULL);
    if (pMsg)
    {
        size_t len = wcslen(pMsg);
        while (len > 0 && (pMsg[len - 1] == L'\r' || pMsg[len - 1] == L'\n')) pMsg[--len] = 0;
        swprintf_s(g_error, L"%s 실패 : %s (코드 %d)", where, pMsg, code);
        LocalFree(pMsg);
    }
    else
        swprintf_s(g_error, L"%s 실패 (코드 %d)", where, code);
}

const WCHAR* myclient_GetError()
{
    return g_error;
}

//---------------------------------------------------------------------
// 연결
//---------------------------------------------------------------------
bool myclient_Connect(const WCHAR* ip, int port, HWND hNotify, int timeoutSec)
{
    if (g_connected)
    {
        wcscpy_s(g_error, L"이미 서버에 연결되어 있습니다.");
        return false;
    }
    if (!g_csInit)
    {
        InitializeCriticalSection(&g_sendCs);
        g_csInit = true;
    }

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        wcscpy_s(g_error, L"윈도우 소켓 초기화 실패");
        return false;
    }

    // IP 주소 형식 검증
    SOCKADDR_IN addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    if (InetPtonW(AF_INET, ip, &addr.sin_addr) != 1)
    {
        wcscpy_s(g_error, L"IP 주소 형식이 올바르지 않습니다. (예: 127.0.0.1)");
        WSACleanup();
        return false;
    }

    g_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_sock == INVALID_SOCKET)
    {
        SetError(L"socket()", WSAGetLastError());
        WSACleanup();
        return false;
    }

    // 서버가 꺼져 있거나 IP 가 틀리면 connect 가 20초 이상 멈춘다.
    // -> 논블로킹으로 바꾸고 select 로 timeoutSec 초만 기다린다.
    u_long nonBlock = 1;
    ioctlsocket(g_sock, FIONBIO, &nonBlock);

    int ret = connect(g_sock, (SOCKADDR*)&addr, sizeof(addr));
    if (ret == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
    {
        SetError(L"connect()", WSAGetLastError());
        closesocket(g_sock);
        WSACleanup();
        return false;
    }

    fd_set wset, eset;
    FD_ZERO(&wset); FD_SET(g_sock, &wset);
    FD_ZERO(&eset); FD_SET(g_sock, &eset);
    timeval tv = { timeoutSec, 0 };
    ret = select(0, NULL, &wset, &eset, &tv);
    if (ret == 0)
    {
        swprintf_s(g_error, L"연결 시간 초과 (%d초). 서버가 실행 중인지 확인하세요.", timeoutSec);
        closesocket(g_sock);
        WSACleanup();
        return false;
    }
    if (ret == SOCKET_ERROR || FD_ISSET(g_sock, &eset))
    {
        int err = 0, len = sizeof(err);
        getsockopt(g_sock, SOL_SOCKET, SO_ERROR, (char*)&err, &len);
        SetError(L"connect()", err ? err : WSAGetLastError());
        closesocket(g_sock);
        WSACleanup();
        return false;
    }

    // 다시 블로킹 모드로
    nonBlock = 0;
    ioctlsocket(g_sock, FIONBIO, &nonBlock);

    g_hNotify = hNotify;
    g_userClose = FALSE;
    g_connected = TRUE;

    g_hThread = CreateThread(NULL, 0, RecvThread, NULL, 0, NULL);
    if (g_hThread == NULL)
    {
        wcscpy_s(g_error, L"수신 스레드 생성 실패");
        g_connected = FALSE;
        closesocket(g_sock);
        WSACleanup();
        return false;
    }
    return true;
}

void myclient_Close()
{
    if (!g_connected)
        return;

    g_userClose = TRUE;
    shutdown(g_sock, SD_BOTH);
    closesocket(g_sock);        // recv 가 실패하면서 수신 스레드 종료

    if (g_hThread)
    {
        WaitForSingleObject(g_hThread, 2000);
        CloseHandle(g_hThread);
        g_hThread = NULL;
    }
    g_connected = FALSE;
    WSACleanup();
}

bool myclient_IsConnected()
{
    return g_connected != FALSE;
}

//---------------------------------------------------------------------
// 송수신
//---------------------------------------------------------------------
static int recvn(SOCKET s, char* buf, int len)
{
    int left = len;
    while (left > 0)
    {
        int r = recv(s, buf + (len - left), left, 0);
        if (r == SOCKET_ERROR) return SOCKET_ERROR;
        if (r == 0) return 0;
        left -= r;
    }
    return len;
}

bool myclient_Send(const void* data, int size)
{
    if (!g_connected)
    {
        wcscpy_s(g_error, L"서버에 연결되어 있지 않습니다.");
        return false;
    }

    EnterCriticalSection(&g_sendCs);
    const char* p = (const char*)data;
    int left = size;
    bool ok = true;
    while (left > 0)
    {
        int sent = send(g_sock, p + (size - left), left, 0);
        if (sent == SOCKET_ERROR)
        {
            SetError(L"send()", WSAGetLastError());
            ok = false;
            break;
        }
        left -= sent;
    }
    LeaveCriticalSection(&g_sendCs);
    return ok;
}

// 패킷 단위로 받아서 UI 스레드에 넘긴다. (메모리는 UI 에서 해제)
static unsigned long __stdcall RecvThread(void* p)
{
    WPARAM isError = 0;
    while (true)
    {
        PACKET_HEADER header;
        int ret = recvn(g_sock, (char*)&header, sizeof(header));
        if (ret <= 0)
        {
            if (ret == SOCKET_ERROR && !g_userClose)
            {
                SetError(L"recv()", WSAGetLastError());
                isError = 1;
            }
            break;
        }
        if (header.size < (int)sizeof(PACKET_HEADER) || header.size > MAX_PACKET_SIZE)
        {
            swprintf_s(g_error, L"서버로부터 잘못된 패킷을 받았습니다. (크기 %d)", header.size);
            isError = 1;
            break;
        }

        char* buf = new char[header.size];
        memcpy(buf, &header, sizeof(header));
        int body = header.size - (int)sizeof(header);
        if (body > 0)
        {
            ret = recvn(g_sock, buf + sizeof(header), body);
            if (ret <= 0)
            {
                delete[] buf;
                if (!g_userClose) { SetError(L"recv()", WSAGetLastError()); isError = 1; }
                break;
            }
        }

        if (!PostMessage(g_hNotify, WM_APP_RECV, 0, (LPARAM)buf))
            delete[] buf;
    }

    if (!g_userClose)
    {
        if (!isError)
            wcscpy_s(g_error, L"서버가 연결을 종료했습니다.");
        PostMessage(g_hNotify, WM_APP_DISCONNECT, isError, 0);
    }
    return 0;
}
