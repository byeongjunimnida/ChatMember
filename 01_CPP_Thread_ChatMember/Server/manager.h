// manager.h - 패킷 처리 (네트워크 모듈과 회원 데이터 모듈을 연결)
#pragma once

void manager_Init(HWND hDlg);
void manager_Exit();

bool ma_ServerStart(int port);
void ma_ServerStop();

// 서버 관리자 기능 (UI 에서 호출)
void ma_SendNotice(const WCHAR* msg);
bool ma_KickUser(const WCHAR* id);
bool ma_DeleteMember(const WCHAR* id);

// 네트워크 콜백
void RecvCallBackFun(ClientInfo* client, char* msg, int size);
void ConnectCallBackFun(ClientInfo* client, bool connect);
