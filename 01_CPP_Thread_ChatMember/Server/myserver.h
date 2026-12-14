// myserver.h - TCP 서버 네트워크 모듈 (1 클라이언트 = 1 스레드)
#pragma once

#define MAX_CLIENT      64

// 접속한 클라이언트 1명의 정보
struct ClientInfo
{
    SOCKET sock;
    SOCKADDR_IN addr;
    WCHAR ip[32];
    int port;
    BOOL login;                 // 로그인 여부
    WCHAR id[MAX_ID];           // 로그인한 아이디
    int grade;
    CRITICAL_SECTION sendLock;  // 여러 스레드가 같은 소켓에 send 할 때 패킷이 섞이지 않도록
};

// 콜백 함수 포인터 (네트워크 모듈 -> 매니저)
typedef void (*RecvCallBack)(ClientInfo* client, char* msg, int size);
typedef void (*ConnectCallBack)(ClientInfo* client, bool connect);

/************************************************************
서버 시작 : 소켓 생성(socket) -> bind -> listen -> 접속 대기 스레드
*************************************************************/
bool myserver_Start(int port, RecvCallBack recvFun, ConnectCallBack connFun);
void myserver_Stop();
bool myserver_IsRunning();

// 전송
int  myserver_Send(ClientInfo* client, const void* data, int size);
void myserver_SendAll(const void* data, int size);                 // 로그인한 모든 사용자
bool myserver_SendTo(const WCHAR* id, const void* data, int size); // 특정 아이디

// 접속자 관리
void myserver_SetLogin(ClientInfo* client, const WCHAR* id, int grade);
void myserver_SetLogout(ClientInfo* client);
bool myserver_IsLogin(const WCHAR* id);
int  myserver_GetUserList(WCHAR ids[][MAX_ID], int max);
int  myserver_GetClientCount();
bool myserver_Kick(const WCHAR* id);

void myserver_ErrorMessage(const TCHAR* title);
