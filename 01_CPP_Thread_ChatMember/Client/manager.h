// manager.h - 클라이언트 기능 처리 (UI <-> 패킷 <-> 네트워크)
#pragma once

void manager_Init(HWND hDlg);
void manager_Exit();

// 메인 화면 기능
void ma_Connect();
void ma_Disconnect();
void ma_Login();
void ma_Logout();
void ma_Signup();
void ma_SendChat();
void ma_Search();
void ma_Detail();
void ma_MyInfo();
void ma_Delete();

// 수신 처리 (UI 스레드)
void ma_OnRecv(char* packet);
void ma_OnDisconnect(bool error);

// 하위 대화상자에서 사용
bool ma_SendPacket(const void* pack, int size);
bool ma_IsLogin();
const MemberInfo* ma_GetMyInfo();
void ma_SetSubDialog(HWND hSub);    // 응답을 전달 받을 대화상자 등록 (NULL = 해제)
