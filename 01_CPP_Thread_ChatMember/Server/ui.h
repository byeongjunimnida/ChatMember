// ui.h - 서버 화면 처리
#pragma once

void ui_Init(HWND hDlg);

// 어느 스레드에서든 호출 가능 (내부적으로 PostMessage 사용)
void ui_Log(const TCHAR* fmt, ...);
void ui_RequestRefresh(bool user, bool member);

// UI 스레드 전용
void ui_AddLog(TCHAR* msg);
void ui_RefreshUserList();
void ui_RefreshMemberList();
void ui_SetServerState(bool running, int port);
int  ui_GetPort();
bool ui_GetSelectedUser(WCHAR* id, int size);
bool ui_GetSelectedMember(WCHAR* id, int size);
bool ui_GetNotice(WCHAR* msg, int size);
void ui_SaveLog();
void ui_ClearLog();
