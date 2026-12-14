// ServerHandler.cpp - 패킷 종류별 처리
#include "std.h"

#define CHAT_INTERVAL_MS    500     // 도배 방지 : 0.5초 안에 연속 전송 금지

// 로그인이 필요한 요청 검사
#define REQUIRE_LOGIN(s, req) \
    if (!(s)->IsLogin()) { SendResult(s, req, false, L"로그인이 필요합니다."); return; }

#define REQUIRE_ADMIN(s, req) \
    if (!(s)->IsAdmin()) { SendResult(s, req, false, L"관리자만 사용할 수 있는 기능입니다."); \
                           LOG(L"[경고] 권한 없는 관리자 요청 : %s", (s)->id.c_str()); return; }

void CServer::Dispatch(CSession* s, CPacket& pk)
{
    switch (pk.Type())
    {
    case PacketType::C_SIGNUP:        OnSignup(s, pk);        break;
    case PacketType::C_IDCHECK:       OnIdCheck(s, pk);       break;
    case PacketType::C_LOGIN:         OnLogin(s, pk);         break;
    case PacketType::C_LOGOUT:        OnLogout(s);            break;
    case PacketType::C_ROOM_LIST:     OnRoomList(s);          break;
    case PacketType::C_ROOM_ENTER:    OnRoomEnter(s, pk);     break;
    case PacketType::C_CHAT:          OnChat(s, pk);          break;
    case PacketType::C_WHISPER:       OnWhisper(s, pk);       break;
    case PacketType::C_MEMBER_LIST:   OnMemberList(s, pk);    break;
    case PacketType::C_MEMBER_INFO:   OnMemberInfo(s, pk);    break;
    case PacketType::C_MEMBER_UPDATE: OnMemberUpdate(s, pk);  break;
    case PacketType::C_PW_CHANGE:     OnPwChange(s, pk);      break;
    case PacketType::C_WITHDRAW:      OnWithdraw(s, pk);      break;
    case PacketType::C_ADMIN_GRADE:   OnAdminGrade(s, pk);    break;
    case PacketType::C_ADMIN_BAN:     OnAdminBan(s, pk);      break;
    case PacketType::C_ADMIN_KICK:    OnAdminKick(s, pk);     break;
    case PacketType::C_STATS:         OnStats(s);             break;
    case PacketType::C_PING:
    {
        uint32_t tick = 0;
        pk >> tick;
        CPacket pong(PacketType::S_PONG);
        pong << tick;
        Send(s, pong);
        break;
    }
    default:
        LOG(L"[경고] %s 알 수 없는 패킷 type=%d", s->Address().c_str(), (int)pk.Type());
        break;
    }
}

//---------------------------------------------------------------------
// 회원가입 / 로그인
//---------------------------------------------------------------------
void CServer::OnSignup(CSession* s, CPacket& pk)
{
    std::wstring id, pw, name, phone, email;
    pk >> id >> pw >> name >> phone >> email;
    if (pk.IsError())
        return SendResult(s, PacketType::C_SIGNUP, false, L"잘못된 요청입니다.");

    name = Validator::Trim(name);
    std::wstring err;
    if (!(err = Validator::Id(id)).empty() || !(err = Validator::Password(pw)).empty() ||
        !(err = Validator::Name(name)).empty() || !(err = Validator::Phone(phone)).empty() ||
        !(err = Validator::Email(email)).empty())
        return SendResult(s, PacketType::C_SIGNUP, false, err);

    if (m_db.Insert(id, pw, name, phone, email) == CMemberDB::DUPLICATE)
        return SendResult(s, PacketType::C_SIGNUP, false, L"이미 사용 중인 아이디입니다.");

    LOG(L"[가입] %s (%s) from %s", id.c_str(), name.c_str(), s->Address().c_str());
    SendResult(s, PacketType::C_SIGNUP, true, L"회원가입이 완료되었습니다!");
    if (m_event) m_event->OnMemberChanged();
}

void CServer::OnIdCheck(CSession* s, CPacket& pk)
{
    std::wstring id;
    pk >> id;
    std::wstring err = Validator::Id(id);
    if (!err.empty())
        SendResult(s, PacketType::C_IDCHECK, false, err);
    else if (m_db.Exists(id))
        SendResult(s, PacketType::C_IDCHECK, false, L"이미 사용 중인 아이디입니다.");
    else
        SendResult(s, PacketType::C_IDCHECK, true, L"사용 가능한 아이디입니다.");
}

void CServer::OnLogin(CSession* s, CPacket& pk)
{
    std::wstring id, pw;
    pk >> id >> pw;

    CPacket res(PacketType::S_LOGIN);
    if (pk.IsError())
    {
        res << false << L"잘못된 요청입니다.";
        return Send(s, res);
    }
    if (s->IsLogin())
    {
        res << false << L"이미 로그인된 연결입니다.";
        return Send(s, res);
    }

    // 다른 곳에서 접속 중이면 기존 연결을 끊고 새로 로그인 (중복 로그인 방지)
    //  (비밀번호가 맞을 때만 기존 연결을 끊는다)
    if (FindById(id) && m_db.CheckPassword(id, pw) == CMemberDB::OK)
        Kick(id, L"다른 곳에서 같은 아이디로 로그인하여 연결을 종료합니다.");

    MemberRecord* m = nullptr;
    int info = 0;
    switch (m_db.Login(id, pw, &m, &info))
    {
    case CMemberDB::OK:
        s->id = m->id;
        s->name = m->name;
        s->grade = m->grade;
        res << true << Util::Format(L"%s님 환영합니다! (최근 접속 %s)", m->name.c_str(), m->lastLogin.c_str()) << ToData(m);
        Send(s, res);
        LOG(L"[로그인] %s (%s) %s", m->id.c_str(), GradeName(m->grade), s->Address().c_str());
        if (m_event) { m_event->OnSessionChanged(); m_event->OnMemberChanged(); }
        return;
    case CMemberDB::NOT_FOUND:
        res << false << L"존재하지 않는 아이디입니다.";
        break;
    case CMemberDB::WRONG_PW:
        res << false << Util::Format(L"비밀번호가 틀렸습니다. (남은 시도 %d회)", info);
        break;
    case CMemberDB::LOCKED:
        res << false << Util::Format(L"로그인 %d회 실패로 잠겼습니다. %d초 후 다시 시도하세요.", CMemberDB::MAX_FAIL, info);
        LOG(L"[보안] %s 계정 로그인 잠금 (%s)", id.c_str(), s->Address().c_str());
        break;
    case CMemberDB::BANNED:
        res << false << L"이용이 정지된 계정입니다. 관리자에게 문의하세요.";
        break;
    default:
        res << false << L"로그인 실패";
    }
    Send(s, res);
}

void CServer::OnLogout(CSession* s)
{
    if (!s->IsLogin()) return;
    LOG(L"[로그아웃] %s", s->id.c_str());
    LeaveRoom(s);
    s->id.clear();
    s->name.clear();
    s->grade = GRADE_NORMAL;
    BroadcastRoomList();
    if (m_event) { m_event->OnSessionChanged(); m_event->OnMemberChanged(); }
}

//---------------------------------------------------------------------
// 채팅방
//---------------------------------------------------------------------
void CServer::OnRoomList(CSession* s)
{
    REQUIRE_LOGIN(s, PacketType::C_ROOM_LIST);
    CPacket pk(PacketType::S_ROOM_LIST);
    pk << ROOM_COUNT;
    for (int i = 0; i < ROOM_COUNT; i++)
        pk << i << ROOM_NAMES[i] << RoomUserCount(i);
    Send(s, pk);
}

void CServer::LeaveRoom(CSession* s)
{
    int old = s->room;
    if (old < 0) return;
    s->room = -1;

    CPacket pk(PacketType::S_NOTICE);
    pk << (int)NOTICE_INFO << (s->id + L"님이 나가셨습니다.");
    SendRoom(old, pk);
    BroadcastRoomUsers(old);
}

void CServer::OnRoomEnter(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_ROOM_ENTER);
    int room = -1;
    pk >> room;

    CPacket res(PacketType::S_ROOM_ENTER);
    if (pk.IsError() || room < 0 || room >= ROOM_COUNT)
    {
        res << false << -1 << L"존재하지 않는 방입니다.";
        return Send(s, res);
    }
    if (room == s->room)
    {
        res << false << room << L"이미 입장한 방입니다.";
        return Send(s, res);
    }

    LeaveRoom(s);
    s->room = room;
    res << true << room << ROOM_NAMES[room];
    Send(s, res);

    CPacket notice(PacketType::S_NOTICE);
    notice << (int)NOTICE_INFO << (s->name + L"(" + s->id + L")님이 입장하셨습니다.");
    SendRoom(room, notice);
    BroadcastRoomUsers(room);
    BroadcastRoomList();
    if (m_event) m_event->OnSessionChanged();
}

void CServer::OnChat(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_CHAT);
    std::wstring msg;
    pk >> msg;

    if (s->room < 0)
        return SendNotice(s, NOTICE_WARN, L"먼저 채팅방에 입장하세요.");

    std::wstring err = Validator::Message(msg);
    if (pk.IsError() || !err.empty())
        return SendNotice(s, NOTICE_WARN, err.empty() ? L"잘못된 메시지입니다." : err);

    // 도배 방지
    ULONGLONG now = GetTickCount64();
    if (now - s->lastChatTick < CHAT_INTERVAL_MS && s->grade != GRADE_ADMIN)
        return SendNotice(s, NOTICE_WARN, L"메시지를 너무 빠르게 보내고 있습니다. 잠시 후 다시 시도하세요.");
    s->lastChatTick = now;
    s->chatCount++;
    m_totalChats++;

    CPacket res(PacketType::S_CHAT);
    res << s->room << s->id << s->name << s->grade << Validator::FilterBadWords(Validator::Trim(msg)) << Util::TimeHM();
    SendRoom(s->room, res);
}

void CServer::OnWhisper(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_WHISPER);
    std::wstring to, msg;
    pk >> to >> msg;

    std::wstring err = Validator::Message(msg);
    if (pk.IsError() || !err.empty())
        return SendNotice(s, NOTICE_WARN, err.empty() ? L"잘못된 메시지입니다." : err);
    if (to == s->id)
        return SendNotice(s, NOTICE_WARN, L"자기 자신에게는 귓속말을 보낼 수 없습니다.");

    CSession* target = FindById(to);
    if (!target)
        return SendNotice(s, NOTICE_WARN, L"'" + to + L"'님은 접속 중이 아닙니다.");

    CPacket res(PacketType::S_WHISPER);
    res << s->id << to << Validator::FilterBadWords(Validator::Trim(msg)) << Util::TimeHM();
    Send(target, res);
    Send(s, res);
    m_totalChats++;
}

//---------------------------------------------------------------------
// 회원 관리
//---------------------------------------------------------------------
void CServer::OnMemberList(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_MEMBER_LIST);
    int field = FIELD_ALL;
    std::wstring keyword;
    pk >> field >> keyword;
    keyword = Validator::Trim(keyword);

    std::vector<MemberRecord*> list = m_db.Search(field, keyword);
    // 패킷 크기 제한(8KB)을 넘지 않도록 최대 30명까지 전송
    const int MAX_SEND = 30;
    int count = (int)std::min<size_t>(list.size(), MAX_SEND);

    CPacket res(PacketType::S_MEMBER_LIST);
    res << (int)list.size() << count;
    for (int i = 0; i < count; i++)
    {
        MemberData d = ToData(list[i]);
        if (!s->IsAdmin() && d.id != s->id)
        {
            // 일반 회원에게는 다른 회원의 연락처를 일부 가린다. (개인정보 보호)
            if (d.phone.size() > 4) d.phone = d.phone.substr(0, 4) + L"****" + d.phone.substr(d.phone.size() - 4);
            size_t at = d.email.find(L'@');
            if (at != std::wstring::npos && at > 2) d.email = d.email.substr(0, 2) + std::wstring(at - 2, L'*') + d.email.substr(at);
        }
        res << d;
    }
    Send(s, res);
}

void CServer::OnMemberInfo(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_MEMBER_INFO);
    std::wstring id;
    pk >> id;

    CPacket res(PacketType::S_MEMBER_INFO);
    MemberRecord* m = m_db.Find(id);
    if (!m)
    {
        res << false << L"존재하지 않는 회원입니다.";
        return Send(s, res);
    }
    MemberData d = ToData(m);
    if (!s->IsAdmin() && d.id != s->id)
    {
        if (d.phone.size() > 4) d.phone = d.phone.substr(0, 4) + L"****" + d.phone.substr(d.phone.size() - 4);
    }
    res << true << L"" << d;
    Send(s, res);
}

void CServer::OnMemberUpdate(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_MEMBER_UPDATE);
    std::wstring name, phone, email;
    pk >> name >> phone >> email;
    name = Validator::Trim(name);

    std::wstring err;
    if (pk.IsError())
        return SendResult(s, PacketType::C_MEMBER_UPDATE, false, L"잘못된 요청입니다.");
    if (!(err = Validator::Name(name)).empty() || !(err = Validator::Phone(phone)).empty() ||
        !(err = Validator::Email(email)).empty())
        return SendResult(s, PacketType::C_MEMBER_UPDATE, false, err);

    m_db.Update(s->id, name, phone, email);
    s->name = name;
    LOG(L"[수정] %s 회원 정보 수정", s->id.c_str());
    SendResult(s, PacketType::C_MEMBER_UPDATE, true, L"회원 정보가 수정되었습니다.");
    if (s->room >= 0) BroadcastRoomUsers(s->room);
    if (m_event) m_event->OnMemberChanged();
}

void CServer::OnPwChange(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_PW_CHANGE);
    std::wstring oldPw, newPw;
    pk >> oldPw >> newPw;

    std::wstring err = Validator::Password(newPw);
    if (pk.IsError() || !err.empty())
        return SendResult(s, PacketType::C_PW_CHANGE, false, err.empty() ? L"잘못된 요청입니다." : err);
    if (oldPw == newPw)
        return SendResult(s, PacketType::C_PW_CHANGE, false, L"새 비밀번호가 현재 비밀번호와 같습니다.");

    if (m_db.ChangePassword(s->id, oldPw, newPw) != CMemberDB::OK)
        return SendResult(s, PacketType::C_PW_CHANGE, false, L"현재 비밀번호가 일치하지 않습니다.");

    LOG(L"[보안] %s 비밀번호 변경", s->id.c_str());
    SendResult(s, PacketType::C_PW_CHANGE, true, L"비밀번호가 변경되었습니다.");
}

void CServer::OnWithdraw(CSession* s, CPacket& pk)
{
    REQUIRE_LOGIN(s, PacketType::C_WITHDRAW);
    std::wstring pw;
    pk >> pw;

    if (s->id == L"admin")
        return SendResult(s, PacketType::C_WITHDRAW, false, L"기본 관리자 계정은 탈퇴할 수 없습니다.");
    if (m_db.CheckPassword(s->id, pw) != CMemberDB::OK)
        return SendResult(s, PacketType::C_WITHDRAW, false, L"비밀번호가 일치하지 않습니다.");

    std::wstring id = s->id;
    SendResult(s, PacketType::C_WITHDRAW, true, L"회원 탈퇴가 완료되었습니다. 그동안 이용해 주셔서 감사합니다.");
    OnLogout(s);
    m_db.Remove(id);
    LOG(L"[탈퇴] %s", id.c_str());
    if (m_event) m_event->OnMemberChanged();
}

//---------------------------------------------------------------------
// 관리자 기능 (클라이언트의 관리자 계정)
//---------------------------------------------------------------------
void CServer::OnAdminGrade(CSession* s, CPacket& pk)
{
    REQUIRE_ADMIN(s, PacketType::C_ADMIN_GRADE);
    std::wstring id;
    int grade = 0;
    pk >> id >> grade;

    if (grade != GRADE_NORMAL && grade != GRADE_VIP && grade != GRADE_ADMIN)
        return SendResult(s, PacketType::C_ADMIN_GRADE, false, L"잘못된 등급입니다.");
    if (id == L"admin")
        return SendResult(s, PacketType::C_ADMIN_GRADE, false, L"기본 관리자의 등급은 바꿀 수 없습니다.");
    if (!m_db.SetGrade(id, grade))
        return SendResult(s, PacketType::C_ADMIN_GRADE, false, L"존재하지 않는 회원입니다.");

    LOG(L"[관리] %s -> %s 등급 %s", s->id.c_str(), id.c_str(), GradeName(grade));
    OnMemberGradeChanged(id, grade);
    SendResult(s, PacketType::C_ADMIN_GRADE, true, id + L" 회원의 등급을 [" + GradeName(grade) + L"](으)로 변경했습니다.");
    if (m_event) m_event->OnMemberChanged();
}

void CServer::OnAdminBan(CSession* s, CPacket& pk)
{
    REQUIRE_ADMIN(s, PacketType::C_ADMIN_BAN);
    std::wstring id;
    bool ban = false;
    pk >> id >> ban;

    if (id == s->id || id == L"admin")
        return SendResult(s, PacketType::C_ADMIN_BAN, false, L"해당 계정은 정지할 수 없습니다.");
    if (!m_db.SetBanned(id, ban))
        return SendResult(s, PacketType::C_ADMIN_BAN, false, L"존재하지 않는 회원입니다.");

    LOG(L"[관리] %s -> %s %s", s->id.c_str(), id.c_str(), ban ? L"이용 정지" : L"정지 해제");
    if (ban)
        Kick(id, L"관리자에 의해 이용이 정지되었습니다.");
    SendResult(s, PacketType::C_ADMIN_BAN, true, id + (ban ? L" 회원을 이용 정지했습니다." : L" 회원의 정지를 해제했습니다."));
    if (m_event) m_event->OnMemberChanged();
}

void CServer::OnAdminKick(CSession* s, CPacket& pk)
{
    REQUIRE_ADMIN(s, PacketType::C_ADMIN_KICK);
    std::wstring id;
    pk >> id;
    if (id == s->id)
        return SendResult(s, PacketType::C_ADMIN_KICK, false, L"자기 자신은 강퇴할 수 없습니다.");

    if (Kick(id, L"관리자(" + s->id + L")에 의해 강제 퇴장되었습니다."))
        SendResult(s, PacketType::C_ADMIN_KICK, true, id + L" 님을 강제 퇴장시켰습니다.");
    else
        SendResult(s, PacketType::C_ADMIN_KICK, false, L"접속 중이 아닌 회원입니다.");
}

void CServer::OnStats(CSession* s)
{
    REQUIRE_LOGIN(s, PacketType::C_STATS);
    CPacket res(PacketType::S_STATS);
    res << m_db.Count() << LoginCount() << m_totalChats << (int)UptimeSec();
    Send(s, res);
}
