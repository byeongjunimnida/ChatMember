// handler.cpp - 다이얼로그 메시지 처리
#include "std.h"

INT_PTR OnInit(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    manager_Init(hDlg);
    ui_SetServerState(false, 0);
    return TRUE;
}

static void OnStart(HWND hDlg)
{
    int port = ui_GetPort();
    if (port < 0)
        return;

    if (ma_ServerStart(port))
        ui_SetServerState(true, port);
    else
        MessageBox(hDlg, TEXT("서버를 시작할 수 없습니다.\n로그를 확인하세요. (포트 사용 중일 수 있음)"), TEXT("오류"), MB_ICONERROR);
}

static void OnStop(HWND hDlg)
{
    if (MessageBox(hDlg, TEXT("서버를 중지하면 모든 접속이 끊어집니다.\n계속하시겠습니까?"), TEXT("확인"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    ma_ServerStop();
    ui_SetServerState(false, 0);
}

static void OnKick(HWND hDlg)
{
    WCHAR id[MAX_ID];
    if (!ui_GetSelectedUser(id, MAX_ID))
        return;

    TCHAR msg[128];
    _stprintf_s(msg, TEXT("'%s' 사용자를 강제 퇴장시키겠습니까?"), id);
    if (MessageBox(hDlg, msg, TEXT("강제 퇴장"), MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        if (!ma_KickUser(id))
            MessageBox(hDlg, TEXT("이미 접속이 종료된 사용자입니다."), TEXT("알림"), MB_ICONINFORMATION);
    }
}

static void OnNotice(HWND hDlg)
{
    if (!myserver_IsRunning())
    {
        MessageBox(hDlg, TEXT("서버가 실행 중이 아닙니다."), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }
    WCHAR msg[MAX_MSG - 10];
    if (ui_GetNotice(msg, _countof(msg)))
        ma_SendNotice(msg);
}

static void OnMemberDelete(HWND hDlg)
{
    WCHAR id[MAX_ID];
    if (!ui_GetSelectedMember(id, MAX_ID))
        return;
    if (wcscmp(id, L"admin") == 0)
    {
        MessageBox(hDlg, TEXT("기본 관리자 계정은 삭제할 수 없습니다."), TEXT("알림"), MB_ICONWARNING);
        return;
    }

    TCHAR msg[128];
    _stprintf_s(msg, TEXT("'%s' 회원을 삭제하시겠습니까?\n삭제된 데이터는 복구할 수 없습니다."), id);
    if (MessageBox(hDlg, msg, TEXT("회원 삭제"), MB_YESNO | MB_ICONWARNING) == IDYES)
        ma_DeleteMember(id);
}

INT_PTR OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    switch (LOWORD(wParam))
    {
    case IDC_BTN_START:      OnStart(hDlg);              return TRUE;
    case IDC_BTN_STOP:       OnStop(hDlg);               return TRUE;
    case IDC_BTN_KICK:       OnKick(hDlg);               return TRUE;
    case IDC_BTN_NOTICE:     OnNotice(hDlg);             return TRUE;
    case IDC_BTN_REFRESH:    ui_RefreshMemberList();     return TRUE;
    case IDC_BTN_MEMBER_DEL: OnMemberDelete(hDlg);       return TRUE;
    case IDC_BTN_LOGSAVE:    ui_SaveLog();               return TRUE;
    case IDC_BTN_LOGCLEAR:   ui_ClearLog();              return TRUE;
    case IDOK:
        // 공지 입력창에서 Enter -> 공지 전송
        if (GetFocus() == GetDlgItem(hDlg, IDC_EDIT_NOTICE))
            OnNotice(hDlg);
        return TRUE;
    case IDCANCEL:
        return OnClose(hDlg);
    }
    return FALSE;
}

INT_PTR OnAppMessage(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_APP_LOG:            ui_AddLog((TCHAR*)lParam);  return TRUE;
    case WM_APP_REFRESH_USER:   ui_RefreshUserList();       return TRUE;
    case WM_APP_REFRESH_MEMBER: ui_RefreshMemberList();     return TRUE;
    }
    return FALSE;
}

INT_PTR OnClose(HWND hDlg)
{
    if (myserver_IsRunning() &&
        MessageBox(hDlg, TEXT("서버가 실행 중입니다. 종료하시겠습니까?"), TEXT("종료"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return TRUE;

    manager_Exit();
    EndDialog(hDlg, IDCANCEL);
    return TRUE;
}
