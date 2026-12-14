// ui.cpp - 클라이언트 메인 화면 처리
#include "std.h"

static HWND g_hDlg;
static HWND hChatView, hChatEdit, hListUser, hListMember;

#define MAX_CHAT_TEXT   60000   // 채팅창 글자 수가 넘치면 앞부분 삭제

void ui_Init(HWND hDlg)
{
    g_hDlg = hDlg;
    hChatView = GetDlgItem(hDlg, IDC_EDIT_CHATVIEW);
    hChatEdit = GetDlgItem(hDlg, IDC_EDIT_CHAT);
    hListUser = GetDlgItem(hDlg, IDC_LIST_USER);
    hListMember = GetDlgItem(hDlg, IDC_LIST_MEMBER);

    SetDlgItemText(hDlg, IDC_EDIT_IP, DEFAULT_IP);
    SetDlgItemInt(hDlg, IDC_EDIT_PORT, SERVER_PORT, FALSE);

    // 입력 길이 제한 (1차 방어)
    SendDlgItemMessage(hDlg, IDC_EDIT_IP, EM_LIMITTEXT, 15, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_PORT, EM_LIMITTEXT, 5, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_ID, EM_LIMITTEXT, 12, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_PW, EM_LIMITTEXT, 20, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_CHAT, EM_LIMITTEXT, MAX_MSG - 1, 0);
    SendDlgItemMessage(hDlg, IDC_EDIT_SEARCH, EM_LIMITTEXT, MAX_NAME - 1, 0);
    SendMessage(hChatView, EM_LIMITTEXT, MAX_CHAT_TEXT + 10000, 0);

    // 입력 안내 문구 (Cue Banner)
    SendDlgItemMessage(hDlg, IDC_EDIT_CHAT, EM_SETCUEBANNER, TRUE, (LPARAM)L"메시지를 입력하고 Enter");
    SendDlgItemMessage(hDlg, IDC_EDIT_SEARCH, EM_SETCUEBANNER, TRUE, (LPARAM)L"이름 또는 아이디");

    ListView_SetExtendedListViewStyle(hListMember, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const TCHAR* titles[] = { TEXT("아이디"), TEXT("이름"), TEXT("상태") };
    int widths[] = { 95, 80, 60 };
    LVCOLUMN col = { 0 };
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    for (int i = 0; i < 3; i++)
    {
        col.pszText = (LPTSTR)titles[i];
        col.cx = widths[i];
        ListView_InsertColumn(hListMember, i, &col);
    }

    ui_SetConnectState(false, NULL, 0);
    ui_AddChat(TEXT("*** 서버 IP/포트를 확인하고 [연결]을 누르세요. ***"));
}

void ui_SetStatus(const TCHAR* msg)
{
    SetDlgItemText(g_hDlg, IDC_STATIC_CONN, msg);
    UpdateWindow(GetDlgItem(g_hDlg, IDC_STATIC_CONN));
}

//---------------------------------------------------------------------
// 상태에 따라 컨트롤 활성/비활성
//---------------------------------------------------------------------
void ui_SetConnectState(bool connected, const WCHAR* ip, int port)
{
    EnableWindow(GetDlgItem(g_hDlg, IDC_EDIT_IP), !connected);
    EnableWindow(GetDlgItem(g_hDlg, IDC_EDIT_PORT), !connected);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_CONNECT), !connected);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_DISCONNECT), connected);

    HMENU hMenu = GetMenu(g_hDlg);
    EnableMenuItem(hMenu, ID_MENU_CONNECT, connected ? MF_GRAYED : MF_ENABLED);
    EnableMenuItem(hMenu, ID_MENU_DISCONNECT, connected ? MF_ENABLED : MF_GRAYED);

    TCHAR buf[100];
    if (connected)
        _stprintf_s(buf, TEXT("● 연결됨 (%s:%d)"), ip, port);
    else
        _tcscpy_s(buf, TEXT("○ 연결 안 됨"));
    SetDlgItemText(g_hDlg, IDC_STATIC_CONN, buf);

    ui_SetLoginState(false, NULL);     // 연결/해제 직후에는 항상 로그아웃 상태
}

void ui_SetLoginState(bool login, const MemberInfo* info)
{
    bool connected = myclient_IsConnected();
    EnableWindow(GetDlgItem(g_hDlg, IDC_EDIT_ID), connected && !login);
    EnableWindow(GetDlgItem(g_hDlg, IDC_EDIT_PW), connected && !login);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_LOGIN), connected && !login);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_SIGNUP), connected && !login);
    EnableWindow(GetDlgItem(g_hDlg, IDC_BTN_LOGOUT), login);

    int loginCtrls[] = { IDC_EDIT_CHAT, IDC_BTN_SEND, IDC_CHECK_WHISPER, IDC_EDIT_SEARCH, IDC_BTN_SEARCH,
                         IDC_BTN_DETAIL, IDC_BTN_MYINFO, IDC_BTN_DELETE };
    for (int id : loginCtrls)
        EnableWindow(GetDlgItem(g_hDlg, id), login);

    TCHAR buf[100];
    if (login && info)
    {
        _stprintf_s(buf, TEXT("%s (%s)%s"), info->name, info->id, info->grade == GRADE_ADMIN ? TEXT(" [관리자]") : TEXT(""));
        SetDlgItemText(g_hDlg, IDC_EDIT_PW, TEXT(""));
        SetDlgItemText(g_hDlg, IDC_BTN_DELETE, info->grade == GRADE_ADMIN ? TEXT("회원 삭제") : TEXT("회원 탈퇴"));
        SetFocus(hChatEdit);

        TCHAR title[128];
        _stprintf_s(title, TEXT("채팅 회원관리 클라이언트 - %s"), info->id);
        SetWindowText(g_hDlg, title);
    }
    else
    {
        _tcscpy_s(buf, TEXT("로그인 안 됨"));
        SendMessage(hListUser, LB_RESETCONTENT, 0, 0);
        ListView_DeleteAllItems(hListMember);
        SetWindowText(g_hDlg, TEXT("채팅 회원관리 클라이언트"));
    }
    SetDlgItemText(g_hDlg, IDC_STATIC_LOGIN, buf);
}

//---------------------------------------------------------------------
// 입력값 읽기 + 검증
//---------------------------------------------------------------------
static void ShowInputError(int ctrlId, const TCHAR* msg)
{
    MessageBox(g_hDlg, msg, TEXT("입력 오류"), MB_ICONWARNING);
    HWND h = GetDlgItem(g_hDlg, ctrlId);
    SetFocus(h);
    SendMessage(h, EM_SETSEL, 0, -1);
}

bool ui_GetServerInfo(WCHAR* ip, int ipSize, int* port)
{
    GetDlgItemText(g_hDlg, IDC_EDIT_IP, ip, ipSize);
    str_Trim(ip);
    if (ip[0] == 0)
    {
        ShowInputError(IDC_EDIT_IP, TEXT("서버 IP 를 입력하세요."));
        return false;
    }
    IN_ADDR tmp;
    if (InetPtonW(AF_INET, ip, &tmp) != 1)
    {
        ShowInputError(IDC_EDIT_IP, TEXT("IP 주소 형식이 올바르지 않습니다.\n예) 127.0.0.1"));
        return false;
    }

    BOOL ok = FALSE;
    UINT p = GetDlgItemInt(g_hDlg, IDC_EDIT_PORT, &ok, FALSE);
    if (!ok || p < 1024 || p > 65535)
    {
        ShowInputError(IDC_EDIT_PORT, TEXT("포트 번호는 1024 ~ 65535 사이로 입력하세요."));
        return false;
    }
    *port = (int)p;
    return true;
}

bool ui_GetLogin(WCHAR* id, WCHAR* pw)
{
    GetDlgItemText(g_hDlg, IDC_EDIT_ID, id, MAX_ID);
    GetDlgItemText(g_hDlg, IDC_EDIT_PW, pw, MAX_PW);
    str_Trim(id);

    if (id[0] == 0) { ShowInputError(IDC_EDIT_ID, TEXT("아이디를 입력하세요.")); return false; }
    if (pw[0] == 0) { ShowInputError(IDC_EDIT_PW, TEXT("비밀번호를 입력하세요.")); return false; }

    const WCHAR* err = NULL;
    if (!valid_Id(id, &err)) { ShowInputError(IDC_EDIT_ID, err); return false; }
    return true;
}

bool ui_GetChat(WCHAR* msg, int msgSize, WCHAR* to, int toSize, bool* whisper)
{
    GetWindowText(hChatEdit, msg, msgSize);
    const WCHAR* err = NULL;
    if (!valid_Message(msg, &err))
    {
        SetFocus(hChatEdit);
        return false;   // 빈 메시지는 조용히 무시
    }

    *whisper = IsDlgButtonChecked(g_hDlg, IDC_CHECK_WHISPER) == BST_CHECKED;
    if (*whisper)
    {
        int idx = (int)SendMessage(hListUser, LB_GETCURSEL, 0, 0);
        if (idx == LB_ERR)
        {
            MessageBox(g_hDlg, TEXT("귓속말을 보낼 사용자를 접속자 목록에서 선택하세요."), TEXT("알림"), MB_ICONINFORMATION);
            return false;
        }
        if ((int)SendMessage(hListUser, LB_GETTEXTLEN, idx, 0) >= toSize)
            return false;
        SendMessage(hListUser, LB_GETTEXT, idx, (LPARAM)to);
    }

    SetWindowText(hChatEdit, TEXT(""));
    SetFocus(hChatEdit);
    return true;
}

void ui_GetSearchKeyword(WCHAR* keyword, int size)
{
    GetDlgItemText(g_hDlg, IDC_EDIT_SEARCH, keyword, size);
    str_Trim(keyword);
}

bool ui_GetSelectedMember(WCHAR* id, int size)
{
    int idx = ListView_GetNextItem(hListMember, -1, LVNI_SELECTED);
    if (idx == -1)
        return false;
    ListView_GetItemText(hListMember, idx, 0, id, size);
    return id[0] != 0;
}

void ui_FocusPassword()
{
    HWND h = GetDlgItem(g_hDlg, IDC_EDIT_PW);
    SetWindowText(h, TEXT(""));
    SetFocus(h);
}

//---------------------------------------------------------------------
// 출력
//---------------------------------------------------------------------
void ui_AddChat(const TCHAR* fmt, ...)
{
    TCHAR buf[MAX_MSG + 128];
    va_list args;
    va_start(args, fmt);
    _vstprintf_s(buf, fmt, args);
    va_end(args);
    _tcscat_s(buf, TEXT("\r\n"));

    int len = GetWindowTextLength(hChatView);
    if (len > MAX_CHAT_TEXT)
    {
        // 앞부분 1/3 삭제
        SendMessage(hChatView, EM_SETSEL, 0, len / 3);
        SendMessage(hChatView, EM_REPLACESEL, FALSE, (LPARAM)TEXT(""));
        len = GetWindowTextLength(hChatView);
    }
    SendMessage(hChatView, EM_SETSEL, len, len);
    SendMessage(hChatView, EM_REPLACESEL, FALSE, (LPARAM)buf);
    SendMessage(hChatView, EM_SCROLLCARET, 0, 0);
}

void ui_SetUserList(PACK_USERLIST* p)
{
    // 선택 상태 유지 (귓속말 대상)
    WCHAR selected[MAX_ID] = L"";
    int idx = (int)SendMessage(hListUser, LB_GETCURSEL, 0, 0);
    if (idx != LB_ERR && SendMessage(hListUser, LB_GETTEXTLEN, idx, 0) < MAX_ID)
        SendMessage(hListUser, LB_GETTEXT, idx, (LPARAM)selected);

    SendMessage(hListUser, LB_RESETCONTENT, 0, 0);
    int count = min(max(p->count, 0), MAX_USER);
    for (int i = 0; i < count; i++)
    {
        SAFE_TERM(p->ids[i]);
        SendMessage(hListUser, LB_ADDSTRING, 0, (LPARAM)p->ids[i]);
    }

    if (selected[0])
        SendMessage(hListUser, LB_SELECTSTRING, -1, (LPARAM)selected);

    TCHAR title[32];
    _stprintf_s(title, TEXT("접속자 %d명"), count);

    SetDlgItemText(g_hDlg, IDC_GROUP_USER, title);
}

void ui_SetMemberList(PACK_MEMBER_SELECTALL_ACK* p)
{
    ListView_DeleteAllItems(hListMember);
    int count = min(max(p->count, 0), MAX_LIST);
    for (int i = 0; i < count; i++)
    {
        MemberInfo* m = &p->list[i];
        SAFE_TERM(m->id); SAFE_TERM(m->name);

        LVITEM item = { 0 };
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = m->id;
        ListView_InsertItem(hListMember, &item);
        ListView_SetItemText(hListMember, i, 1, m->name);
        ListView_SetItemText(hListMember, i, 2, (LPTSTR)(m->online ? TEXT("● 접속") : TEXT("-")));
    }

    TCHAR buf[64];
    if (p->total > count)
        _stprintf_s(buf, TEXT("검색 결과 %d명 (상위 %d명 표시)"), p->total, count);
    else
        _stprintf_s(buf, TEXT("검색 결과 %d명"), p->total);
    SetDlgItemText(g_hDlg, IDC_STATIC_MEMBER, buf);
}

void ui_SaveChat()
{
    int len = GetWindowTextLength(hChatView);
    if (len == 0)
    {
        MessageBox(g_hDlg, TEXT("저장할 대화 내용이 없습니다."), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }

    // 파일 저장 대화상자
    TCHAR fileName[MAX_PATH];
    SYSTEMTIME st;
    GetLocalTime(&st);
    _stprintf_s(fileName, TEXT("chat_%04d%02d%02d_%02d%02d.txt"), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);

    OPENFILENAME ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hDlg;
    ofn.lpstrFilter = TEXT("텍스트 파일 (*.txt)\0*.txt\0모든 파일\0*.*\0");
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = TEXT("txt");
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileName(&ofn))
        return;

    TCHAR* text = new TCHAR[len + 1];
    GetWindowText(hChatView, text, len + 1);

    FILE* fp = NULL;
    if (_tfopen_s(&fp, fileName, TEXT("w, ccs=UTF-8")) == 0 && fp)
    {
        // 에디트의 \r\n 을 그대로 쓰면 \r\r\n 이 되므로 \r 은 제거
        for (TCHAR* c = text; *c; c++)
            if (*c != TEXT('\r')) _fputtc(*c, fp);
        fclose(fp);
        MessageBox(g_hDlg, TEXT("대화 내용을 저장했습니다."), TEXT("저장 완료"), MB_ICONINFORMATION);
    }
    else
        MessageBox(g_hDlg, TEXT("파일을 저장할 수 없습니다."), TEXT("오류"), MB_ICONERROR);

    delete[] text;
}

void ui_ClearChat()
{
    SetWindowText(hChatView, TEXT(""));
}

void ui_ShowAbout()
{
    MessageBox(g_hDlg,
        TEXT("TCP 기반 채팅 + 회원관리 클라이언트\n\n")
        TEXT("- Win32 API 대화상자 기반 UI\n")
        TEXT("- 1:N 채팅 / 귓속말 / 접속자 목록\n")
        TEXT("- 회원가입(중복확인) / 조회 / 검색 / 수정 / 탈퇴\n")
        TEXT("- 관리자(admin) 계정은 다른 회원 수정/삭제 가능\n\n")
        TEXT("기본 관리자 : admin / admin1234"),
        TEXT("프로그램 정보"), MB_ICONINFORMATION);
}
