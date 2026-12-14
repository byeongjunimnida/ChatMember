// handler.cpp - 메인 대화상자 메시지 처리
#include "std.h"

INT_PTR OnInit(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    manager_Init(hDlg);
    return TRUE;
}

// Enter 키(IDOK) : 포커스가 있는 입력창에 따라 동작을 다르게 한다.
static void OnEnter(HWND hDlg)
{
    HWND focus = GetFocus();
    if (focus == GetDlgItem(hDlg, IDC_EDIT_CHAT))           ma_SendChat();
    else if (focus == GetDlgItem(hDlg, IDC_EDIT_PW) ||
             focus == GetDlgItem(hDlg, IDC_EDIT_ID))        ma_Login();
    else if (focus == GetDlgItem(hDlg, IDC_EDIT_SEARCH))    ma_Search();
    else if (focus == GetDlgItem(hDlg, IDC_EDIT_IP) ||
             focus == GetDlgItem(hDlg, IDC_EDIT_PORT))      ma_Connect();
}

INT_PTR OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    switch (LOWORD(wParam))
    {
    case IDC_BTN_CONNECT:
    case ID_MENU_CONNECT:       ma_Connect();       return TRUE;
    case IDC_BTN_DISCONNECT:
    case ID_MENU_DISCONNECT:    ma_Disconnect();    return TRUE;
    case IDC_BTN_LOGIN:         ma_Login();         return TRUE;
    case IDC_BTN_LOGOUT:        ma_Logout();        return TRUE;
    case IDC_BTN_SIGNUP:        ma_Signup();        return TRUE;
    case IDC_BTN_SEND:          ma_SendChat();      return TRUE;
    case IDC_BTN_CHATSAVE:      ui_SaveChat();      return TRUE;
    case IDC_BTN_CHATCLEAR:     ui_ClearChat();     return TRUE;
    case IDC_BTN_SEARCH:        ma_Search();        return TRUE;
    case IDC_BTN_DETAIL:        ma_Detail();        return TRUE;
    case IDC_BTN_MYINFO:        ma_MyInfo();        return TRUE;
    case IDC_BTN_DELETE:        ma_Delete();        return TRUE;
    case ID_MENU_ABOUT:         ui_ShowAbout();     return TRUE;
    case IDOK:                  OnEnter(hDlg);      return TRUE;
    case ID_MENU_EXIT:
    case IDCANCEL:              return OnClose(hDlg);

    case IDC_LIST_USER:
        // 접속자 더블클릭 -> 귓속말 모드
        if (HIWORD(wParam) == LBN_DBLCLK)
        {
            CheckDlgButton(hDlg, IDC_CHECK_WHISPER, BST_CHECKED);
            SetFocus(GetDlgItem(hDlg, IDC_EDIT_CHAT));
        }
        return TRUE;
    }
    return FALSE;
}

INT_PTR OnNotify(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    NMHDR* nm = (NMHDR*)lParam;
    // 회원 목록 더블클릭 -> 상세 조회
    if (nm->idFrom == IDC_LIST_MEMBER && nm->code == NM_DBLCLK)
    {
        ma_Detail();
        return TRUE;
    }
    return FALSE;
}

INT_PTR OnRecv(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    char* packet = (char*)lParam;
    ma_OnRecv(packet);
    delete[] packet;
    return TRUE;
}

INT_PTR OnDisconnect(HWND hDlg, WPARAM wParam, LPARAM lParam)
{
    ma_OnDisconnect(wParam != 0);
    return TRUE;
}

INT_PTR OnClose(HWND hDlg)
{
    if (ma_IsLogin() &&
        MessageBox(hDlg, TEXT("로그인 중입니다. 종료하시겠습니까?"), TEXT("종료"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return TRUE;

    manager_Exit();
    EndDialog(hDlg, 0);
    return TRUE;
}
