// ui.h - 클라이언트 메인 화면 처리
#pragma once

void ui_Init(HWND hDlg);
void ui_SetStatus(const TCHAR* msg);
void ui_SetConnectState(bool connected, const WCHAR* ip, int port);
void ui_SetLoginState(bool login, const MemberInfo* info);

// 입력값 읽기 + 검증 (실패 시 메시지박스 표시 후 false)
bool ui_GetServerInfo(WCHAR* ip, int ipSize, int* port);
bool ui_GetLogin(WCHAR* id, WCHAR* pw);
bool ui_GetChat(WCHAR* msg, int msgSize, WCHAR* to, int toSize, bool* whisper);
void ui_GetSearchKeyword(WCHAR* keyword, int size);
bool ui_GetSelectedMember(WCHAR* id, int size);
void ui_FocusPassword();

// 화면 출력
void ui_AddChat(const TCHAR* fmt, ...);
void ui_SetUserList(PACK_USERLIST* p);
void ui_SetMemberList(PACK_MEMBER_SELECTALL_ACK* p);
void ui_SaveChat();
void ui_ClearChat();
void ui_ShowAbout();
