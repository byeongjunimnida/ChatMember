// myserver.cpp - TCP 서버 네트워크 모듈
//
// [구조]
//  ListenThread  : accept() 로 접속을 받고 클라이언트마다 WorkThread 생성
//  WorkThread    : 해당 클라이언트의 패킷을 recvn 으로 받아 RecvCallBack 호출
//  g_clients     : 접속한 클라이언트 목록 (CRITICAL_SECTION 으로 보호)
#include "std.h"

static SOCKET g_listenSock = INVALID_SOCKET;
static ClientInfo* g_clients[MAX_CLIENT];
static int g_clientCount = 0;
static CRITICAL_SECTION g_cs;
static volatile LONG g_running = FALSE;
static volatile LONG g_threadCount = 0;     // 살아 있는 WorkThread 수

static RecvCallBack OnRecv = NULL;
static ConnectCallBack OnConnect = NULL;

static unsigned long __stdcall ListenThread(void* p);
static unsigned long __stdcall WorkThread(void* p);
static int recvn(SOCKET s, char* buf, int len);
static int sendn(SOCKET s, const char* buf, int len);

//---------------------------------------------------------------------
// 오류 메시지 : WSAGetLastError() 코드를 운영체제 문자열로 변환하여 로그 출력
//---------------------------------------------------------------------
void myserver_ErrorMessage(const TCHAR* title)
{
    int code = WSAGetLastError();
    TCHAR* pMsg = NULL;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
        NULL, code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPTSTR)&pMsg, 0, NULL);

    if (pMsg)
    {
        // 끝의 줄바꿈 제거
        size_t len = _tcslen(pMsg);
        while (len > 0 && (pMsg[len - 1] == '\r' || pMsg[len - 1] == '\n')) pMsg[--len] = 0;
        ui_Log(TEXT("[오류] %s : %s (코드 %d)"), title, pMsg, code);
        LocalFree(pMsg);
    }
    else
        ui_Log(TEXT("[오류] %s (코드 %d)"), title, code);
}

//---------------------------------------------------------------------
// 시작 / 종료
//---------------------------------------------------------------------
bool myserver_Start(int port, RecvCallBack recvFun, ConnectCallBack connFun)
{
    if (g_running)
        return false;

    OnRecv = recvFun;
    OnConnect = connFun;

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        ui_Log(TEXT("[오류] 윈도우 소켓 초기화 실패"));
        return false;
    }

    g_listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_listenSock == INVALID_SOCKET)
    {
        myserver_ErrorMessage(TEXT("socket()"));
        WSACleanup();
        return false;
    }

    // 서버를 껐다 바로 켤 때 "주소 사용 중" 오류 방지
    BOOL opt = TRUE;
    setsockopt(g_listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    SOCKADDR_IN addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(g_listenSock, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        myserver_ErrorMessage(TEXT("bind()"));
        closesocket(g_listenSock);
        WSACleanup();
        return false;
    }
    if (listen(g_listenSock, SOMAXCONN) == SOCKET_ERROR)
    {
        myserver_ErrorMessage(TEXT("listen()"));
        closesocket(g_listenSock);
        WSACleanup();
        return false;
    }

    InitializeCriticalSection(&g_cs);
    g_clientCount = 0;
    g_running = TRUE;

    HANDLE h = CreateThread(NULL, 0, ListenThread, NULL, 0, NULL);
    if (h == NULL)
    {
        ui_Log(TEXT("[오류] 접속 대기 스레드 생성 실패"));
        myserver_Stop();
        return false;
    }
    CloseHandle(h);
    return true;
}

void myserver_Stop()
{
    if (!g_running)
        return;
    g_running = FALSE;

    // 1) 대기 소켓을 닫으면 accept() 가 실패하면서 ListenThread 가 끝난다.
    closesocket(g_listenSock);
    g_listenSock = INVALID_SOCKET;

    // 2) 모든 통신 소켓을 shutdown -> 각 WorkThread 의 recv() 가 0/오류를 반환하며 종료
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
        shutdown(g_clients[i]->sock, SD_BOTH);
    LeaveCriticalSection(&g_cs);

    // 3) WorkThread 가 정리될 때까지 최대 3초 대기
    for (int i = 0; i < 30 && g_threadCount > 0; i++)
        Sleep(100);

    DeleteCriticalSection(&g_cs);
    WSACleanup();
}

bool myserver_IsRunning()
{
    return g_running != FALSE;
}

//---------------------------------------------------------------------
// 스레드
//---------------------------------------------------------------------
static unsigned long __stdcall ListenThread(void* p)
{
    while (g_running)
    {
        SOCKADDR_IN clientAddr;
        int addrLen = sizeof(clientAddr);
        SOCKET sock = accept(g_listenSock, (SOCKADDR*)&clientAddr, &addrLen);
        if (sock == INVALID_SOCKET)
        {
            if (g_running)
                myserver_ErrorMessage(TEXT("accept()"));
            break;
        }

        ClientInfo* client = new ClientInfo;
        ZeroMemory(client, sizeof(ClientInfo));
        client->sock = sock;
        client->addr = clientAddr;
        InetNtopW(AF_INET, &clientAddr.sin_addr, client->ip, _countof(client->ip));
        client->port = ntohs(clientAddr.sin_port);
        InitializeCriticalSection(&client->sendLock);

        // 최대 접속 수 초과 시 바로 끊는다.
        EnterCriticalSection(&g_cs);
        bool full = (g_clientCount >= MAX_CLIENT);
        if (!full)
            g_clients[g_clientCount++] = client;
        LeaveCriticalSection(&g_cs);

        if (full)
        {
            ui_Log(TEXT("[경고] 최대 접속 수 초과 - %s:%d 연결 거부"), client->ip, client->port);
            closesocket(sock);
            DeleteCriticalSection(&client->sendLock);
            delete client;
            continue;
        }

        InterlockedIncrement(&g_threadCount);
        HANDLE h = CreateThread(NULL, 0, WorkThread, client, 0, NULL);
        if (h == NULL)
        {
            ui_Log(TEXT("[오류] 통신 스레드 생성 실패"));
            InterlockedDecrement(&g_threadCount);
            shutdown(sock, SD_BOTH);
            continue;
        }
        CloseHandle(h);
    }
    return 0;
}

static unsigned long __stdcall WorkThread(void* p)
{
    ClientInfo* client = (ClientInfo*)p;
    OnConnect(client, true);

    char* buf = new char[MAX_PACKET_SIZE];
    while (true)
    {
        // 1) 헤더 수신
        int ret = recvn(client->sock, buf, sizeof(PACKET_HEADER));
        if (ret == SOCKET_ERROR)
        {
            if (g_running)
                myserver_ErrorMessage(TEXT("recv()"));
            break;
        }
        if (ret == 0)  // 정상 종료
            break;

        // 2) 헤더 검증 (비정상 크기의 패킷이 오면 연결을 끊는다)
        PACKET_HEADER* header = (PACKET_HEADER*)buf;
        if (header->size < (int)sizeof(PACKET_HEADER) || header->size > MAX_PACKET_SIZE)
        {
            ui_Log(TEXT("[경고] %s:%d 비정상 패킷 크기(%d) - 연결 종료"), client->ip, client->port, header->size);
            break;
        }

        // 3) 본문 수신
        int bodySize = header->size - (int)sizeof(PACKET_HEADER);
        if (bodySize > 0)
        {
            ret = recvn(client->sock, buf + sizeof(PACKET_HEADER), bodySize);
            if (ret == SOCKET_ERROR || ret == 0)
                break;
        }

        // 4) 처리
        OnRecv(client, buf, header->size);
    }
    delete[] buf;

    // 목록에서 제거 (먼저 제거해야 다른 스레드가 이 소켓으로 send 하지 않는다)
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
    {
        if (g_clients[i] == client)
        {
            g_clients[i] = g_clients[--g_clientCount];
            break;
        }
    }
    LeaveCriticalSection(&g_cs);

    OnConnect(client, false);

    closesocket(client->sock);
    DeleteCriticalSection(&client->sendLock);
    delete client;

    InterlockedDecrement(&g_threadCount);
    return 0;
}

//---------------------------------------------------------------------
// 송수신
//---------------------------------------------------------------------
// len 바이트를 모두 받을 때까지 반복 (TCP 는 데이터 경계가 없으므로)
//[공부 메모] 0917 수업 recvn 그대로 사용.
//  recv 는 요청한 len 보다 적게 올 수 있다 -> recv 한 번만 하면
//  큰 패킷(회원 목록)이 잘려서 들어올 수 있음. 헤더 먼저 받고 -> size 만큼 나머지 받기.
static int recvn(SOCKET s, char* buf, int len)
{
    char* ptr = buf;
    int left = len;
    while (left > 0)
    {
        int received = recv(s, ptr, left, 0);
        if (received == SOCKET_ERROR)
            return SOCKET_ERROR;
        if (received == 0)
            return 0;   // 상대방 종료
        left -= received;
        ptr += received;
    }
    return len;
}

static int sendn(SOCKET s, const char* buf, int len)
{
    int left = len;
    while (left > 0)
    {
        int sent = send(s, buf + (len - left), left, 0);
        if (sent == SOCKET_ERROR)
            return SOCKET_ERROR;
        left -= sent;
    }
    return len;
}

int myserver_Send(ClientInfo* client, const void* data, int size)
{
    EnterCriticalSection(&client->sendLock);
    int ret = sendn(client->sock, (const char*)data, size);
    LeaveCriticalSection(&client->sendLock);
    if (ret == SOCKET_ERROR)
        myserver_ErrorMessage(TEXT("send()"));
    return ret;
}

void myserver_SendAll(const void* data, int size)
{
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
        if (g_clients[i]->login)
            myserver_Send(g_clients[i], data, size);
    LeaveCriticalSection(&g_cs);
}

bool myserver_SendTo(const WCHAR* id, const void* data, int size)
{
    bool found = false;
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
    {
        if (g_clients[i]->login && wcscmp(g_clients[i]->id, id) == 0)
        {
            myserver_Send(g_clients[i], data, size);
            found = true;
            break;
        }
    }
    LeaveCriticalSection(&g_cs);
    return found;
}

//---------------------------------------------------------------------
// 접속자 관리
//---------------------------------------------------------------------
void myserver_SetLogin(ClientInfo* client, const WCHAR* id, int grade)
{
    EnterCriticalSection(&g_cs);
    wcscpy_s(client->id, id);
    client->grade = grade;
    client->login = TRUE;
    LeaveCriticalSection(&g_cs);
}

void myserver_SetLogout(ClientInfo* client)
{
    EnterCriticalSection(&g_cs);
    client->login = FALSE;
    client->id[0] = 0;
    client->grade = GRADE_NORMAL;
    LeaveCriticalSection(&g_cs);
}

bool myserver_IsLogin(const WCHAR* id)
{
    if (!g_running) return false;
    bool b = false;
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
        if (g_clients[i]->login && wcscmp(g_clients[i]->id, id) == 0) { b = true; break; }
    LeaveCriticalSection(&g_cs);
    return b;
}

int myserver_GetUserList(WCHAR ids[][MAX_ID], int max)
{
    if (!g_running) return 0;
    int n = 0;
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount && n < max; i++)
        if (g_clients[i]->login)
            wcscpy_s(ids[n++], MAX_ID, g_clients[i]->id);
    LeaveCriticalSection(&g_cs);
    return n;
}

int myserver_GetClientCount()
{
    if (!g_running) return 0;
    EnterCriticalSection(&g_cs);
    int n = g_clientCount;
    LeaveCriticalSection(&g_cs);
    return n;
}

// 강제 퇴장 : shutdown 하면 해당 WorkThread 가 recv 실패로 스스로 정리된다.
bool myserver_Kick(const WCHAR* id)
{
    bool found = false;
    EnterCriticalSection(&g_cs);
    for (int i = 0; i < g_clientCount; i++)
    {
        if (g_clients[i]->login && wcscmp(g_clients[i]->id, id) == 0)
        {
            shutdown(g_clients[i]->sock, SD_BOTH);
            found = true;
            break;
        }
    }
    LeaveCriticalSection(&g_cs);
    return found;
}
