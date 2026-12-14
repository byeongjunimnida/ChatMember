// MainDlg.cpp - 메인 화면
#include "std.h"
#include <commdlg.h>

#define IDT_RECONNECT       10
#define IDT_PING_UI         11
#define MAX_RETRY           5
#define RECONNECT_MS        3000
#define MAX_VIEW_TEXT       60000

//---------------------------------------------------------------------
// 메시지 분배
//---------------------------------------------------------------------
INT_PTR CMainDlg::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG: OnInit(); return FALSE;
    case WM_COMMAND:    OnCommand(LOWORD(wParam), HIWORD(wParam)); return TRUE;
    case WM_NOTIFY:     OnNotify((NMHDR*)lParam); return TRUE;
    case WM_TIMER:      OnTimer(wParam); return TRUE;
    case WM_CLOSE:      Logout(true); return TRUE;
    }
    return FALSE;
}

static void AddColumns(HWND hList, const wchar_t** titles, const int* widths, int n)
{
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNW col = {};
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    for (int i = 0; i < n; i++)
    {
        col.pszText = (LPWSTR)titles[i];
        col.cx = widths[i];
        ListView_InsertColumn(hList, i, &col);
    }
}

static void AddRow(HWND hList, int row, const std::vector<std::wstring>& cols)
{
    LVITEMW item = {};
    item.mask = LVIF_TEXT;
    item.iItem = row;
    item.pszText = (LPWSTR)cols[0].c_str();
    ListView_InsertItem(hList, &item);
    for (int i = 1; i < (int)cols.size(); i++)
        ListView_SetItemText(hList, row, i, (LPWSTR)cols[i].c_str());
}

void CMainDlg::OnInit()
{
    g_net.SetListener(this);
    m_hView = GetDlgItem(m_hDlg, IDC_ED_VIEW);
    m_hUsers = GetDlgItem(m_hDlg, IDC_LV_USERS);
    m_hMembers = GetDlgItem(m_hDlg, IDC_LV_MEMBERS);

    const wchar_t* ut[] = { L"아이디", L"이름", L"등급" };
    const int uw[] = { 80, 70, 50 };
    AddColumns(m_hUsers, ut, uw, 3);

    const wchar_t* mt[] = { L"아이디", L"이름", L"등급", L"상태" };
    const int mw[] = { 70, 55, 45, 50 };
    AddColumns(m_hMembers, mt, mw, 4);

    const wchar_t* fields[] = { L"전체", L"아이디", L"이름", L"전화" };
    for (auto f : fields) SendDlgItemMessage(m_hDlg, IDC_CB_FIELD, CB_ADDSTRING, 0, (LPARAM)f);
    SendDlgItemMessage(m_hDlg, IDC_CB_FIELD, CB_SETCURSEL, 0, 0);

    const wchar_t* grades[] = { L"일반", L"VIP", L"관리자" };
    for (auto g : grades) SendDlgItemMessage(m_hDlg, IDC_CB_GRADE, CB_ADDSTRING, 0, (LPARAM)g);
    SendDlgItemMessage(m_hDlg, IDC_CB_GRADE, CB_SETCURSEL, 0, 0);

    for (int i = 0; i < ROOM_COUNT; i++)
        SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_ADDSTRING, 0, (LPARAM)ROOM_NAMES[i]);
    SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_SETCURSEL, 0, 0);

    Limit(IDC_ED_INPUT, 300);
    Limit(IDC_ED_KEYWORD, 20);
    SendMessage(m_hView, EM_LIMITTEXT, MAX_VIEW_TEXT + 20000, 0);
    SendDlgItemMessage(m_hDlg, IDC_ED_INPUT, EM_SETCUEBANNER, TRUE, (LPARAM)L"메시지를 입력하세요 (Enter 전송)");

    // 관리자 전용 컨트롤
    bool admin = g_app.me.grade == GRADE_ADMIN;
    int adminIds[] = { IDC_CB_GRADE, IDC_BTN_GRADE, IDC_BTN_BAN, IDC_BTN_KICK };
    for (int id : adminIds) ShowWindow(GetDlgItem(m_hDlg, id), admin ? SW_SHOW : SW_HIDE);

    UpdateMe();
    SetTimer(m_hDlg, IDT_PING_UI, 1000, NULL);
    AddChat(L"▷ 로그인 성공! 채팅방을 선택하고 [입장]을 누르세요.");

    // 로비 자동 입장 + 회원 목록 조회
    m_lastRoom = 0;
    EnterRoom();
    Search();
    SetFocus(GetDlgItem(m_hDlg, IDC_ED_INPUT));
}

void CMainDlg::UpdateMe()
{
    SetText(IDC_ST_ME, FormatW(L"%s(%s)  [%s]", g_app.me.name.c_str(), g_app.me.id.c_str(), GradeName(g_app.me.grade)));
    SetWindowTextW(m_hDlg, FormatW(L"채팅방 - %s  (%s:%d)", g_app.me.id.c_str(), g_app.ip.c_str(), g_app.port).c_str());
}

//---------------------------------------------------------------------
// 명령 처리
//---------------------------------------------------------------------
void CMainDlg::OnCommand(int id, int code)
{
    switch (id)
    {
    case IDC_BTN_ENTER:       EnterRoom(); break;
    case IDC_BTN_ROOMREFRESH: { CPacket pk(PacketType::C_ROOM_LIST); g_net.Send(pk); break; }
    case IDC_BTN_SEND:        SendChat(); break;
    case IDC_BTN_SEARCH:      Search(); break;
    case IDC_BTN_DETAIL:
    {
        std::wstring sel = SelectedMember();
        if (sel.empty()) Info(L"회원 목록에서 회원을 선택하세요.");
        else ShowDetail(sel);
        break;
    }
    case IDC_BTN_STATS:       { CPacket pk(PacketType::C_STATS); g_net.Send(pk); break; }
    case IDC_BTN_MYINFO:      ShowDetail(g_app.me.id); break;
    case IDC_BTN_PASSWORD:
    {
        CPasswordDlg dlg(CPasswordDlg::CHANGE);
        m_sub = &dlg;
        dlg.DoModal(m_hDlg);
        m_sub = nullptr;
        break;
    }
    case IDC_BTN_LOGOUT:
        if (MessageBoxW(m_hDlg, L"로그아웃 하시겠습니까?", L"로그아웃", MB_YESNO | MB_ICONQUESTION) == IDYES)
            Logout(false);
        break;
    case IDC_BTN_GRADE: AdminGrade(); break;
    case IDC_BTN_BAN:   AdminBan();   break;
    case IDC_BTN_KICK:  AdminKick();  break;
    case IDOK:
    {
        HWND focus = GetFocus();
        if (focus == GetDlgItem(m_hDlg, IDC_ED_INPUT)) SendChat();
        else if (focus == GetDlgItem(m_hDlg, IDC_ED_KEYWORD)) Search();
        break;
    }
    case IDCANCEL: Logout(true); break;
    }
}

void CMainDlg::OnNotify(NMHDR* nm)
{
    if (nm->code != NM_DBLCLK) return;

    if (nm->idFrom == IDC_LV_USERS)
    {
        // 접속자 더블클릭 -> 귓속말 명령어 자동 입력
        int idx = ListView_GetNextItem(m_hUsers, -1, LVNI_SELECTED);
        if (idx < 0) return;
        wchar_t id[32] = L"";
        ListView_GetItemText(m_hUsers, idx, 0, id, 32);
        if (g_app.me.id == id) return;
        std::wstring text = L"/w " + std::wstring(id) + L" ";
        SetText(IDC_ED_INPUT, text);
        HWND h = GetDlgItem(m_hDlg, IDC_ED_INPUT);
        SetFocus(h);
        SendMessage(h, EM_SETSEL, text.size(), text.size());
    }
    else if (nm->idFrom == IDC_LV_MEMBERS)
    {
        std::wstring sel = SelectedMember();
        if (!sel.empty()) ShowDetail(sel);
    }
}

void CMainDlg::OnTimer(UINT_PTR id)
{
    if (id == IDT_PING_UI)
    {
        int ping = g_net.PingMs();
        std::wstring text = !g_net.IsConnected() ? L"○ 연결 끊김" :
                            ping < 0 ? L"● 핑 : 측정 중" : FormatW(L"● 핑 : %d ms", ping);
        SetText(IDC_ST_PING, text);
    }
    else if (id == IDT_RECONNECT)
    {
        KillTimer(m_hDlg, IDT_RECONNECT);
        m_retry++;
        AddChat(FormatW(L"⟳ 재접속 시도 중... (%d/%d)", m_retry, MAX_RETRY));
        if (!g_net.Connect(g_app.ip, g_app.port, 3000))
            OnConnected(false, g_net.LastError());
    }
}

//---------------------------------------------------------------------
// 채팅
//---------------------------------------------------------------------
void CMainDlg::AddChat(const std::wstring& line)
{
    int len = GetWindowTextLengthW(m_hView);
    if (len > MAX_VIEW_TEXT)
    {
        SendMessage(m_hView, EM_SETSEL, 0, len / 3);
        SendMessage(m_hView, EM_REPLACESEL, FALSE, (LPARAM)L"");
        len = GetWindowTextLengthW(m_hView);
    }
    std::wstring text = line + L"\r\n";
    SendMessage(m_hView, EM_SETSEL, len, len);
    SendMessage(m_hView, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
    SendMessage(m_hView, EM_SCROLLCARET, 0, 0);
}

void CMainDlg::EnterRoom()
{
    int room = (int)SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_GETCURSEL, 0, 0);
    if (room < 0) return;
    if (room == m_room) { Info(L"이미 입장한 방입니다."); return; }

    CPacket pk(PacketType::C_ROOM_ENTER);
    pk << room;
    g_net.Send(pk);
}

void CMainDlg::SendChat()
{
    std::wstring text = GetText(IDC_ED_INPUT);
    if (text.empty()) return;

    if (text[0] == L'/')
    {
        if (RunCommand(text)) SetText(IDC_ED_INPUT, L"");
        return;
    }

    std::wstring err = Validator::Message(text);
    if (!err.empty()) { Warn(IDC_ED_INPUT, err); return; }
    if (m_room < 0) { Info(L"먼저 채팅방에 입장하세요."); return; }

    CPacket pk(PacketType::C_CHAT);
    pk << text;
    if (g_net.Send(pk))
        SetText(IDC_ED_INPUT, L"");
    else
        AddChat(L"⚠ 전송 실패 : " + g_net.LastError());
}

// 채팅 명령어 처리 : 처리했으면 true (입력창 비움)
bool CMainDlg::RunCommand(const std::wstring& text)
{
    if (text == L"/help" || text == L"/?")
    {
        AddChat(L"-------- 명령어 --------");
        AddChat(L"  /w 아이디 메시지 : 귓속말");
        AddChat(L"  /clear          : 대화창 지우기");
        AddChat(L"  /save           : 대화 내용 파일로 저장");
        AddChat(L"  /stats          : 서버 통계");
        AddChat(L"  /me             : 내 정보 보기");
        AddChat(L"--------");
        return true;
    }
    if (text == L"/clear") { SetWindowTextW(m_hView, L""); return true; }
    if (text == L"/stats") { CPacket pk(PacketType::C_STATS); g_net.Send(pk); return true; }
    if (text == L"/me")    { ShowDetail(g_app.me.id); return true; }
    if (text == L"/save")
    {
        wchar_t file[MAX_PATH] = L"chat_log.txt";
        OPENFILENAMEW ofn = { sizeof(ofn) };
        ofn.hwndOwner = m_hDlg;
        ofn.lpstrFilter = L"텍스트 파일 (*.txt)\0*.txt\0";
        ofn.lpstrFile = file;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = L"txt";
        ofn.Flags = OFN_OVERWRITEPROMPT;
        if (!GetSaveFileNameW(&ofn)) return true;

        int len = GetWindowTextLengthW(m_hView);
        std::wstring buf(len + 1, 0);
        GetWindowTextW(m_hView, &buf[0], len + 1);
        buf.resize(len);

        int n = WideCharToMultiByte(CP_UTF8, 0, buf.c_str(), len, NULL, 0, NULL, NULL);
        std::string utf8(n, 0);
        WideCharToMultiByte(CP_UTF8, 0, buf.c_str(), len, &utf8[0], n, NULL, NULL);

        HANDLE h = CreateFileW(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) { Warn(0, L"파일을 저장할 수 없습니다."); return true; }
        DWORD w;
        WriteFile(h, "\xEF\xBB\xBF", 3, &w, NULL);
        WriteFile(h, utf8.data(), (DWORD)utf8.size(), &w, NULL);
        CloseHandle(h);
        AddChat(std::wstring(L"▷ 대화 내용을 저장했습니다 : ") + file);
        return true;
    }
    if (text.compare(0, 3, L"/w ") == 0)
    {
        // "/w 아이디 메시지" 파싱
        std::wstring rest = Validator::Trim(text.substr(3));
        size_t sp = rest.find(L' ');
        if (sp == std::wstring::npos) { Warn(IDC_ED_INPUT, L"사용법 : /w 아이디 메시지"); return false; }
        std::wstring to = rest.substr(0, sp), msg = Validator::Trim(rest.substr(sp + 1));
        std::wstring err = Validator::Message(msg);
        if (!err.empty()) { Warn(IDC_ED_INPUT, err); return false; }

        CPacket pk(PacketType::C_WHISPER);
        pk << to << msg;
        g_net.Send(pk);
        return true;
    }
    Warn(IDC_ED_INPUT, L"알 수 없는 명령어입니다. /help 를 입력해 보세요.");
    return false;
}

//---------------------------------------------------------------------
// 회원 관리
//---------------------------------------------------------------------
std::wstring CMainDlg::SelectedMember(int col)
{
    int idx = ListView_GetNextItem(m_hMembers, -1, LVNI_SELECTED);
    if (idx < 0) return L"";
    wchar_t buf[64] = L"";
    ListView_GetItemText(m_hMembers, idx, col, buf, 64);
    return buf;
}

void CMainDlg::Search()
{
    CPacket pk(PacketType::C_MEMBER_LIST);
    pk << (int)SendDlgItemMessage(m_hDlg, IDC_CB_FIELD, CB_GETCURSEL, 0, 0) << GetText(IDC_ED_KEYWORD);
    g_net.Send(pk);
}

void CMainDlg::ShowDetail(const std::wstring& id)
{
    m_pendingDetail = id;
    CPacket pk(PacketType::C_MEMBER_INFO);
    pk << id;
    g_net.Send(pk);
}

void CMainDlg::AdminGrade()
{
    std::wstring id = SelectedMember();
    if (id.empty()) { Info(L"회원을 선택하세요."); return; }
    static const int grades[] = { GRADE_NORMAL, GRADE_VIP, GRADE_ADMIN };
    int sel = (int)SendDlgItemMessage(m_hDlg, IDC_CB_GRADE, CB_GETCURSEL, 0, 0);

    std::wstring q = id + L" 회원의 등급을 [" + GradeName(grades[sel]) + L"](으)로 변경하시겠습니까?";
    if (MessageBoxW(m_hDlg, q.c_str(), L"등급 변경", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    CPacket pk(PacketType::C_ADMIN_GRADE);
    pk << id << grades[sel];
    g_net.Send(pk);
}

void CMainDlg::AdminBan()
{
    std::wstring id = SelectedMember();
    if (id.empty()) { Info(L"회원을 선택하세요."); return; }
    bool ban = SelectedMember(3) != L"정지";
    std::wstring q = id + (ban ? L" 회원을 이용 정지하시겠습니까?" : L" 회원의 정지를 해제하시겠습니까?");
    if (MessageBoxW(m_hDlg, q.c_str(), L"확인", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    CPacket pk(PacketType::C_ADMIN_BAN);
    pk << id << ban;
    g_net.Send(pk);
}

void CMainDlg::AdminKick()
{
    std::wstring id = SelectedMember();
    if (id.empty()) { Info(L"회원을 선택하세요."); return; }
    if (MessageBoxW(m_hDlg, (id + L" 님을 강제 퇴장시키겠습니까?").c_str(), L"강퇴", MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    CPacket pk(PacketType::C_ADMIN_KICK);
    pk << id;
    g_net.Send(pk);
}

//---------------------------------------------------------------------
// 패킷 수신
//---------------------------------------------------------------------
void CMainDlg::OnPacket(CPacket& pk)
{
    if (m_sub && m_sub->HandlePacket(pk))
        return;

    switch (pk.Type())
    {
    case PacketType::S_LOGIN:       OnLoginResult(pk); break;
    case PacketType::S_ROOM_LIST:   OnRoomList(pk);    break;
    case PacketType::S_ROOM_USERS:  OnRoomUsers(pk);   break;
    case PacketType::S_MEMBER_LIST: OnMemberList(pk);  break;
    case PacketType::S_MEMBER_INFO: OnMemberInfo(pk);  break;
    case PacketType::S_RESULT:      OnResult(pk);      break;
    case PacketType::S_ROOM_ENTER:
    {
        bool ok = false; int room = -1; std::wstring name;
        pk >> ok >> room >> name;
        if (!ok) { AddChat(L"⚠ " + name); break; }
        m_room = m_lastRoom = room;
        SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_SETCURSEL, room, 0);
        SetText(IDC_ST_ROOM, L"▶ " + name);
        AddChat(L"======== [" + name + L"] 입장 ========");
        break;
    }
    case PacketType::S_CHAT:
    {
        int room = 0, grade = 0; std::wstring id, name, msg, time;
        pk >> room >> id >> name >> grade >> msg >> time;
        if (pk.IsError() || room != m_room) break;
        std::wstring badge = grade == GRADE_ADMIN ? L"★" : grade == GRADE_VIP ? L"◆" : L"";
        std::wstring me = (id == g_app.me.id) ? L" (나)" : L"";
        AddChat(L"[" + time + L"] " + badge + name + L"(" + id + L")" + me + L" : " + msg);
        break;
    }
    case PacketType::S_WHISPER:
    {
        std::wstring from, to, msg, time;
        pk >> from >> to >> msg >> time;
        if (from == g_app.me.id)
            AddChat(L"[" + time + L"] ✉ " + to + L" 에게 : " + msg);
        else
        {
            AddChat(L"[" + time + L"] ✉ " + from + L" 님의 귓속말 : " + msg);
            FLASHWINFO fi = { sizeof(fi), m_hDlg, FLASHW_TRAY | FLASHW_TIMERNOFG, 3, 0 };
            FlashWindowEx(&fi);
        }
        break;
    }
    case PacketType::S_NOTICE:
    {
        int kind = 0; std::wstring msg;
        pk >> kind >> msg;
        const wchar_t* prefix = kind == NOTICE_ADMIN ? L"📢 [공지] " : kind == NOTICE_WARN ? L"⚠ " : L"▷ ";
        AddChat(prefix + msg);
        if (kind == NOTICE_ADMIN)
            MessageBoxW(m_hDlg, msg.c_str(), L"서버 공지", MB_ICONINFORMATION);
        break;
    }
    case PacketType::S_STATS:
    {
        int members = 0, online = 0, chats = 0, up = 0;
        pk >> members >> online >> chats >> up;
        AddChat(FormatW(L"📊 서버 통계 - 회원 %d명 / 접속 %d명 / 채팅 %d건 / 가동 %02d:%02d:%02d",
            members, online, chats, up / 3600, up / 60 % 60, up % 60));
        break;
    }
    default: break;
    }
}

void CMainDlg::OnRoomList(CPacket& pk)
{
    int count = 0;
    pk >> count;
    int sel = (int)SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_GETCURSEL, 0, 0);
    SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < count && i < 20; i++)
    {
        int id = 0, users = 0; std::wstring name;
        pk >> id >> name >> users;
        if (pk.IsError()) break;
        std::wstring text = name + FormatW(L" (%d명)", users);
        SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_ADDSTRING, 0, (LPARAM)text.c_str());
    }
    SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_SETCURSEL, sel < 0 ? 0 : sel, 0);
}

void CMainDlg::OnRoomUsers(CPacket& pk)
{
    int count = 0;
    pk >> count;
    SendMessage(m_hUsers, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(m_hUsers);
    int i = 0;
    for (; i < count && i < 200; i++)
    {
        std::wstring id, name; int grade = 0;
        pk >> id >> name >> grade;
        if (pk.IsError()) break;
        AddRow(m_hUsers, i, { id, name, GradeName(grade) });
    }
    SendMessage(m_hUsers, WM_SETREDRAW, TRUE, 0);
    SetText(IDC_GRP_USERS, FormatW(L"방 접속자 (%d명)", i));
}

void CMainDlg::OnMemberList(CPacket& pk)
{
    int total = 0, count = 0;
    pk >> total >> count;
    SendMessage(m_hMembers, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(m_hMembers);
    int i = 0;
    for (; i < count; i++)
    {
        MemberData m;
        pk >> m;
        if (pk.IsError()) break;
        std::wstring state = m.banned ? L"정지" : (m.online ? L"● 접속" : L"-");
        AddRow(m_hMembers, i, { m.id, m.name, GradeName(m.grade), state });
    }
    SendMessage(m_hMembers, WM_SETREDRAW, TRUE, 0);
    SetText(IDC_ST_MCOUNT, total > i ? FormatW(L"검색 결과 %d명 (상위 %d명 표시)", total, i) : FormatW(L"검색 결과 %d명", total));
}

void CMainDlg::OnMemberInfo(CPacket& pk)
{
    bool ok = false; std::wstring msg; MemberData m;
    pk >> ok >> msg;
    if (!ok) { Warn(0, msg); return; }
    pk >> m;
    if (pk.IsError()) return;

    CMemberDlg dlg(m);
    m_sub = &dlg;
    dlg.DoModal(m_hDlg);
    m_sub = nullptr;

    if (dlg.Withdrawn())
    {
        g_net.Close();
        EndDialog(m_hDlg, IDRETRY);   // 탈퇴 -> 로그인 화면으로
        return;
    }
    UpdateMe();
}

void CMainDlg::OnResult(CPacket& pk)
{
    int req = 0; bool ok = false; std::wstring msg;
    pk >> req >> ok >> msg;
    AddChat((ok ? L"▷ " : L"⚠ ") + msg);

    // 관리자 작업이 성공하면 회원 목록 새로고침
    if (ok && (req == (int)PacketType::C_ADMIN_GRADE || req == (int)PacketType::C_ADMIN_BAN || req == (int)PacketType::C_ADMIN_KICK))
        Search();
}

//---------------------------------------------------------------------
// 연결 상태 / 자동 재접속
//---------------------------------------------------------------------
void CMainDlg::SetOnline(bool online)
{
    int ids[] = { IDC_ED_INPUT, IDC_BTN_SEND, IDC_BTN_ENTER, IDC_BTN_ROOMREFRESH, IDC_BTN_SEARCH,
                  IDC_BTN_DETAIL, IDC_BTN_STATS, IDC_BTN_MYINFO, IDC_BTN_PASSWORD, IDC_BTN_GRADE, IDC_BTN_BAN, IDC_BTN_KICK };
    for (int id : ids) Enable(id, online);
}

void CMainDlg::OnDisconnected(const std::wstring& reason)
{
    m_room = -1;
    ListView_DeleteAllItems(m_hUsers);
    SetText(IDC_ST_ROOM, L"연결 끊김");
    AddChat(L"⚠ 서버와의 연결이 끊어졌습니다 : " + reason);
    if (m_sub) EndDialog(m_sub->Handle(), IDCANCEL);

    SetOnline(false);
    m_retry = 0;
    StartReconnect();
}

void CMainDlg::StartReconnect()
{
    if (m_retry >= MAX_RETRY)
    {
        m_reconnecting = false;
        MessageBoxW(m_hDlg, L"서버에 다시 연결하지 못했습니다.\n로그인 화면으로 돌아갑니다.", L"재접속 실패", MB_ICONERROR);
        EndDialog(m_hDlg, IDRETRY);
        return;
    }
    m_reconnecting = true;
    AddChat(FormatW(L"⟳ %d초 후 자동으로 재접속합니다...", RECONNECT_MS / 1000));
    SetTimer(m_hDlg, IDT_RECONNECT, RECONNECT_MS, NULL);
}

void CMainDlg::OnConnected(bool ok, const std::wstring& error)
{
    if (!m_reconnecting) return;
    if (!ok)
    {
        AddChat(L"⚠ 재접속 실패 : " + Validator::Trim(error));
        StartReconnect();
        return;
    }
    // 연결 성공 -> 저장해 둔 계정으로 자동 로그인
    AddChat(L"▷ 서버에 다시 연결되었습니다. 자동 로그인 중...");
    CPacket pk(PacketType::C_LOGIN);
    pk << g_app.me.id << g_app.password;
    g_net.Send(pk);
}

void CMainDlg::OnLoginResult(CPacket& pk)
{
    bool ok = false; std::wstring msg;
    pk >> ok >> msg;
    if (!ok)
    {
        m_reconnecting = false;
        g_net.Close();
        MessageBoxW(m_hDlg, (L"자동 로그인에 실패했습니다.\n" + msg).c_str(), L"재접속", MB_ICONWARNING);
        EndDialog(m_hDlg, IDRETRY);
        return;
    }
    pk >> g_app.me;
    m_reconnecting = false;
    m_retry = 0;
    SetOnline(true);
    UpdateMe();
    AddChat(L"▷ 재접속 완료!");

    // 이전에 있던 방으로 다시 입장
    SendDlgItemMessage(m_hDlg, IDC_CB_ROOM, CB_SETCURSEL, m_lastRoom, 0);
    EnterRoom();
    Search();
}

void CMainDlg::Logout(bool exitProgram)
{
    if (exitProgram && MessageBoxW(m_hDlg, L"프로그램을 종료하시겠습니까?", L"종료", MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    KillTimer(m_hDlg, IDT_RECONNECT);
    KillTimer(m_hDlg, IDT_PING_UI);
    if (g_net.IsConnected())
    {
        CPacket pk(PacketType::C_LOGOUT);
        g_net.Send(pk);
    }
    g_net.Close();
    g_app.password.clear();
    EndDialog(m_hDlg, exitProgram ? IDCANCEL : IDRETRY);
}
