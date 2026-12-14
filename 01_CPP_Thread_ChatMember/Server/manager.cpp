// manager.cpp - 수신 패킷을 종류별로 처리한다.
// 주의 : 이 파일의 RecvCallBackFun 은 각 클라이언트의 WorkThread 에서 호출된다.
//        UI 갱신은 반드시 PostMessage(ui_Log, ui_RequestRefresh) 로만 한다.
#include "std.h"

//---------------------------------------------------------------------
// 응답 도우미
//---------------------------------------------------------------------
static void SendResult(ClientInfo* client, int type, int result, const WCHAR* msg)
{
    PACK_RESULT pack = pack_Make<PACK_RESULT>(type);
    pack.result = result;
    wcscpy_s(pack.message, msg);
    myserver_Send(client, &pack, sizeof(pack));
}

static void SendSystem(ClientInfo* client, const WCHAR* msg)
{
    PACK_SYSTEM pack = pack_Make<PACK_SYSTEM>(PACK_SYSTEM_NOTIFY);
    wcscpy_s(pack.msg, msg);
    if (client)
        myserver_Send(client, &pack, sizeof(pack));
    else
        myserver_SendAll(&pack, sizeof(pack));
}

static void BroadcastUserList()
{
    PACK_USERLIST pack = pack_Make<PACK_USERLIST>(PACK_USERLIST_NOTIFY);
    pack.count = myserver_GetUserList(pack.ids, MAX_USER);
    myserver_SendAll(&pack, sizeof(pack));
    ui_RequestRefresh(true, false);
}

// 수신 크기가 기대 크기와 다른 패킷은 처리하지 않는다. (변조/버전 불일치 방어)
static bool CheckSize(ClientInfo* client, int size, int expect)
{
    if (size == expect)
        return true;
    ui_Log(TEXT("[경고] %s:%d 패킷 크기 불일치 (%d != %d)"), client->ip, client->port, size, expect);
    SendSystem(client, L"요청 형식이 올바르지 않습니다. (패킷 크기 불일치)");
    return false;
}

// 로그인이 필요한 요청인지 확인
static bool CheckLogin(ClientInfo* client, int resType)
{
    if (client->login)
        return true;
    if (resType != 0)
        SendResult(client, resType, RESULT_FAIL, L"로그인 후 이용할 수 있습니다.");
    return false;
}

// 문자열 필드가 NULL 로 끝나는지 보장 (악의적인 패킷 대비)
#define SAFE_STR(s)  (s)[_countof(s) - 1] = 0

//---------------------------------------------------------------------
// 1. 회원가입 / 아이디 중복 확인
//---------------------------------------------------------------------
static void OnSignup(ClientInfo* client, PACK_SIGNUP* p)
{
    SAFE_STR(p->id); SAFE_STR(p->pw); SAFE_STR(p->name); SAFE_STR(p->phone);
    str_Trim(p->name);

    // 서버측 2차 검증 : 클라이언트 검증을 우회한 요청도 막는다.
    const WCHAR* err = NULL;
    if (!valid_Id(p->id, &err) || !valid_Pw(p->pw, &err) || !valid_Name(p->name, &err)
        || !valid_Phone(p->phone, &err) || !valid_Age(p->age, &err))
    {
        SendResult(client, PACK_SIGNUP_RES, RESULT_FAIL, err);
        return;
    }

    int ret = member_Insert(p->id, p->pw, p->name, p->phone, p->age, GRADE_NORMAL);
    if (ret == MEMBER_OK)
    {
        SendResult(client, PACK_SIGNUP_RES, RESULT_SUCCESS, L"회원가입이 완료되었습니다. 로그인 해주세요.");
        ui_Log(TEXT("[가입] %s (%s)"), p->id, p->name);
        ui_RequestRefresh(false, true);
    }
    else if (ret == MEMBER_DUPLICATE)
        SendResult(client, PACK_SIGNUP_RES, RESULT_FAIL, L"이미 사용 중인 아이디입니다.");
    else
        SendResult(client, PACK_SIGNUP_RES, RESULT_FAIL, L"회원 수가 가득 찼습니다.");
}

static void OnIdCheck(ClientInfo* client, PACK_IDCHECK* p)
{
    SAFE_STR(p->id);
    const WCHAR* err = NULL;
    if (!valid_Id(p->id, &err))
        SendResult(client, PACK_IDCHECK_RES, RESULT_FAIL, err);
    else if (member_Exists(p->id))
        SendResult(client, PACK_IDCHECK_RES, RESULT_FAIL, L"이미 사용 중인 아이디입니다.");
    else
        SendResult(client, PACK_IDCHECK_RES, RESULT_SUCCESS, L"사용 가능한 아이디입니다.");
}

//---------------------------------------------------------------------
// 2. 로그인 / 로그아웃
//---------------------------------------------------------------------
static void OnLogin(ClientInfo* client, PACK_LOGIN* p)
{
    SAFE_STR(p->id); SAFE_STR(p->pw);
    PACK_LOGIN_ACK ack = pack_Make<PACK_LOGIN_ACK>(PACK_LOGIN_RES);

    Member m;
    if (client->login)
    {
        wcscpy_s(ack.message, L"이미 로그인 상태입니다.");
    }
    else if (myserver_IsLogin(p->id))
    {
        wcscpy_s(ack.message, L"이미 다른 곳에서 접속 중인 아이디입니다.");
    }
    else if (!member_Login(p->id, p->pw, &m))
    {
        wcscpy_s(ack.message, L"아이디 또는 비밀번호가 일치하지 않습니다.");
        ui_Log(TEXT("[로그인 실패] %s:%d - %s"), client->ip, client->port, p->id);
    }
    else
    {
        member_Save();     // 마지막 로그인 시간 / 로그인 횟수 저장
        myserver_SetLogin(client, m.id, m.grade);
        ack.result = RESULT_SUCCESS;
        swprintf_s(ack.message, L"%s님 환영합니다! (로그인 %d회)", m.name, m.loginCount);
        member_ToInfo(&m, &ack.info);
    }
    myserver_Send(client, &ack, sizeof(ack));

    if (ack.result == RESULT_SUCCESS)
    {
        ui_Log(TEXT("[로그인] %s (%s:%d)"), m.id, client->ip, client->port);

        WCHAR msg[MAX_MSG];
        swprintf_s(msg, L"%s님이 입장하셨습니다.", m.id);
        SendSystem(NULL, msg);
        BroadcastUserList();
        ui_RequestRefresh(false, true);
    }
}

static void Logout(ClientInfo* client, const WCHAR* reason)
{
    if (!client->login)
        return;

    WCHAR id[MAX_ID];
    wcscpy_s(id, client->id);
    myserver_SetLogout(client);

    ui_Log(TEXT("[로그아웃] %s (%s)"), id, reason);

    WCHAR msg[MAX_MSG];
    swprintf_s(msg, L"%s님이 퇴장하셨습니다.", id);
    SendSystem(NULL, msg);
    BroadcastUserList();
    ui_RequestRefresh(false, true);
}

//---------------------------------------------------------------------
// 3. 채팅
//---------------------------------------------------------------------
static void OnChat(ClientInfo* client, PACK_CHAT* p)
{
    if (!CheckLogin(client, 0)) return;
    SAFE_STR(p->msg);

    const WCHAR* err = NULL;
    if (!valid_Message(p->msg, &err))
    {
        SendSystem(client, err);
        return;
    }

    // 보낸 사람은 클라이언트가 보낸 값이 아니라 서버의 세션 정보로 채운다. (사칭 방지)
    wcscpy_s(p->id, client->id);
    GetLocalTime(&p->time);
    p->header.type = PACK_CHAT_NOTIFY;
    myserver_SendAll(p, sizeof(PACK_CHAT));
}

static void OnWhisper(ClientInfo* client, PACK_WHISPER* p)
{
    if (!CheckLogin(client, 0)) return;
    SAFE_STR(p->to); SAFE_STR(p->msg);

    const WCHAR* err = NULL;
    if (!valid_Message(p->msg, &err))
    {
        SendSystem(client, err);
        return;
    }
    if (wcscmp(p->to, client->id) == 0)
    {
        SendSystem(client, L"자기 자신에게는 귓속말을 보낼 수 없습니다.");
        return;
    }

    wcscpy_s(p->from, client->id);
    GetLocalTime(&p->time);
    p->header.type = PACK_WHISPER_NOTIFY;

    if (myserver_SendTo(p->to, p, sizeof(PACK_WHISPER)))
        myserver_Send(client, p, sizeof(PACK_WHISPER));    // 보낸 사람에게도 표시
    else
    {
        WCHAR msg[MAX_MSG];
        swprintf_s(msg, L"'%s'님은 접속 중이 아닙니다.", p->to);
        SendSystem(client, msg);
    }
}

//---------------------------------------------------------------------
// 4. 회원 관리
//---------------------------------------------------------------------
static void OnMemberSelect(ClientInfo* client, PACK_MEMBER_SELECT* p)
{
    PACK_MEMBER_SELECT_ACK ack = pack_Make<PACK_MEMBER_SELECT_ACK>(PACK_MEMBER_SELECT_RES);
    if (!CheckLogin(client, 0))
    {
        wcscpy_s(ack.message, L"로그인 후 이용할 수 있습니다.");
        myserver_Send(client, &ack, sizeof(ack));
        return;
    }
    SAFE_STR(p->id);

    Member m;
    if (member_Find(p->id, &m))
    {
        ack.result = RESULT_SUCCESS;
        wcscpy_s(ack.message, L"조회 성공");
        member_ToInfo(&m, &ack.info);
    }
    else
        swprintf_s(ack.message, L"'%s' 회원이 존재하지 않습니다.", p->id);

    myserver_Send(client, &ack, sizeof(ack));
}

static void OnMemberSelectAll(ClientInfo* client, PACK_MEMBER_SELECTALL* p)
{
    if (!CheckLogin(client, 0)) return;
    SAFE_STR(p->keyword);
    str_Trim(p->keyword);

    // 결과가 커서 스택 대신 힙 사용
    PACK_MEMBER_SELECTALL_ACK* ack = new PACK_MEMBER_SELECTALL_ACK;
    *ack = pack_Make<PACK_MEMBER_SELECTALL_ACK>(PACK_MEMBER_SELECTALL_RES);
    ack->count = member_Search(p->keyword, ack->list, MAX_LIST, &ack->total);
    myserver_Send(client, ack, sizeof(PACK_MEMBER_SELECTALL_ACK));
    delete ack;
}

static void OnMemberUpdate(ClientInfo* client, PACK_MEMBER_UPDATE* p)
{
    if (!CheckLogin(client, PACK_MEMBER_UPDATE_RES)) return;
    SAFE_STR(p->id); SAFE_STR(p->newPw); SAFE_STR(p->name); SAFE_STR(p->phone);
    str_Trim(p->name);

    // 권한 : 본인 또는 관리자만 수정 가능
    if (wcscmp(p->id, client->id) != 0 && client->grade != GRADE_ADMIN)
    {
        SendResult(client, PACK_MEMBER_UPDATE_RES, RESULT_FAIL, L"본인 정보만 수정할 수 있습니다.");
        return;
    }

    const WCHAR* err = NULL;
    if (!valid_Name(p->name, &err) || !valid_Phone(p->phone, &err) || !valid_Age(p->age, &err)
        || (p->newPw[0] != 0 && !valid_Pw(p->newPw, &err)))
    {
        SendResult(client, PACK_MEMBER_UPDATE_RES, RESULT_FAIL, err);
        return;
    }

    if (member_Update(p->id, p->newPw, p->name, p->phone, p->age))
    {
        SendResult(client, PACK_MEMBER_UPDATE_RES, RESULT_SUCCESS,
            p->newPw[0] ? L"회원 정보와 비밀번호가 수정되었습니다." : L"회원 정보가 수정되었습니다.");
        ui_Log(TEXT("[수정] %s -> %s"), client->id, p->id);
        ui_RequestRefresh(false, true);
    }
    else
        SendResult(client, PACK_MEMBER_UPDATE_RES, RESULT_FAIL, L"존재하지 않는 회원입니다.");
}

static void OnMemberDelete(ClientInfo* client, PACK_MEMBER_DELETE* p)
{
    if (!CheckLogin(client, PACK_MEMBER_DELETE_RES)) return;
    SAFE_STR(p->id);

    bool self = (wcscmp(p->id, client->id) == 0);
    if (!self && client->grade != GRADE_ADMIN)
    {
        SendResult(client, PACK_MEMBER_DELETE_RES, RESULT_FAIL, L"본인만 탈퇴할 수 있습니다. (관리자 제외)");
        return;
    }
    if (wcscmp(p->id, L"admin") == 0)
    {
        SendResult(client, PACK_MEMBER_DELETE_RES, RESULT_FAIL, L"기본 관리자 계정은 삭제할 수 없습니다.");
        return;
    }
    if (!member_Delete(p->id))
    {
        SendResult(client, PACK_MEMBER_DELETE_RES, RESULT_FAIL, L"존재하지 않는 회원입니다.");
        return;
    }

    ui_Log(TEXT("[삭제] %s 회원 삭제 (요청자 : %s)"), p->id, client->id);
    if (self)
    {
        SendResult(client, PACK_MEMBER_DELETE_RES, RESULT_SUCCESS, L"회원 탈퇴가 완료되었습니다.");
        Logout(client, L"회원 탈퇴");
    }
    else
    {
        SendResult(client, PACK_MEMBER_DELETE_RES, RESULT_SUCCESS, L"회원이 삭제되었습니다.");
        // 삭제된 회원이 접속 중이면 알리고 퇴장시킨다.
        PACK_SYSTEM sys = pack_Make<PACK_SYSTEM>(PACK_SYSTEM_NOTIFY);
        wcscpy_s(sys.msg, L"관리자에 의해 계정이 삭제되었습니다.");
        if (myserver_SendTo(p->id, &sys, sizeof(sys)))
            myserver_Kick(p->id);
    }
    ui_RequestRefresh(false, true);
}

//---------------------------------------------------------------------
// 네트워크 콜백
//---------------------------------------------------------------------
void RecvCallBackFun(ClientInfo* client, char* msg, int size)
{
    PACKET_HEADER* header = (PACKET_HEADER*)msg;
    switch (header->type)
    {
    case PACK_SIGNUP_REQ:
        if (CheckSize(client, size, sizeof(PACK_SIGNUP))) OnSignup(client, (PACK_SIGNUP*)msg);
        break;
    case PACK_IDCHECK_REQ:
        if (CheckSize(client, size, sizeof(PACK_IDCHECK))) OnIdCheck(client, (PACK_IDCHECK*)msg);
        break;
    case PACK_LOGIN_REQ:
        if (CheckSize(client, size, sizeof(PACK_LOGIN))) OnLogin(client, (PACK_LOGIN*)msg);
        break;
    case PACK_LOGOUT_REQ:
        Logout(client, L"로그아웃 요청");
        break;
    case PACK_CHAT_REQ:
        if (CheckSize(client, size, sizeof(PACK_CHAT))) OnChat(client, (PACK_CHAT*)msg);
        break;
    case PACK_WHISPER_REQ:
        if (CheckSize(client, size, sizeof(PACK_WHISPER))) OnWhisper(client, (PACK_WHISPER*)msg);
        break;
    case PACK_MEMBER_SELECT_REQ:
        if (CheckSize(client, size, sizeof(PACK_MEMBER_SELECT))) OnMemberSelect(client, (PACK_MEMBER_SELECT*)msg);
        break;
    case PACK_MEMBER_SELECTALL_REQ:
        if (CheckSize(client, size, sizeof(PACK_MEMBER_SELECTALL))) OnMemberSelectAll(client, (PACK_MEMBER_SELECTALL*)msg);
        break;
    case PACK_MEMBER_UPDATE_REQ:
        if (CheckSize(client, size, sizeof(PACK_MEMBER_UPDATE))) OnMemberUpdate(client, (PACK_MEMBER_UPDATE*)msg);
        break;
    case PACK_MEMBER_DELETE_REQ:
        if (CheckSize(client, size, sizeof(PACK_MEMBER_DELETE))) OnMemberDelete(client, (PACK_MEMBER_DELETE*)msg);
        break;
    default:
        ui_Log(TEXT("[경고] %s:%d 알 수 없는 패킷 (type=%d)"), client->ip, client->port, header->type);
        break;
    }
}

void ConnectCallBackFun(ClientInfo* client, bool connect)
{
    if (connect)
    {
        ui_Log(TEXT("[접속] %s:%d"), client->ip, client->port);
    }
    else
    {
        Logout(client, L"연결 종료");
        ui_Log(TEXT("[종료] %s:%d"), client->ip, client->port);
    }
    ui_RequestRefresh(true, false);
}

//---------------------------------------------------------------------
// 서버 제어 / 관리자 기능 (UI 스레드에서 호출)
//---------------------------------------------------------------------
void manager_Init(HWND hDlg)
{
    ui_Init(hDlg);
    member_Init();
    ui_RequestRefresh(true, true);
}

void manager_Exit()
{
    ma_ServerStop();
    member_Exit();
}

bool ma_ServerStart(int port)
{
    if (!myserver_Start(port, RecvCallBackFun, ConnectCallBackFun))
        return false;
    ui_Log(TEXT("[서버] 포트 %d 에서 서버 시작"), port);
    return true;
}

void ma_ServerStop()
{
    if (!myserver_IsRunning())
        return;
    myserver_Stop();
    ui_Log(TEXT("[서버] 서버 중지"));
    ui_RequestRefresh(true, true);
}

void ma_SendNotice(const WCHAR* msg)
{
    WCHAR buf[MAX_MSG];
    swprintf_s(buf, L"[공지] %s", msg);
    SendSystem(NULL, buf);
    ui_Log(TEXT("[공지] %s"), msg);
}

bool ma_KickUser(const WCHAR* id)
{
    PACK_SYSTEM sys = pack_Make<PACK_SYSTEM>(PACK_SYSTEM_NOTIFY);
    wcscpy_s(sys.msg, L"서버 관리자에 의해 강제 퇴장되었습니다.");
    myserver_SendTo(id, &sys, sizeof(sys));

    bool ok = myserver_Kick(id);
    if (ok)
        ui_Log(TEXT("[강퇴] %s"), id);
    return ok;
}

bool ma_DeleteMember(const WCHAR* id)
{
    if (wcscmp(id, L"admin") == 0)
        return false;
    if (myserver_IsLogin(id))
        ma_KickUser(id);
    bool ok = member_Delete(id);
    if (ok)
    {
        ui_Log(TEXT("[삭제] 서버 관리자가 %s 회원 삭제"), id);
        ui_RequestRefresh(false, true);
    }
    return ok;
}
