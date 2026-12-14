// ServerDlg.cpp - 서버 화면
#include "std.h"

INT_PTR CServerDlg::DoModal(HINSTANCE hInst)
{
    return DialogBoxParam(hInst, MAKEINTRESOURCE(IDD_SERVER), NULL, DlgProc, (LPARAM)this);
}

// 정적 대화상자 프로시저 -> 객체의 멤버 함수로 연결
INT_PTR CALLBACK CServerDlg::DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    CServerDlg* self;
    if (msg == WM_INITDIALOG)
    {
        self = (CServerDlg*)lParam;
        self->m_hDlg = hDlg;
        SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)self);
    }
    else
        self = (CServerDlg*)GetWindowLongPtr(hDlg, DWLP_USER);

    return self ? self->HandleMessage(msg, wParam, lParam) : FALSE;
}

INT_PTR CServerDlg::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG: OnInit();                                   return TRUE;
    case WM_COMMAND:    OnCommand(LOWORD(wParam), HIWORD(wParam));  return TRUE;
    case WM_TIMER:      OnTimer(wParam);                            return TRUE;
    case WM_SOCKET:     m_server.OnSocketMessage(wParam, lParam);   return TRUE;
    case WM_CLOSE:      OnClose();                                  return TRUE;
    case WM_NOTIFY:
    {
        NMHDR* nm = (NMHDR*)lParam;
        if (nm->idFrom == IDC_LIST_MEMBER && nm->code == LVN_ITEMCHANGED)
        {
            // 선택한 회원의 현재 등급을 콤보박스에 표시
            std::wstring g = GetSelectedText(m_hMember, 4);
            int sel = g == L"관리자" ? 2 : (g == L"VIP" ? 1 : 0);
            SendDlgItemMessage(m_hDlg, IDC_COMBO_GRADE, CB_SETCURSEL, sel, 0);
        }
        return TRUE;
    }
    }
    return FALSE;
}

//---------------------------------------------------------------------
// 초기화
//---------------------------------------------------------------------
void CServerDlg::InitListView(HWND hList, const wchar_t** titles, const int* widths, int count)
{
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    LVCOLUMN col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    for (int i = 0; i < count; i++)
    {
        col.pszText = (LPWSTR)titles[i];
        col.cx = widths[i];
        ListView_InsertColumn(hList, i, &col);
    }
}

void CServerDlg::OnInit()
{
    m_hSession = GetDlgItem(m_hDlg, IDC_LIST_SESSION);
    m_hMember = GetDlgItem(m_hDlg, IDC_LIST_MEMBER);
    g_log.Init(GetDlgItem(m_hDlg, IDC_LIST_LOG));

    const wchar_t* st[] = { L"주소", L"아이디", L"채팅방", L"채팅수", L"접속시간" };
    const int sw[] = { 120, 70, 70, 45, 60 };
    InitListView(m_hSession, st, sw, 5);

    const wchar_t* mt[] = { L"아이디", L"이름", L"전화번호", L"이메일", L"등급", L"상태", L"가입일", L"최근 로그인", L"횟수" };
    const int mw[] = { 75, 60, 100, 140, 50, 55, 110, 110, 40 };
    InitListView(m_hMember, mt, mw, 9);

    const wchar_t* fields[] = { L"전체", L"아이디", L"이름", L"전화번호" };
    for (auto f : fields) SendDlgItemMessage(m_hDlg, IDC_COMBO_FIELD, CB_ADDSTRING, 0, (LPARAM)f);
    SendDlgItemMessage(m_hDlg, IDC_COMBO_FIELD, CB_SETCURSEL, 0, 0);

    const wchar_t* grades[] = { L"일반", L"VIP", L"관리자" };
    for (auto g : grades) SendDlgItemMessage(m_hDlg, IDC_COMBO_GRADE, CB_ADDSTRING, 0, (LPARAM)g);
    SendDlgItemMessage(m_hDlg, IDC_COMBO_GRADE, CB_SETCURSEL, 0, 0);

    SetDlgItemInt(m_hDlg, IDC_EDIT_PORT, DEFAULT_PORT, FALSE);
    SendDlgItemMessage(m_hDlg, IDC_EDIT_PORT, EM_LIMITTEXT, 5, 0);
    SendDlgItemMessage(m_hDlg, IDC_EDIT_NOTICE, EM_LIMITTEXT, 200, 0);
    SendDlgItemMessage(m_hDlg, IDC_EDIT_KEYWORD, EM_SETCUEBANNER, TRUE, (LPARAM)L"검색어");

    m_server.Init(this);
    OnSearch(true);
    LOG(L"[서버] 프로그램 시작 - [서버 시작]을 누르세요.");
}

//---------------------------------------------------------------------
// 명령
//---------------------------------------------------------------------
void CServerDlg::OnCommand(int id, int code)
{
    switch (id)
    {
    case IDC_BTN_START:  OnStart();         break;
    case IDC_BTN_STOP:   OnStop();          break;
    case IDC_BTN_KICK:   OnKick();          break;
    case IDC_BTN_NOTICE: OnNotice();        break;
    case IDC_BTN_SEARCH: OnSearch(false);   break;
    case IDC_BTN_ALL:    OnSearch(true);    break;
    case IDC_BTN_GRADE:  OnGradeChange();   break;
    case IDC_BTN_BAN:    OnBanToggle();     break;
    case IDC_BTN_DELETE: OnDelete();        break;
    case IDC_BTN_OPENLOG:
        ShellExecuteW(m_hDlg, L"open", g_log.LogDir().c_str(), NULL, NULL, SW_SHOWNORMAL);
        break;
    case IDOK:
    {
        HWND focus = GetFocus();
        if (focus == GetDlgItem(m_hDlg, IDC_EDIT_NOTICE)) OnNotice();
        else if (focus == GetDlgItem(m_hDlg, IDC_EDIT_KEYWORD)) OnSearch(false);
        break;
    }
    case IDCANCEL: OnClose(); break;
    }
}

void CServerDlg::OnTimer(UINT_PTR id)
{
    if (id == IDT_STATS)
        UpdateStats();
    else if (id == IDT_HEARTBEAT)
        m_server.CheckTimeout();
}

void CServerDlg::OnClose()
{
    if (m_server.IsRunning() &&
        MessageBox(m_hDlg, L"서버가 실행 중입니다. 종료하시겠습니까?", L"종료", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    m_server.Stop();
    EndDialog(m_hDlg, 0);
}

std::wstring CServerDlg::GetText(int id)
{
    wchar_t buf[512];
    GetDlgItemTextW(m_hDlg, id, buf, 512);
    return Validator::Trim(buf);
}

std::wstring CServerDlg::GetSelectedText(HWND hList, int col)
{
    int idx = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (idx < 0) return L"";
    wchar_t buf[256] = L"";
    ListView_GetItemText(hList, idx, col, buf, 256);
    return buf;
}

void CServerDlg::OnStart()
{
    BOOL ok = FALSE;
    UINT port = GetDlgItemInt(m_hDlg, IDC_EDIT_PORT, &ok, FALSE);
    if (!ok || port < 1024 || port > 65535)
    {
        MessageBox(m_hDlg, L"포트 번호는 1024 ~ 65535 사이로 입력하세요.", L"입력 오류", MB_ICONWARNING);
        return;
    }
    if (!m_server.Start(m_hDlg, (int)port))
    {
        MessageBox(m_hDlg, L"서버를 시작하지 못했습니다.\n이미 사용 중인 포트인지 확인하세요.", L"오류", MB_ICONERROR);
        return;
    }
    EnableWindow(GetDlgItem(m_hDlg, IDC_BTN_START), FALSE);
    EnableWindow(GetDlgItem(m_hDlg, IDC_EDIT_PORT), FALSE);
    EnableWindow(GetDlgItem(m_hDlg, IDC_BTN_STOP), TRUE);
    SetTimer(m_hDlg, IDT_STATS, 1000, NULL);
    SetTimer(m_hDlg, IDT_HEARTBEAT, 5000, NULL);
    UpdateStats();
}

void CServerDlg::OnStop()
{
    if (MessageBox(m_hDlg, L"서버를 중지하면 모든 접속이 끊어집니다. 계속할까요?", L"서버 중지", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    KillTimer(m_hDlg, IDT_STATS);
    KillTimer(m_hDlg, IDT_HEARTBEAT);
    m_server.Stop();
    EnableWindow(GetDlgItem(m_hDlg, IDC_BTN_START), TRUE);
    EnableWindow(GetDlgItem(m_hDlg, IDC_EDIT_PORT), TRUE);
    EnableWindow(GetDlgItem(m_hDlg, IDC_BTN_STOP), FALSE);
    UpdateStats();
    OnMemberChanged();
}

void CServerDlg::OnKick()
{
    std::wstring id = GetSelectedText(m_hSession, 1);
    if (id.empty() || id == L"-")
    {
        MessageBox(m_hDlg, L"로그인한 세션을 선택하세요.", L"알림", MB_ICONINFORMATION);
        return;
    }
    if (MessageBox(m_hDlg, (id + L" 님을 강제 퇴장시키겠습니까?").c_str(), L"강제 퇴장", MB_YESNO | MB_ICONQUESTION) == IDYES)
        m_server.Kick(id, L"서버 관리자에 의해 강제 퇴장되었습니다.");
}

void CServerDlg::OnNotice()
{
    std::wstring msg = GetText(IDC_EDIT_NOTICE);
    std::wstring err = Validator::Message(msg);
    if (!err.empty()) { MessageBox(m_hDlg, err.c_str(), L"입력 오류", MB_ICONWARNING); return; }
    if (!m_server.IsRunning()) { MessageBox(m_hDlg, L"서버가 실행 중이 아닙니다.", L"알림", MB_ICONINFORMATION); return; }
    m_server.Notice(msg);
    SetDlgItemTextW(m_hDlg, IDC_EDIT_NOTICE, L"");
}

//---------------------------------------------------------------------
// 회원 관리
//---------------------------------------------------------------------
void CServerDlg::OnSearch(bool all)
{
    int field = (int)SendDlgItemMessage(m_hDlg, IDC_COMBO_FIELD, CB_GETCURSEL, 0, 0);
    std::wstring keyword = all ? L"" : GetText(IDC_EDIT_KEYWORD);
    if (all) SetDlgItemTextW(m_hDlg, IDC_EDIT_KEYWORD, L"");

    std::vector<MemberRecord*> list = m_server.DB().Search(field, keyword);

    SendMessage(m_hMember, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(m_hMember);
    for (int i = 0; i < (int)list.size(); i++)
    {
        MemberRecord* m = list[i];
        bool online = false;
        for (auto& kv : m_server.Sessions())
            if (kv.second->id == m->id) online = true;

        LVITEM item = {};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = (LPWSTR)m->id.c_str();
        ListView_InsertItem(m_hMember, &item);
        ListView_SetItemText(m_hMember, i, 1, (LPWSTR)m->name.c_str());
        ListView_SetItemText(m_hMember, i, 2, (LPWSTR)m->phone.c_str());
        ListView_SetItemText(m_hMember, i, 3, (LPWSTR)m->email.c_str());
        ListView_SetItemText(m_hMember, i, 4, (LPWSTR)GradeName(m->grade));
        ListView_SetItemText(m_hMember, i, 5, (LPWSTR)(m->banned ? L"정지" : (online ? L"접속중" : L"정상")));
        ListView_SetItemText(m_hMember, i, 6, (LPWSTR)m->joinDate.c_str());
        ListView_SetItemText(m_hMember, i, 7, (LPWSTR)m->lastLogin.c_str());
        std::wstring cnt = std::to_wstring(m->loginCount);
        ListView_SetItemText(m_hMember, i, 8, (LPWSTR)cnt.c_str());
    }
    SendMessage(m_hMember, WM_SETREDRAW, TRUE, 0);

    std::wstring text = Util::Format(L"검색 결과 %d명 / 전체 회원 %d명", (int)list.size(), m_server.DB().Count());
    SetDlgItemTextW(m_hDlg, IDC_STATIC_COUNT, text.c_str());
}

void CServerDlg::OnGradeChange()
{
    std::wstring id = GetSelectedText(m_hMember, 0);
    if (id.empty()) { MessageBox(m_hDlg, L"회원을 선택하세요.", L"알림", MB_ICONINFORMATION); return; }
    if (id == L"admin") { MessageBox(m_hDlg, L"기본 관리자의 등급은 바꿀 수 없습니다.", L"알림", MB_ICONWARNING); return; }

    static const int grades[] = { GRADE_NORMAL, GRADE_VIP, GRADE_ADMIN };
    int sel = (int)SendDlgItemMessage(m_hDlg, IDC_COMBO_GRADE, CB_GETCURSEL, 0, 0);
    int grade = grades[sel < 0 ? 0 : sel];

    m_server.DB().SetGrade(id, grade);
    m_server.OnMemberGradeChanged(id, grade);
    LOG(L"[관리] 서버에서 %s 등급을 %s(으)로 변경", id.c_str(), GradeName(grade));
    OnSearch(false);
}

void CServerDlg::OnBanToggle()
{
    std::wstring id = GetSelectedText(m_hMember, 0);
    if (id.empty()) { MessageBox(m_hDlg, L"회원을 선택하세요.", L"알림", MB_ICONINFORMATION); return; }
    if (id == L"admin") { MessageBox(m_hDlg, L"기본 관리자는 정지할 수 없습니다.", L"알림", MB_ICONWARNING); return; }

    MemberRecord* m = m_server.DB().Find(id);
    if (!m) return;
    bool ban = !m->banned;
    std::wstring q = id + (ban ? L" 회원을 이용 정지하시겠습니까?" : L" 회원의 정지를 해제하시겠습니까?");
    if (MessageBox(m_hDlg, q.c_str(), L"확인", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    m_server.DB().SetBanned(id, ban);
    if (ban) m_server.Kick(id, L"관리자에 의해 이용이 정지되었습니다.");
    LOG(L"[관리] 서버에서 %s %s", id.c_str(), ban ? L"이용 정지" : L"정지 해제");
    OnSearch(false);
}

void CServerDlg::OnDelete()
{
    std::wstring id = GetSelectedText(m_hMember, 0);
    if (id.empty()) { MessageBox(m_hDlg, L"회원을 선택하세요.", L"알림", MB_ICONINFORMATION); return; }
    if (id == L"admin") { MessageBox(m_hDlg, L"기본 관리자는 삭제할 수 없습니다.", L"알림", MB_ICONWARNING); return; }

    std::wstring q = id + L" 회원을 삭제하시겠습니까?\n삭제 후에는 복구할 수 없습니다.";
    if (MessageBox(m_hDlg, q.c_str(), L"회원 삭제", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
        return;

    m_server.OnMemberDeleted(id);
    m_server.DB().Remove(id);
    LOG(L"[관리] 서버에서 %s 회원 삭제", id.c_str());
    OnSearch(false);
}

//---------------------------------------------------------------------
// 화면 갱신 (IServerEvent)
//---------------------------------------------------------------------
void CServerDlg::OnSessionChanged()
{
    SendMessage(m_hSession, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(m_hSession);
    int i = 0;
    ULONGLONG now = GetTickCount64();
    for (auto& kv : m_server.Sessions())
    {
        CSession* s = kv.second;
        std::wstring addr = s->Address();
        std::wstring id = s->IsLogin() ? s->id : L"-";
        std::wstring room = s->room >= 0 ? ROOM_NAMES[s->room] : L"-";
        std::wstring chats = std::to_wstring(s->chatCount);
        ULONGLONG sec = (now - s->connectTick) / 1000;
        std::wstring dur = Util::Format(L"%02d:%02d", (int)(sec / 60), (int)(sec % 60));

        LVITEM item = {};
        item.mask = LVIF_TEXT;
        item.iItem = i;
        item.pszText = (LPWSTR)addr.c_str();
        ListView_InsertItem(m_hSession, &item);
        ListView_SetItemText(m_hSession, i, 1, (LPWSTR)id.c_str());
        ListView_SetItemText(m_hSession, i, 2, (LPWSTR)room.c_str());
        ListView_SetItemText(m_hSession, i, 3, (LPWSTR)chats.c_str());
        ListView_SetItemText(m_hSession, i, 4, (LPWSTR)dur.c_str());
        i++;
    }
    SendMessage(m_hSession, WM_SETREDRAW, TRUE, 0);
    UpdateStats();
}

void CServerDlg::OnMemberChanged()
{
    OnSearch(false);
}

void CServerDlg::UpdateStats()
{
    std::wstring text;
    if (m_server.IsRunning())
    {
        ULONGLONG up = m_server.UptimeSec();
        text = Util::Format(L"● 실행 중  |  접속 %d  로그인 %d  |  채팅 %d건  |  가동 %02d:%02d:%02d",
            (int)m_server.Sessions().size(), m_server.LoginCount(), m_server.TotalChats(),
            (int)(up / 3600), (int)(up / 60 % 60), (int)(up % 60));
    }
    else
        text = L"○ 서버 중지됨";
    SetDlgItemTextW(m_hDlg, IDC_STATIC_STATS, text.c_str());
}
