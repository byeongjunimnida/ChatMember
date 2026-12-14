//Manager.cs - 서버 기능 총괄 (싱글톤)
// 네트워크(MyServer) <-> 회원 데이터 <-> 파일(MyFile) 을 연결한다.
using System;
using System.Collections.Generic;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using wb44.data;
using wb44.library;
using wb44.network;

namespace wb44
{
    class Manager
    {
        #region 싱글톤
        public static Manager Instance { get; private set; } = new Manager();
        private Manager() { }
        #endregion

        private readonly MyServer server = new MyServer();
        private Dictionary<string, Member> members = new Dictionary<string, Member>();
        private readonly Dictionary<Socket, string> logins = new Dictionary<Socket, string>();   // 소켓 -> 로그인 아이디
        private readonly object dataLock = new object();
        private int chatCount = 0;
        private DateTime startTime;

        #region 초기화 / 시작 / 종료
        public void Init()
        {
            int broken;
            members = MyFile.LoadMembers(out broken);
            Log(LogType.System, string.Format("회원 {0}명 로드{1}", members.Count, broken > 0 ? " (손상된 데이터 " + broken + "건 무시)" : ""));

            if (!members.ContainsKey("admin"))
            {
                members.Add("admin", new Member("admin", "admin1234", "관리자", "010-0000-0000", 30, Grade.Admin));
                MyFile.SaveMembers(members);
                Log(LogType.System, "기본 관리자 계정 생성 (admin / admin1234)");
            }

            server.LogMessage = LogCallBack;
            server.RecvMessage = RecvCallBack;
            server.CloseMessage = CloseCallBack;
        }

        public bool Start(int port)
        {
            try
            {
                server.Start(port);
                startTime = DateTime.Now;
                Log(LogType.System, "서버 시작 - 포트 " + port);
                return true;
            }
            catch (SocketException ex)
            {
                Log(LogType.Error, "서버 시작 실패 : " + ex.Message + " (포트가 사용 중인지 확인하세요)");
                return false;
            }
        }

        public void Stop()
        {
            server.SendAll(Packet.Notice("Warn", "서버가 종료됩니다."), LoginSockets());
            server.Stop();
            lock (dataLock) MyFile.SaveMembers(members);
            Log(LogType.System, "서버 종료 - 회원 데이터 저장 완료");
        }
        #endregion

        #region 로그 / 콜백
        public void Log(LogType type, string msg)
        {
            LogData log = new LogData(type, msg);
            ConsoleUI.PrintLog(log);
            MyFile.AppendLog(log);
        }

        private void LogCallBack(LogType type, string ip, int port, string msg)
        {
            Log(type, string.Format("{0}:{1} {2}", ip, port, msg));
        }

        private void CloseCallBack(Socket sock)
        {
            Logout(sock, "연결 종료");
        }

        private void RecvCallBack(Socket sock, string msg)
        {
            PacketType type;
            string[] f;
            if (!Packet.Parse(msg, out type, out f))
            {
                Log(LogType.Error, "알 수 없는 패킷 : " + (msg.Length > 30 ? msg.Substring(0, 30) + "..." : msg));
                Send(sock, Packet.Notice("Warn", "알 수 없는 요청입니다."));
                return;
            }

            try
            {
                switch (type)
                {
                    case PacketType.Signup:          Signup(sock, f);          break;
                    case PacketType.IdCheck:         IdCheck(sock, f);         break;
                    case PacketType.Login:           Login(sock, f);           break;
                    case PacketType.Logout:          Logout(sock, "로그아웃"); break;
                    case PacketType.ChatMessage:     ChatMessage(sock, f);     break;
                    case PacketType.Whisper:         Whisper(sock, f);         break;
                    case PacketType.MemberSelect:    MemberSelect(sock, f);    break;
                    case PacketType.MemberSelectAll: MemberSelectAll(sock, f); break;
                    case PacketType.MemberUpdate:    MemberUpdate(sock, f);    break;
                    case PacketType.MemberDelete:    MemberDelete(sock, f);    break;
                }
            }
            catch (IndexOutOfRangeException)
            {
                // 필드 수가 부족한 패킷
                Log(LogType.Error, type + " 패킷 필드 부족");
                Send(sock, Packet.Result(type, false, "요청 형식이 올바르지 않습니다."));
            }
        }
        #endregion

        #region 도우미
        private string GetLoginId(Socket sock)
        {
            lock (dataLock)
            {
                string id;
                return logins.TryGetValue(sock, out id) ? id : null;
            }
        }

        private bool IsOnline(string id)
        {
            lock (dataLock) return logins.ContainsValue(id);
        }

        private List<Socket> LoginSockets()
        {
            lock (dataLock) return logins.Keys.ToList();
        }

        private Socket FindSocket(string id)
        {
            lock (dataLock) return logins.FirstOrDefault(kv => kv.Value == id).Key;
        }

        private bool IsAdmin(string id)
        {
            lock (dataLock)
            {
                Member m;
                return id != null && members.TryGetValue(id, out m) && m.Grade == Grade.Admin;
            }
        }

        private void Send(Socket sock, string msg)
        {
            server.SendData(sock, msg);
        }

        private void BroadcastUserList()
        {
            List<string> ids;
            lock (dataLock) ids = logins.Values.OrderBy(x => x).ToList();
            server.SendAll(Packet.UserList(ids), LoginSockets());
        }

        private void SaveMembers()
        {
            lock (dataLock) MyFile.SaveMembers(members);
        }
        #endregion

        #region 회원가입 / 로그인
        //[Request] Signup\a아이디\b비밀번호\b이름\b전화번호\b나이
        private void Signup(Socket sock, string[] f)
        {
            string id = Validator.Clean(f[0]), pw = f[1], name = Validator.Clean(f[2]), phone = Validator.Clean(f[3]);
            int age = 0;
            string err = Validator.Id(id) ?? Validator.Password(pw) ?? Validator.Name(name)
                      ?? Validator.Phone(phone) ?? Validator.Age(f[4], out age);
            if (err != null)
            {
                Send(sock, Packet.Result(PacketType.Signup, false, err));
                return;
            }

            lock (dataLock)
            {
                if (members.ContainsKey(id))
                {
                    Send(sock, Packet.Result(PacketType.Signup, false, "이미 사용 중인 아이디입니다."));
                    return;
                }
                members.Add(id, new Member(id, pw, name, phone, age));
            }
            SaveMembers();
            Log(LogType.Member, "회원가입 : " + id + " (" + name + ")");
            Send(sock, Packet.Result(PacketType.Signup, true, "회원가입이 완료되었습니다. 로그인 해주세요."));
        }

        private void IdCheck(Socket sock, string[] f)
        {
            string id = Validator.Clean(f[0]);
            string err = Validator.Id(id);
            bool exists;
            lock (dataLock) exists = members.ContainsKey(id);

            if (err != null)
                Send(sock, Packet.Result(PacketType.IdCheck, false, err));
            else if (exists)
                Send(sock, Packet.Result(PacketType.IdCheck, false, "이미 사용 중인 아이디입니다."));
            else
                Send(sock, Packet.Result(PacketType.IdCheck, true, "사용 가능한 아이디입니다."));
        }

        //[Request] Login\a아이디\b비밀번호
        private void Login(Socket sock, string[] f)
        {
            string id = Validator.Clean(f[0]), pw = f[1];
            Member m;
            string fail = null;

            lock (dataLock)
            {
                if (logins.ContainsKey(sock))
                    fail = "이미 로그인 상태입니다.";
                else if (!members.TryGetValue(id, out m) || !m.CheckPassword(pw))
                    fail = "아이디 또는 비밀번호가 일치하지 않습니다.";
                else if (logins.ContainsValue(id))
                    fail = "이미 접속 중인 아이디입니다.";
                else
                {
                    logins.Add(sock, id);
                    m.LastLogin = DateTime.Now;
                }
                members.TryGetValue(id, out m);
            }

            if (fail != null)
            {
                Send(sock, Packet.Result(PacketType.Login, false, fail));
                Log(LogType.Error, "로그인 실패 : " + id + " - " + fail);
                return;
            }

            SaveMembers();
            Send(sock, Packet.Result(PacketType.Login, true, m.Name + "님 환영합니다!", Packet.MemberToString(m, true)));
            Log(LogType.Login, id + " 로그인");

            server.SendAll(Packet.Notice("Info", id + "님이 입장하셨습니다."), LoginSockets());
            BroadcastUserList();
        }

        private void Logout(Socket sock, string reason)
        {
            string id;
            lock (dataLock)
            {
                if (!logins.TryGetValue(sock, out id)) return;
                logins.Remove(sock);
            }
            Log(LogType.Logout, id + " (" + reason + ")");
            server.SendAll(Packet.Notice("Info", id + "님이 퇴장하셨습니다."), LoginSockets());
            BroadcastUserList();
        }
        #endregion

        #region 채팅
        private void ChatMessage(Socket sock, string[] f)
        {
            string id = GetLoginId(sock);
            if (id == null) { Send(sock, Packet.Notice("Warn", "로그인 후 채팅할 수 있습니다.")); return; }

            string msg = Validator.Clean(string.Join(" ", f));
            string err = Validator.Message(msg);
            if (err != null) { Send(sock, Packet.Notice("Warn", err)); return; }

            chatCount++;
            Log(LogType.Chat, id + " : " + msg);
            server.SendAll(Packet.ChatMessage(id, msg), LoginSockets());
        }

        //[Request] Whisper\a받는사람\b메시지
        private void Whisper(Socket sock, string[] f)
        {
            string from = GetLoginId(sock);
            if (from == null) return;

            string to = Validator.Clean(f[0]), msg = Validator.Clean(f[1]);
            string err = Validator.Message(msg);
            if (err != null) { Send(sock, Packet.Notice("Warn", err)); return; }
            if (to == from) { Send(sock, Packet.Notice("Warn", "자기 자신에게는 귓속말을 보낼 수 없습니다.")); return; }

            Socket target = FindSocket(to);
            if (target == null)
            {
                Send(sock, Packet.Notice("Warn", "'" + to + "'님은 접속 중이 아닙니다."));
                return;
            }
            string packet = Packet.Whisper(from, to, msg);
            Send(target, packet);
            Send(sock, packet);
            Log(LogType.Chat, string.Format("(귓속말) {0} -> {1} : {2}", from, to, msg));
        }
        #endregion

        #region 회원 관리
        private void MemberSelect(Socket sock, string[] f)
        {
            if (GetLoginId(sock) == null) { Send(sock, Packet.Result(PacketType.MemberSelect, false, "로그인이 필요합니다.")); return; }

            string id = Validator.Clean(f[0]);
            Member m;
            bool found;
            lock (dataLock) found = members.TryGetValue(id, out m);

            if (found)
                Send(sock, Packet.Result(PacketType.MemberSelect, true, "조회 성공", Packet.MemberToString(m, IsOnline(id))));
            else
                Send(sock, Packet.Result(PacketType.MemberSelect, false, "'" + id + "' 회원이 존재하지 않습니다."));
        }

        //[Request] MemberSelectAll\a검색어  (아이디 또는 이름에 포함)
        private void MemberSelectAll(Socket sock, string[] f)
        {
            if (GetLoginId(sock) == null) return;
            string keyword = f.Length > 0 ? Validator.Clean(f[0]) : "";

            List<Member> list;
            lock (dataLock)
            {
                list = members.Values
                    .Where(m => keyword == "" || m.Id.Contains(keyword) || m.Name.Contains(keyword))
                    .OrderBy(m => m.Id)
                    .ToList();
            }
            Send(sock, Packet.MemberList(list, IsOnline));
        }

        //[Request] MemberUpdate\a아이디\b새비밀번호\b이름\b전화번호\b나이
        private void MemberUpdate(Socket sock, string[] f)
        {
            string me = GetLoginId(sock);
            string id = Validator.Clean(f[0]), newPw = f[1], name = Validator.Clean(f[2]), phone = Validator.Clean(f[3]);

            if (me == null) { Send(sock, Packet.Result(PacketType.MemberUpdate, false, "로그인이 필요합니다.")); return; }
            if (me != id && !IsAdmin(me)) { Send(sock, Packet.Result(PacketType.MemberUpdate, false, "본인 정보만 수정할 수 있습니다.")); return; }

            int age = 0;
            string err = Validator.Name(name) ?? Validator.Phone(phone) ?? Validator.Age(f[4], out age)
                      ?? (newPw.Length > 0 ? Validator.Password(newPw) : null);
            if (err != null) { Send(sock, Packet.Result(PacketType.MemberUpdate, false, err)); return; }

            lock (dataLock)
            {
                Member m;
                if (!members.TryGetValue(id, out m))
                {
                    Send(sock, Packet.Result(PacketType.MemberUpdate, false, "존재하지 않는 회원입니다."));
                    return;
                }
                m.Name = name;
                m.Phone = phone;
                m.Age = age;
                if (newPw.Length > 0) m.ChangePassword(newPw);
            }
            SaveMembers();
            Log(LogType.Member, string.Format("정보 수정 : {0} (요청 {1}){2}", id, me, newPw.Length > 0 ? " +비밀번호" : ""));
            Send(sock, Packet.Result(PacketType.MemberUpdate, true, "회원 정보가 수정되었습니다."));
        }

        //[Request] MemberDelete\a아이디
        private void MemberDelete(Socket sock, string[] f)
        {
            string me = GetLoginId(sock);
            string id = Validator.Clean(f[0]);

            if (me == null) { Send(sock, Packet.Result(PacketType.MemberDelete, false, "로그인이 필요합니다.")); return; }
            if (me != id && !IsAdmin(me)) { Send(sock, Packet.Result(PacketType.MemberDelete, false, "본인만 탈퇴할 수 있습니다.")); return; }
            if (id == "admin") { Send(sock, Packet.Result(PacketType.MemberDelete, false, "기본 관리자 계정은 삭제할 수 없습니다.")); return; }

            string result = DeleteMember(id, me);
            Send(sock, Packet.Result(PacketType.MemberDelete, result == null, result ?? "삭제되었습니다.", id));
            if (result == null && me == id)
                Logout(sock, "회원 탈퇴");
        }

        // 성공 : null, 실패 : 오류 메시지
        private string DeleteMember(string id, string by)
        {
            lock (dataLock)
            {
                if (!members.Remove(id)) return "존재하지 않는 회원입니다.";
            }
            SaveMembers();
            Log(LogType.Member, "회원 삭제 : " + id + " (요청 " + by + ")");

            // 다른 사람이 삭제했고 그 회원이 접속 중이면 강제 퇴장
            if (by != id)
            {
                Socket target = FindSocket(id);
                if (target != null)
                {
                    Send(target, Packet.Notice("Warn", "계정이 삭제되어 연결을 종료합니다."));
                    server.Kick(target);
                }
            }
            return null;
        }
        #endregion

        #region 서버 콘솔 명령 (ConsoleUI 에서 호출)
        public void PrintStatus()
        {
            TimeSpan up = DateTime.Now - startTime;
            ConsoleUI.Print(string.Format("접속 {0}명 / 로그인 {1}명 / 회원 {2}명 / 채팅 {3}건 / 가동 {4:hh\\:mm\\:ss}",
                server.ClientCount, LoginSockets().Count, members.Count, chatCount, up), ConsoleColor.Yellow);
        }

        public void PrintUsers()
        {
            List<string> ids;
            lock (dataLock) ids = logins.Values.OrderBy(x => x).ToList();
            ConsoleUI.Print("접속자 (" + ids.Count + "명) : " + (ids.Count == 0 ? "-" : string.Join(", ", ids)), ConsoleColor.Yellow);
        }

        public void PrintMembers(string keyword)
        {
            List<Member> list;
            lock (dataLock) list = members.Values.Where(m => keyword == "" || m.Id.Contains(keyword) || m.Name.Contains(keyword)).OrderBy(m => m.Id).ToList();
            ConsoleUI.Print("-------- 회원 목록 (" + list.Count + "명) --------", ConsoleColor.Yellow);
            foreach (Member m in list)
                ConsoleUI.Print((IsOnline(m.Id) ? "● " : "  ") + m.ToString(), ConsoleColor.Gray);
        }

        public void Notice(string msg)
        {
            server.SendAll(Packet.Notice("Admin", msg), LoginSockets());
            Log(LogType.System, "[공지] " + msg);
        }

        public void Kick(string id)
        {
            Socket s = FindSocket(id);
            if (s == null) { ConsoleUI.Print("접속 중이 아닌 아이디입니다.", ConsoleColor.Red); return; }
            Send(s, Packet.Notice("Warn", "서버 관리자에 의해 강제 퇴장되었습니다."));
            server.Kick(s);
            Log(LogType.System, "[강퇴] " + id);
        }

        public void Delete(string id)
        {
            if (id == "admin") { ConsoleUI.Print("기본 관리자는 삭제할 수 없습니다.", ConsoleColor.Red); return; }
            string err = DeleteMember(id, "서버");
            if (err != null) ConsoleUI.Print(err, ConsoleColor.Red);
        }

        public void Save()
        {
            SaveMembers();
            ConsoleUI.Print("회원 데이터를 저장했습니다.", ConsoleColor.Yellow);
        }
        #endregion
    }
}
