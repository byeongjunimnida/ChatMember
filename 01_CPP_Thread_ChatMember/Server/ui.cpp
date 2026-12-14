// ui.cpp - 서버 화면 처리
#include "std.h"

static HWND g_hDlg;
static HWND hListLog, hListUser, hListMember;

#define MAX_LOG_LINE    1000    // 로그가 너무 많아지면 오래된 것부터 삭제

void ui_Init(HWND hDlg)
{
    g_hDlg = hDlg;
    hListLog = GetDlgItem(hDlg, IDC_LIST_LOG);
    hListUser = GetDlgItem(hDlg, IDC_LIST_USER);
    hListMember = GetDlgItem(hDlg, IDC_LIST_MEMBER);

    SetDlgItemInt(hDlg, IDC_EDIT_PORT, SERVER_PORT, FALSE);
    SendDlgItemMessage(hDlg, IDC_EDIT_PORT, EM_LIMITTEXT, 5, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_NOTICE, EM_LIMITTEXT, MAX_MSG - 10, 0);
    SendMessage(hListLog, LB_SETHORIZONTALEXTENT, 1200, 0);

    // 회원 목록 리스트뷰 컬럼 구성
    ListView_SetExtendedListViewStyle(hListMember, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const TCHAR* titles[] = { TEXT("아이디"), TEXT("이름"), TEXT("전화번호"), TEXT("나이"), TEXT("등급"), TEXT("가입일"), TEXT("상태") };
    int widths[] = { 80, 70, 110, 45, 55, 90, 55 };
    LVCOLUMN col = { 0 };
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    for (int i = 0; i < 7; i++)
    {
        col.pszText = (LPTSTR)titles[i];
        col.cx = widths[i];
        ListView_InsertColumn(hListMember, i, &col);
    }
}

//---------------------------------------------------------------------
// 다른 스레드에서 호출되는 함수 : 직접 컨트롤을 건드리지 않고 PostMessage
//---------------------------------------------------------------------
void ui_Log(const TCHAR* fmt, ...)
{
    TCHAR body[512];
    va_list args;
    va_start(args, fmt);
    _vstprintf_s(body, fmt, args);
    va_end(args);

    SYSTEMTIME st;
    GetLocalTime(&st);

    TCHAR* line = (TCHAR*)malloc(600 * sizeof(TCHAR));
    if (line == NULL) return;
    _stprintf_s(line, 600, TEXT("%02d:%02d:%02d  %s"), st.wHour, st.wMinute, st.wSecond, body);

    if (!PostMessage(g_hDlg, WM_APP_LOG, 0, (LPARAM)line))
        free(line);
}

void ui_RequestRefresh(bool user, bool member)
{
    if (user)   PostMessage(g_hDlg, WM_APP_REFRESH_USER, 0, 0);
    if (member) PostMessage(g_hDlg, WM_APP_REFRESH_MEMBER, 0, 0);
}

//---------------------------------------------------------------------
// UI 스레드 함수
//---------------------------------------------------------------------
void ui_AddLog(TCHAR* msg)
{
    int count = (int)SendMessage(hListLog, LB_GETCOUNT, 0, 0);
    if (count >= MAX_LOG_LINE)
        SendMessage(hListLog, LB_DELETESTRING, 0, 0);

    int idx = (int)SendMessage(hListLog, LB_ADDSTRING, 0, (LPARAM)msg);
    SendMessage(hListLog, LB_SETTOPINDEX, idx, 0);   // 자동 스크롤
    free(msg);
}

void ui_RefreshUserList()
{
    WCHAR ids[MAX_USER][MAX_ID];
    int n = myserver_GetUserList(ids, MAX_USER);

    SendMessage(hListUser, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < n; i++)
        SendMessage(hListUser, LB_ADDSTRING, 0, (LPARAM)ids[i]);

    TCHAR buf[64];
    _stprintf_s(buf, TEXT("접속 %d명 / 로그인 %d명"), myserver_GetClientCount(), n);
    SetDlgItemText(g_hDlg, IDC_STATIC_COUNT, buf);
}

void ui_RefreshMemberList()
{
    static MemberInfo list[MAX_MEMBER];
    int total = 0;
    int n = member_Search(L"", list, MAX_MEMBER, &total);

    ListView_DeleteAllItems(hListMember);
    for (int i = 0; i < n; i++)
    {
        TCHAR buf[64];
        LVITEM item = { 0 };
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = list[i].id;
        ListView_InsertItem(hListMember, &item);

        ListView_SetItemText(hListMember, i, 1, list[i].name);
        ListView_SetItemText(hListMember, i, 2, list[i].phone);
        _stprintf_s(buf, TEXT("%d"), list[i].age);
        ListView_SetItemText(hListMember, i, 3, buf);
        ListView_SetItemText(hListMember, i, 4, (LPTSTR)(list[i].grade == GRADE_ADMIN ? TEXT("관리자") : TEXT("일반")));
        _stprintf_s(buf, TEXT("%04d-%02d-%02d"), list[i].joinDate.wYear, list[i].joinDate.wMonth, list[i].joinDate.wDay);
        ListView_SetItemText(hListMember, i, 5, buf);
        ListView_SetItemText(hListMember, i, 6, (LPTSTR)(list[i].online ? TEXT("접속중") : TEXT("-")));
    }

    TCHAR buf[32];
    _stprintf_s(buf, TEXT("회원 %d명"), total);
    SetDlgItemText(g_hDlg, IDC_STATIC_MEMBERCOUNT, buf);
}

void ui_SetServerState(bool running, int port)
{
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_START), !running);
    EnableWindow(GetDlgItem(g_hDlg, IDC_EDIT_PORT), !running);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_STOP), running);

    TCHAR buf[128];
    if (running)
        _stprintf_s(buf, TEXT("서버 실행 중 (포트 %d)"), port);
    else
        _stprintf_s(buf, TEXT("서버 중지됨"));
    SetDlgItemText(g_hDlg, IDC_STATIC_STATUS, buf);

    _stprintf_s(buf, running ? TEXT("채팅 회원관리 서버 - 실행 중 :%d") : TEXT("채팅 회원관리 서버"), port);
    SetWindowText(g_hDlg, buf);
}

// 포트 번호 검증 : 1024 ~ 65535
int ui_GetPort()
{
    BOOL ok = FALSE;
    UINT port = GetDlgItemInt(g_hDlg, IDC_EDIT_PORT, &ok, FALSE);
    if (!ok || port < 1024 || port > 65535)
    {
        MessageBox(g_hDlg, TEXT("포트 번호는 1024 ~ 65535 사이로 입력하세요."), TEXT("입력 오류"), MB_ICONWARNING);
        SetFocus(GetDlgItem(g_hDlg, IDC_EDIT_PORT));
        return -1;
    }
    return (int)port;
}

bool ui_GetSelectedUser(WCHAR* id, int size)
{
    int idx = (int)SendMessage(hListUser, LB_GETCURSEL, 0, 0);
    if (idx == LB_ERR)
    {
        MessageBox(g_hDlg, TEXT("강제 퇴장할 사용자를 선택하세요."), TEXT("알림"), MB_ICONINFORMATION);
        return false;
    }
    if ((int)SendMessage(hListUser, LB_GETTEXTLEN, idx, 0) >= size)
        return false;
    SendMessage(hListUser, LB_GETTEXT, idx, (LPARAM)id);
    return true;
}

bool ui_GetSelectedMember(WCHAR* id, int size)
{
    int idx = ListView_GetNextItem(hListMember, -1, LVNI_SELECTED);
    if (idx == -1)
    {
        MessageBox(g_hDlg, TEXT("삭제할 회원을 목록에서 선택하세요."), TEXT("알림"), MB_ICONINFORMATION);
        return false;
    }
    ListView_GetItemText(hListMember, idx, 0, id, size);
    return true;
}

bool ui_GetNotice(WCHAR* msg, int size)
{
    GetDlgItemText(g_hDlg, IDC_EDIT_NOTICE, msg, size);
    str_Trim(msg);
    const WCHAR* err = NULL;
    if (!valid_Message(msg, &err))
    {
        MessageBox(g_hDlg, err, TEXT("입력 오류"), MB_ICONWARNING);
        return false;
    }
    SetDlgItemText(g_hDlg, IDC_EDIT_NOTICE, TEXT(""));
    return true;
}

// 로그를 UTF-8(BOM) 텍스트 파일로 저장
void ui_SaveLog()
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    TCHAR fileName[MAX_PATH];
    _stprintf_s(fileName, TEXT("server_log_%04d%02d%02d_%02d%02d%02d.txt"),
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    FILE* fp = NULL;
    if (_tfopen_s(&fp, fileName, TEXT("w, ccs=UTF-8")) != 0 || fp == NULL)
    {
        MessageBox(g_hDlg, TEXT("로그 파일을 만들 수 없습니다."), TEXT("오류"), MB_ICONERROR);
        return;
    }

    int count = (int)SendMessage(hListLog, LB_GETCOUNT, 0, 0);
    TCHAR line[700];
    for (int i = 0; i < count; i++)
    {
        if (SendMessage(hListLog, LB_GETTEXTLEN, i, 0) >= _countof(line)) continue;
        SendMessage(hListLog, LB_GETTEXT, i, (LPARAM)line);
        _ftprintf(fp, TEXT("%s\n"), line);
    }
    fclose(fp);

    TCHAR msg[MAX_PATH + 64];
    _stprintf_s(msg, TEXT("%d줄을 저장했습니다.\n%s"), count, fileName);
    MessageBox(g_hDlg, msg, TEXT("로그 저장"), MB_ICONINFORMATION);
}

void ui_ClearLog()
{
    SendMessage(hListLog, LB_RESETCONTENT, 0, 0);
}
