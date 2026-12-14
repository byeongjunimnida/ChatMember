//PacketHandler.cs - 패킷 종류별 처리 (ChatServer 의 partial)
//  모든 입력값은 클라이언트에서 검증했더라도 서버에서 다시 검증한다.
using System;
using System.Linq;
using System.Threading.Tasks;
using ChatMember.Common;
using ChatMember.Server.Data;

namespace ChatMember.Server.Core
{
    public partial class ChatServer
    {
        private static readonly TimeSpan FloodInterval = TimeSpan.FromMilliseconds(500);

        private Task HandleAsync(Session s, Envelope env)
        {
            // 로그인 전에 허용되는 요청
            switch (env.Type)
            {
                case PacketType.Ping:    return s.SendAsync(PacketType.Pong, new ResultDto { Ok = true, Message = DateTime.Now.ToString("HH:mm:ss") }, env.Seq);
                case PacketType.Pong:    return Task.FromResult(0);
                case PacketType.IdCheck: return OnIdCheck(s, env);
                case PacketType.Signup:  return OnSignup(s, env);
                case PacketType.Login:   return OnLogin(s, env);
            }

            if (!s.IsLoggedIn)
            {
                WriteLog(LogLevel.Warn, "{0} : 로그인 전 요청 거부 ({1})", s.Display, env.Type);
                return s.ResultAsync(env.Type, false, "로그인이 필요합니다.", env.Seq);
            }

            switch (env.Type)
            {
                case PacketType.Logout:         return OnLogout(s, env);
                case PacketType.Chat:           return OnChat(s, env);
                case PacketType.Whisper:        return OnWhisper(s, env);
                case PacketType.UserList:       return OnUserList(s);
                case PacketType.MemberSearch:   return OnMemberSearch(s, env);
                case PacketType.MemberInfo:     return OnMemberInfo(s, env);
                case PacketType.MemberUpdate:   return OnMemberUpdate(s, env);
                case PacketType.PasswordChange: return OnPasswordChange(s, env);
                case PacketType.Withdraw:       return OnWithdraw(s, env);
                case PacketType.MemoSend:       return OnMemoSend(s, env);
                case PacketType.MemoList:       return OnMemoList(s, env);
                case PacketType.MemoRead:       return OnMemoRead(s, env);
                case PacketType.MemoDelete:     return OnMemoDelete(s, env);
            }

            WriteLog(LogLevel.Warn, "{0} : 알 수 없는 패킷 {1}", s.Display, (int)env.Type);
            return s.ResultAsync(env.Type, false, "지원하지 않는 요청입니다.", env.Seq);
        }

        #region 인증
        private Task OnIdCheck(Session s, Envelope env)
        {
            string id = (env.Body<IdCheckReq>().Id ?? "").Trim();
            string err = Validator.Id(id, true);
            if (err == null && Members.Exists(id)) err = "이미 사용 중인 아이디입니다.";
            return s.ResultAsync(PacketType.IdCheck, err == null, err ?? "사용 가능한 아이디입니다.", env.Seq);
        }

        private Task OnSignup(Session s, Envelope env)
        {
            SignupReq r = env.Body<SignupReq>();
            string id = (r.Id ?? "").Trim();
            string name = Validator.Clean(r.Name);

            string err = Validator.Id(id, true) ?? Validator.Password(r.Password, id) ?? Validator.Name(name)
                      ?? Validator.Email(r.Email) ?? Validator.Phone(r.Phone) ?? Validator.BirthYear(r.BirthYear);
            if (err == null && Members.EmailInUse(r.Email, null)) err = "이미 사용 중인 이메일입니다.";
            if (err != null)
                return s.ResultAsync(PacketType.Signup, false, err, env.Seq);

            Member m = new Member { Id = id, Name = name, Email = r.Email.Trim(), Phone = r.Phone, BirthYear = r.BirthYear, Grade = Grade.Normal, JoinDate = DateTime.Now };
            m.SetPassword(r.Password);
            if (!Members.Add(m))
                return s.ResultAsync(PacketType.Signup, false, "이미 사용 중인 아이디입니다.", env.Seq);

            // 가입 환영 쪽지
            Memos.Add("admin", id, "가입을 환영합니다!", string.Format("{0}님, 가입을 환영합니다.\r\n채팅창에서 /help 를 입력하면 사용 가능한 명령어를 볼 수 있습니다.", name));

            WriteLog(LogLevel.Info, "회원가입 : {0}({1}) from {2}", name, id, s.Address);
            NotifyMembers();
            return s.ResultAsync(PacketType.Signup, true, "회원가입이 완료되었습니다. 로그인 해주세요.", env.Seq);
        }

        private async Task OnLogin(Session s, Envelope env)
        {
            LoginReq r = env.Body<LoginReq>();
            if (s.IsLoggedIn)
            {
                await s.SendAsync(PacketType.Login, new LoginAck { Ok = false, Message = "이미 로그인 되어 있습니다." }, env.Seq);
                return;
            }

            string id = (r.Id ?? "").Trim();
            Member m;
            LoginResult result = Validator.Id(id) != null ? LoginResult.NoUser : Members.Login(id, r.Password ?? "", out m);
            m = result == LoginResult.NoUser ? null : Members.Find(id);

            string fail = null;
            switch (result)
            {
                case LoginResult.NoUser:        fail = "아이디 또는 비밀번호가 올바르지 않습니다."; break;
                case LoginResult.WrongPassword: fail = string.Format("아이디 또는 비밀번호가 올바르지 않습니다. ({0}/{1})", m.FailCount, Protocol.MaxLoginFail); break;
                case LoginResult.Locked:
                    int remain = (int)Math.Ceiling((m.LockUntil.Value - DateTime.Now).TotalSeconds);
                    fail = string.Format("로그인 {0}회 실패로 계정이 잠겼습니다. {1}초 후 다시 시도하세요.", Protocol.MaxLoginFail, remain);
                    break;
            }
            if (fail != null)
            {
                WriteLog(LogLevel.Warn, "로그인 실패 : {0} ({1}) from {2}", id, result, s.Address);
                await s.SendAsync(PacketType.Login, new LoginAck { Ok = false, Message = fail }, env.Seq);
                return;
            }

            // 중복 로그인 : 기존 접속을 끊는다
            Session old = FindOnline(id);
            if (old != null)
            {
                await old.SendAsync(PacketType.Kicked, ResultDto.Fail(PacketType.Kicked, "다른 곳에서 같은 아이디로 로그인하여 연결을 종료합니다."));
                old.Member = null;
                old.Close();
                WriteLog(LogLevel.Warn, "중복 로그인 : {0} - 기존 연결 종료", id);
            }

            s.Member = m;
            await s.SendAsync(PacketType.Login, new LoginAck
            {
                Ok = true,
                Message = string.Format("{0}님 환영합니다.", m.Name),
                Me = m.ToDto(true, false),
                UnreadMemo = Memos.Unread(id),
                ServerTime = DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss")
            }, env.Seq);

            WriteLog(LogLevel.Info, "로그인 : {0}{1}", s.Display, r.Reconnect ? " (재접속)" : "");
            if (!r.Reconnect)
                await BroadcastSystemAsync(string.Format("{0}님이 입장하셨습니다.", m.Name));
            await BroadcastUserListAsync();
            NotifySessions();
            NotifyMembers();
        }

        private async Task OnLogout(Session s, Envelope env)
        {
            Member m = s.Member;
            s.Member = null;
            await s.ResultAsync(PacketType.Logout, true, "로그아웃 되었습니다.", env.Seq);
            WriteLog(LogLevel.Info, "로그아웃 : {0}({1})", m.Name, m.Id);
            await BroadcastSystemAsync(string.Format("{0}님이 퇴장하셨습니다.", m.Name));
            await BroadcastUserListAsync();
            NotifySessions();
            NotifyMembers();
        }
        #endregion

        #region 채팅
        // 도배 검사. 너무 빠르면 false
        private bool CheckFlood(Session s)
        {
            DateTime now = DateTime.Now;
            if (now - s.LastChat < FloodInterval)
            {
                s.FloodWarnings++;
                return false;
            }
            s.LastChat = now;
            s.FloodWarnings = 0;
            return true;
        }

        private async Task OnChat(Session s, Envelope env)
        {
            ChatDto c = env.Body<ChatDto>();
            string text = Validator.Clean(c.Text);
            string err = Validator.Chat(text, Protocol.MaxChatLength);
            if (err != null) { await s.ResultAsync(PacketType.Chat, false, err, env.Seq); return; }

            if (!CheckFlood(s))
            {
                await s.ResultAsync(PacketType.Chat, false, "메시지를 너무 빠르게 보내고 있습니다.", env.Seq);
                if (s.FloodWarnings >= 10)
                    await KickAsync(s.SessionId, "도배로 인해 강제 퇴장되었습니다.");
                return;
            }

            ChatDto msg = new ChatDto { From = s.Member.Id, FromName = s.Member.Name, Text = Validator.Filter(text), Time = DateTime.Now.ToString("HH:mm:ss") };
            System.Threading.Interlocked.Increment(ref TotalChats);
            WriteLog(LogLevel.Chat, "[{0}] {1}", s.Member.Name, msg.Text);
            await BroadcastAsync(PacketType.Chat, msg);
        }

        private async Task OnWhisper(Session s, Envelope env)
        {
            ChatDto c = env.Body<ChatDto>();
            string text = Validator.Clean(c.Text);
            string err = Validator.Chat(text, Protocol.MaxChatLength);
            if (err == null && c.To == s.Member.Id) err = "자기 자신에게는 귓속말을 보낼 수 없습니다.";
            if (err == null && !CheckFlood(s)) err = "메시지를 너무 빠르게 보내고 있습니다.";

            Session target = err == null ? FindOnline(c.To) : null;
            if (err == null && target == null)
                err = Members.Exists(c.To ?? "") ? "상대방이 접속 중이 아닙니다. 쪽지를 이용해 주세요." : "존재하지 않는 사용자입니다.";
            if (err != null) { await s.ResultAsync(PacketType.Whisper, false, err, env.Seq); return; }

            ChatDto msg = new ChatDto { From = s.Member.Id, FromName = s.Member.Name, To = c.To, Text = Validator.Filter(text), Time = DateTime.Now.ToString("HH:mm:ss") };
            await target.SendAsync(PacketType.Whisper, msg);
            await s.SendAsync(PacketType.Whisper, msg);        // 보낸 사람 화면에도 표시
            System.Threading.Interlocked.Increment(ref TotalChats);
            WriteLog(LogLevel.Chat, "[귓속말] {0} -> {1} : {2}", s.Member.Id, c.To, msg.Text);
        }

        private Task OnUserList(Session s)
        {
            UserListDto list = new UserListDto
            {
                Users = sessions.Values.Where(x => x.IsLoggedIn).Select(x => x.Member.ToDto(true, true)).ToList()
            };
            return s.SendAsync(PacketType.UserList, list);
        }
        #endregion

        #region 회원 관리
        private Task OnMemberSearch(Session s, Envelope env)
        {
            MemberSearchReq r = env.Body<MemberSearchReq>();
            string keyword = Validator.Clean(r.Keyword);
            if (keyword.Length > 30)
                return s.ResultAsync(PacketType.MemberSearch, false, "검색어는 30자 이하로 입력하세요.", env.Seq);

            var list = Members.Search(r.Field, keyword)
                              .Select(m => m.ToDto(IsOnline(m.Id), !s.IsAdmin && m.Id != s.UserId))   // 관리자/본인 외에는 개인정보 마스킹
                              .Where(d => !r.OnlineOnly || d.Online)
                              .ToList();

            return s.SendAsync(PacketType.MemberSearch, new MemberListAck { Members = list, Total = Members.Count }, env.Seq);
        }

        private Task OnMemberInfo(Session s, Envelope env)
        {
            string id = env.Body<MemberInfoReq>().Id ?? s.UserId;
            Member m = Members.Find(id);
            if (m == null)
                return s.ResultAsync(PacketType.MemberInfo, false, "존재하지 않는 회원입니다.", env.Seq);
            return s.SendAsync(PacketType.MemberInfo, m.ToDto(IsOnline(id), !s.IsAdmin && id != s.UserId), env.Seq);
        }

        private async Task OnMemberUpdate(Session s, Envelope env)
        {
            MemberUpdateReq r = env.Body<MemberUpdateReq>();
            string id = string.IsNullOrEmpty(r.Id) ? s.UserId : r.Id;

            // 권한 : 본인 또는 관리자
            if (id != s.UserId && !s.IsAdmin)
            {
                WriteLog(LogLevel.Warn, "{0} : 권한 없는 회원 수정 시도 ({1})", s.Display, id);
                await s.ResultAsync(PacketType.MemberUpdate, false, "다른 회원의 정보를 수정할 권한이 없습니다.", env.Seq);
                return;
            }

            string name = Validator.Clean(r.Name);
            string err = Validator.Name(name) ?? Validator.Email(r.Email) ?? Validator.Phone(r.Phone) ?? Validator.BirthYear(r.BirthYear);
            if (err == null && Members.EmailInUse(r.Email, id)) err = "이미 사용 중인 이메일입니다.";
            if (err != null) { await s.ResultAsync(PacketType.MemberUpdate, false, err, env.Seq); return; }

            if (!Members.Update(id, m => { m.Name = name; m.Email = r.Email.Trim(); m.Phone = r.Phone; m.BirthYear = r.BirthYear; }))
            {
                await s.ResultAsync(PacketType.MemberUpdate, false, "존재하지 않는 회원입니다.", env.Seq);
                return;
            }

            WriteLog(LogLevel.Info, "회원 정보 수정 : {0} by {1}", id, s.UserId);
            await s.ResultAsync(PacketType.MemberUpdate, true, "회원 정보가 수정되었습니다.", env.Seq);

            // 본인 정보가 바뀌었으면 최신 정보 전달
            Session owner = FindOnline(id);
            if (owner != null)
                await owner.SendAsync(PacketType.MemberInfo, Members.Find(id).ToDto(true, false));
            await BroadcastUserListAsync();
            NotifyMembers();
        }

        private Task OnPasswordChange(Session s, Envelope env)
        {
            PasswordChangeReq r = env.Body<PasswordChangeReq>();
            Member me = s.Member;
            string err = null;
            if (!me.CheckPassword(r.Current ?? "")) err = "현재 비밀번호가 올바르지 않습니다.";
            else if ((err = Validator.Password(r.NewPassword, me.Id)) != null) { }
            else if (r.Current == r.NewPassword) err = "현재 비밀번호와 다른 비밀번호를 입력하세요.";

            if (err != null)
                return s.ResultAsync(PacketType.PasswordChange, false, err, env.Seq);

            Members.Update(me.Id, m => m.SetPassword(r.NewPassword));
            WriteLog(LogLevel.Info, "비밀번호 변경 : {0}", me.Id);
            return s.ResultAsync(PacketType.PasswordChange, true, "비밀번호가 변경되었습니다.", env.Seq);
        }

        private async Task OnWithdraw(Session s, Envelope env)
        {
            WithdrawReq r = env.Body<WithdrawReq>();
            Member me = s.Member;
            string err = null;
            if (me.Grade == Grade.Admin) err = "관리자 계정은 탈퇴할 수 없습니다.";
            else if (!me.CheckPassword(r.Password ?? "")) err = "비밀번호가 올바르지 않습니다.";
            if (err != null) { await s.ResultAsync(PacketType.Withdraw, false, err, env.Seq); return; }

            Members.Remove(me.Id);
            Memos.RemoveUser(me.Id);
            s.Member = null;
            WriteLog(LogLevel.Info, "회원 탈퇴 : {0}({1})", me.Name, me.Id);

            await s.ResultAsync(PacketType.Withdraw, true, "회원 탈퇴가 완료되었습니다. 그동안 이용해 주셔서 감사합니다.", env.Seq);
            await BroadcastSystemAsync(string.Format("{0}님이 퇴장하셨습니다.", me.Name));
            await BroadcastUserListAsync();
            NotifySessions();
            NotifyMembers();
        }
        #endregion

        #region 쪽지
        private async Task OnMemoSend(Session s, Envelope env)
        {
            MemoDto r = env.Body<MemoDto>();
            string to = (r.To ?? "").Trim();
            string title = Validator.Clean(r.Title);
            string text = Validator.Clean(r.Text);

            string err = null;
            if (!Members.Exists(to)) err = "받는 사람 아이디가 존재하지 않습니다.";
            else if (to == s.UserId) err = "자기 자신에게는 쪽지를 보낼 수 없습니다.";
            else if (title.Length == 0 || title.Length > 50) err = "제목은 1~50자로 입력하세요.";
            else err = Validator.Chat(text, Protocol.MaxMemoLength);
            if (err != null) { await s.ResultAsync(PacketType.MemoSend, false, err, env.Seq); return; }

            Memo m = Memos.Add(s.UserId, to, Validator.Filter(title), Validator.Filter(text));
            WriteLog(LogLevel.Info, "쪽지 : {0} -> {1} \"{2}\"", s.UserId, to, title);
            await s.ResultAsync(PacketType.MemoSend, true, string.Format("{0}님에게 쪽지를 보냈습니다.", to), env.Seq);

            // 받는 사람이 접속 중이면 바로 알림
            Session target = FindOnline(to);
            if (target != null)
                await target.SendAsync(PacketType.MemoArrived, m.ToDto(false));
        }

        private Task OnMemoList(Session s, Envelope env)
        {
            bool sent = env.Body<MemoListReq>().Sent;
            var list = (sent ? Memos.Sent(s.UserId) : Memos.Inbox(s.UserId)).Select(m => m.ToDto(false)).ToList();
            return s.SendAsync(PacketType.MemoList, new MemoListAck { Sent = sent, Memos = list }, env.Seq);
        }

        private Task OnMemoRead(Session s, Envelope env)
        {
            Memo m = Memos.Open(env.Body<MemoNoReq>().No, s.UserId);
            if (m == null)
                return s.ResultAsync(PacketType.MemoRead, false, "쪽지를 찾을 수 없습니다.", env.Seq);
            return s.SendAsync(PacketType.MemoRead, m.ToDto(true), env.Seq);
        }

        private Task OnMemoDelete(Session s, Envelope env)
        {
            bool ok = Memos.Delete(env.Body<MemoNoReq>().No, s.UserId);
            return s.ResultAsync(PacketType.MemoDelete, ok, ok ? "쪽지를 삭제했습니다." : "쪽지를 찾을 수 없습니다.", env.Seq);
        }
        #endregion
    }
}
