// manager.cpp - 클라이언트 기능 처리
#include "std.h"

static HWND g_hDlg;
static HWND g_hSubDlg = NULL;       // 응답을 기다리는 하위 대화상자 (회원가입/회원정보)
static bool g_login = false;
static MemberInfo g_myInfo;
static WCHAR g_deleteId[MAX_ID] = L"";  // 삭제 요청한 아이디 (응답 처리용)

void manager_Init(HWND hDlg)
{
    g_hDlg = hDlg;
    ui_Init(hDlg);
}

void manager_Exit()
{
    if (myclient_IsConnected())
    {
        if (g_login)
        {
            PACK_LOGOUT pack = pack_Make<PACK_LOGOUT>(PACK_LOGOUT_REQ);
            myclient_Send(&pack, sizeof(pack));
        }
        myclient_Close();
    }
}

bool ma_IsLogin()                    { return g_login; }
const MemberInfo* ma_GetMyInfo()     { return &g_myInfo; }
void ma_SetSubDialog(HWND hSub)      { g_hSubDlg = hSub; }

// 전송 실패 시 사용자에게 알린다.
bool ma_SendPacket(const void* pack, int size)
{
    if (!myclient_IsConnected())
    {
        MessageBox(g_hSubDlg ? g_hSubDlg : g_hDlg, TEXT("서버에 먼저 연결하세요."), TEXT("알림"), MB_ICONINFORMATION);
        return false;
    }
    if (!myclient_Send(pack, size))
    {
        MessageBox(g_hDlg, myclient_GetError(), TEXT("전송 오류"), MB_ICONERROR);
        return false;
    }
    return true;
}

static bool CheckLogin()
{
    if (g_login) return true;
    MessageBox(g_hDlg, TEXT("로그인 후 이용할 수 있습니다."), TEXT("알림"), MB_ICONINFORMATION);
    return false;
}

//---------------------------------------------------------------------
// 1. 연결
//---------------------------------------------------------------------
void ma_Connect()
{
    WCHAR ip[32];
    int port;
    if (!ui_GetServerInfo(ip, _countof(ip), &port))
        return;

    ui_SetStatus(TEXT("서버에 연결 중..."));
    HCURSOR old = SetCursor(LoadCursor(NULL, IDC_WAIT));
    bool ok = myclient_Connect(ip, port, g_hDlg, 3);
    SetCursor(old);

    if (ok)
    {
        ui_SetConnectState(true, ip, port);
        ui_AddChat(TEXT("*** 서버(%s:%d)에 연결되었습니다. 로그인 해주세요. ***"), ip, port);
    }
    else
    {
        ui_SetConnectState(false, NULL, 0);
        MessageBox(g_hDlg, myclient_GetError(), TEXT("연결 실패"), MB_ICONERROR);
    }
}

void ma_Disconnect()
{
    if (!myclient_IsConnected())
        return;
    if (g_login)
    {
        PACK_LOGOUT pack = pack_Make<PACK_LOGOUT>(PACK_LOGOUT_REQ);
        myclient_Send(&pack, sizeof(pack));
    }
    myclient_Close();
    g_login = false;
    ui_SetLoginState(false, NULL);
    ui_SetConnectState(false, NULL, 0);
    ui_AddChat(TEXT("*** 서버와의 연결을 해제했습니다. ***"));
}

// 수신 스레드가 연결 끊김을 알려옴
void ma_OnDisconnect(bool error)
{
    WCHAR msg[300];
    wcscpy_s(msg, myclient_GetError());
    myclient_Close();       // 소켓/스레드 정리

    g_login = false;
    ui_SetLoginState(false, NULL);
    ui_SetConnectState(false, NULL, 0);
    ui_AddChat(TEXT("*** 연결 끊김 : %s ***"), msg);

    if (g_hSubDlg)
        EndDialog(g_hSubDlg, IDCANCEL);

    TCHAR text[400];
    _stprintf_s(text, TEXT("서버와의 연결이 끊어졌습니다.\n%s\n\n다시 연결하시겠습니까?"), msg);
    if (MessageBox(g_hDlg, text, error ? TEXT("통신 오류") : TEXT("연결 종료"), MB_YESNO | MB_ICONWARNING) == IDYES)
        ma_Connect();
}

//---------------------------------------------------------------------
// 2. 로그인 / 회원가입
//---------------------------------------------------------------------
void ma_Login()
{
    if (g_login)
    {
        MessageBox(g_hDlg, TEXT("이미 로그인 되어 있습니다."), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }
    PACK_LOGIN pack = pack_Make<PACK_LOGIN>(PACK_LOGIN_REQ);
    if (!ui_GetLogin(pack.id, pack.pw))
        return;
    ma_SendPacket(&pack, sizeof(pack));
}

void ma_Logout()
{
    if (!CheckLogin()) return;
    PACK_LOGOUT pack = pack_Make<PACK_LOGOUT>(PACK_LOGOUT_REQ);
    if (ma_SendPacket(&pack, sizeof(pack)))
    {
        g_login = false;
        ui_SetLoginState(false, NULL);
        ui_AddChat(TEXT("*** 로그아웃 했습니다. ***"));
    }
}

void ma_Signup()
{
    if (!myclient_IsConnected())
    {
        MessageBox(g_hDlg, TEXT("회원가입은 서버 연결 후 가능합니다."), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }
    ui_signup_Show(g_hDlg);
}

//---------------------------------------------------------------------
// 3. 채팅
//---------------------------------------------------------------------
void ma_SendChat()
{
    if (!CheckLogin()) return;

    WCHAR msg[MAX_MSG], to[MAX_ID];
    bool whisper = false;
    if (!ui_GetChat(msg, _countof(msg), to, _countof(to), &whisper))
        return;

    if (whisper)
    {
        PACK_WHISPER pack = pack_Make<PACK_WHISPER>(PACK_WHISPER_REQ);
        wcscpy_s(pack.to, to);
        wcscpy_s(pack.msg, msg);
        ma_SendPacket(&pack, sizeof(pack));
    }
    else
    {
        PACK_CHAT pack = pack_Make<PACK_CHAT>(PACK_CHAT_REQ);
        wcscpy_s(pack.msg, msg);
        ma_SendPacket(&pack, sizeof(pack));
    }
}

//---------------------------------------------------------------------
// 4. 회원 관리
//---------------------------------------------------------------------
void ma_Search()
{
    if (!CheckLogin()) return;
    PACK_MEMBER_SELECTALL pack = pack_Make<PACK_MEMBER_SELECTALL>(PACK_MEMBER_SELECTALL_REQ);
    ui_GetSearchKeyword(pack.keyword, _countof(pack.keyword));
    ma_SendPacket(&pack, sizeof(pack));
}

void ma_Detail()
{
    if (!CheckLogin()) return;
    PACK_MEMBER_SELECT pack = pack_Make<PACK_MEMBER_SELECT>(PACK_MEMBER_SELECT_REQ);
    if (!ui_GetSelectedMember(pack.id, _countof(pack.id)))
    {
        MessageBox(g_hDlg, TEXT("목록에서 회원을 선택하세요.\n(먼저 [검색]으로 목록을 불러오세요)"), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }
    ma_SendPacket(&pack, sizeof(pack));
}

void ma_MyInfo()
{
    if (!CheckLogin()) return;
    PACK_MEMBER_SELECT pack = pack_Make<PACK_MEMBER_SELECT>(PACK_MEMBER_SELECT_REQ);
    wcscpy_s(pack.id, g_myInfo.id);
    ma_SendPacket(&pack, sizeof(pack));
}

void ma_Delete()
{
    if (!CheckLogin()) return;

    PACK_MEMBER_DELETE pack = pack_Make<PACK_MEMBER_DELETE>(PACK_MEMBER_DELETE_REQ);
    TCHAR msg[200];

    // 관리자는 목록에서 선택한 회원을 삭제할 수 있다.
    WCHAR selected[MAX_ID] = L"";
    if (g_myInfo.grade == GRADE_ADMIN && ui_GetSelectedMember(selected, MAX_ID) && wcscmp(selected, g_myInfo.id) != 0)
    {
        wcscpy_s(pack.id, selected);
        _stprintf_s(msg, TEXT("[관리자] '%s' 회원을 삭제하시겠습니까?"), selected);
    }
    else
    {
        wcscpy_s(pack.id, g_myInfo.id);
        _stprintf_s(msg, TEXT("정말 회원 탈퇴하시겠습니까?\n모든 회원 정보가 삭제되며 복구할 수 없습니다."));
    }

    if (MessageBox(g_hDlg, msg, TEXT("확인"), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES)
    {
        wcscpy_s(g_deleteId, pack.id);
        ma_SendPacket(&pack, sizeof(pack));
    }
}

//---------------------------------------------------------------------
// 5. 수신 패킷 처리 (UI 스레드에서 실행)
//---------------------------------------------------------------------
static void OnLoginAck(PACK_LOGIN_ACK* p)
{
    if (p->result == RESULT_SUCCESS)
    {
        g_login = true;
        g_myInfo = p->info;
        ui_SetLoginState(true, &g_myInfo);
        ui_AddChat(TEXT("*** %s ***"), p->message);
        ma_Search();        // 로그인하면 회원 목록 자동 조회
    }
    else
    {
        MessageBox(g_hDlg, p->message, TEXT("로그인 실패"), MB_ICONWARNING);
        ui_FocusPassword();
    }
}

static void OnChatNotify(PACK_CHAT* p)
{
    SAFE_TERM(p->id); SAFE_TERM(p->msg);
    bool mine = wcscmp(p->id, g_myInfo.id) == 0;
    ui_AddChat(TEXT("[%02d:%02d] %s%s : %s"), p->time.wHour, p->time.wMinute, p->id, mine ? TEXT("(나)") : TEXT(""), p->msg);
}

static void OnWhisperNotify(PACK_WHISPER* p)
{
    SAFE_TERM(p->from); SAFE_TERM(p->to); SAFE_TERM(p->msg);
    if (wcscmp(p->from, g_myInfo.id) == 0)
        ui_AddChat(TEXT("[%02d:%02d] (귓속말 보냄: %s) %s"), p->time.wHour, p->time.wMinute, p->to, p->msg);
    else
    {
        ui_AddChat(TEXT("[%02d:%02d] (귓속말 받음: %s) %s"), p->time.wHour, p->time.wMinute, p->from, p->msg);
        FLASHWINFO fi = { sizeof(fi), g_hDlg, FLASHW_TRAY | FLASHW_TIMERNOFG, 3, 0 };
        FlashWindowEx(&fi);     // 창이 비활성 상태면 작업표시줄 깜빡임
    }
}

static void OnMemberSelectAck(PACK_MEMBER_SELECT_ACK* p)
{
    if (p->result != RESULT_SUCCESS)
    {
        MessageBox(g_hDlg, p->message, TEXT("조회 실패"), MB_ICONINFORMATION);
        return;
    }
    // 본인 또는 관리자만 수정 가능
    bool editable = (wcscmp(p->info.id, g_myInfo.id) == 0) || g_myInfo.grade == GRADE_ADMIN;
    MemberInfo info = p->info;
    ui_member_Show(g_hDlg, &info, editable);
}

// 하위 대화상자가 처리하는 응답이면 넘겨준다.
static bool ForwardToSub(int type, void* p)
{
    if (g_hSubDlg == NULL)
        return false;
    SendMessage(g_hSubDlg, WM_APP_RESULT, type, (LPARAM)p);
    return true;
}

static void OnUpdateAck(PACK_RESULT* p)
{
    if (!ForwardToSub(PACK_MEMBER_UPDATE_RES, p))
        MessageBox(g_hDlg, p->message, TEXT("회원 정보 수정"), MB_ICONINFORMATION);
    if (p->result == RESULT_SUCCESS)
        ma_Search();
}

static void OnDeleteAck(PACK_RESULT* p)
{
    MessageBox(g_hDlg, p->message, TEXT("회원 삭제"), p->result ? MB_ICONINFORMATION : MB_ICONWARNING);
    if (p->result != RESULT_SUCCESS)
        return;

    // 내가 탈퇴한 경우 : 서버가 로그아웃 처리를 했으므로 화면도 초기화
    if (wcscmp(g_deleteId, g_myInfo.id) == 0)
    {
        g_login = false;
        ui_SetLoginState(false, NULL);
        ui_AddChat(TEXT("*** 회원 탈퇴 처리되었습니다. ***"));
    }
    else
        ma_Search();
}

void ma_OnRecv(char* packet)
{
    PACKET_HEADER* h = (PACKET_HEADER*)packet;
    switch (h->type)
    {
    case PACK_SIGNUP_RES:
    case PACK_IDCHECK_RES:
        if (!ForwardToSub(h->type, packet))
            MessageBox(g_hDlg, ((PACK_RESULT*)packet)->message, TEXT("알림"), MB_ICONINFORMATION);
        break;
    case PACK_LOGIN_RES:            OnLoginAck((PACK_LOGIN_ACK*)packet);                     break;
    case PACK_CHAT_NOTIFY:          OnChatNotify((PACK_CHAT*)packet);                        break;
    case PACK_WHISPER_NOTIFY:       OnWhisperNotify((PACK_WHISPER*)packet);                  break;
    case PACK_USERLIST_NOTIFY:      ui_SetUserList((PACK_USERLIST*)packet);                  break;
    case PACK_SYSTEM_NOTIFY:
        SAFE_TERM(((PACK_SYSTEM*)packet)->msg);
        ui_AddChat(TEXT("*** %s ***"), ((PACK_SYSTEM*)packet)->msg);
        break;
    case PACK_MEMBER_SELECT_RES:    OnMemberSelectAck((PACK_MEMBER_SELECT_ACK*)packet);      break;
    case PACK_MEMBER_SELECTALL_RES: ui_SetMemberList((PACK_MEMBER_SELECTALL_ACK*)packet);    break;
    case PACK_MEMBER_UPDATE_RES:    OnUpdateAck((PACK_RESULT*)packet);                       break;
    case PACK_MEMBER_DELETE_RES:    OnDeleteAck((PACK_RESULT*)packet);                       break;
    default:
        ui_AddChat(TEXT("*** 알 수 없는 패킷 수신 (type=%d) ***"), h->type);
        break;
    }
}
