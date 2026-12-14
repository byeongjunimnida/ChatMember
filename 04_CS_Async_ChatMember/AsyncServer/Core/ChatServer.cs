//ChatServer.cs - async/await 기반 TCP 서버
//  - TcpListener.AcceptTcpClientAsync 로 접속을 받고 세션마다 수신 Task 하나를 돌린다.
//  - 스레드를 직접 만들지 않고 ThreadPool + await 로 동작
//  - UI 와는 이벤트로만 통신 (UI 스레드 전환은 폼에서 처리)
using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using System.Threading.Tasks;
using ChatMember.Common;
using ChatMember.Server.Data;

namespace ChatMember.Server.Core
{
    public enum LogLevel { Info, Warn, Error, Chat, Admin }

    public partial class ChatServer
    {
        private TcpListener listener;
        private CancellationTokenSource serverCts;
        private Timer timeoutTimer;
        private readonly ConcurrentDictionary<int, Session> sessions = new ConcurrentDictionary<int, Session>();

        public MemberRepository Members { get; private set; }
        public MemoRepository Memos { get; private set; }

        public bool IsRunning { get; private set; }
        public int Port { get; private set; }
        public DateTime StartTime { get; private set; }

        // 통계
        public long TotalConnections;
        public long TotalChats;
        public long TotalPackets;

        // UI 통지용 이벤트
        public event Action<LogLevel, string> Log;
        public event Action SessionsChanged;
        public event Action MembersChanged;

        public ChatServer()
        {
            Members = new MemberRepository();
            Memos = new MemoRepository();
        }

        #region 로그 / 통지
        internal void WriteLog(LogLevel level, string fmt, params object[] args)
        {
            string msg = args.Length == 0 ? fmt : string.Format(fmt, args);
            Action<LogLevel, string> h = Log;
            if (h != null) h(level, msg);
        }

        internal void NotifySessions()
        {
            Action h = SessionsChanged;
            if (h != null) h();
        }

        internal void NotifyMembers()
        {
            Action h = MembersChanged;
            if (h != null) h();
        }
        #endregion

        #region 시작 / 종료
        public void LoadData()
        {
            Members.Load();
            Memos.Load();
            WriteLog(LogLevel.Info, "데이터 로드 완료 : 회원 {0}명 ({1})", Members.Count, XmlStore.DataDir);
        }

        public void Start(int port)
        {
            if (IsRunning) return;

            listener = new TcpListener(IPAddress.Any, port);
            listener.Server.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
            listener.Start(100);    // 포트 사용 중이면 SocketException -> 폼에서 처리

            Port = port;
            StartTime = DateTime.Now;
            IsRunning = true;
            serverCts = new CancellationTokenSource();
            timeoutTimer = new Timer(CheckTimeout, null, 5000, 5000);

            WriteLog(LogLevel.Info, "서버 시작 - 포트 {0}", port);
            Task.Run(() => AcceptLoopAsync(serverCts.Token));
        }

        public void Stop()
        {
            if (!IsRunning) return;
            IsRunning = false;

            serverCts.Cancel();
            timeoutTimer.Dispose();
            try { listener.Stop(); } catch { }

            foreach (Session s in sessions.Values)
                s.Close();
            sessions.Clear();

            WriteLog(LogLevel.Info, "서버 중지");
            NotifySessions();
        }

        private async Task AcceptLoopAsync(CancellationToken token)
        {
            while (!token.IsCancellationRequested)
            {
                TcpClient client;
                try
                {
                    client = await listener.AcceptTcpClientAsync().ConfigureAwait(false);
                }
                catch (ObjectDisposedException) { break; }       // listener.Stop()
                catch (SocketException ex)
                {
                    if (token.IsCancellationRequested) break;
                    WriteLog(LogLevel.Error, "Accept 오류 : {0}", ex.Message);
                    continue;
                }

                Session s = new Session(new PacketStream(client), client.Client.RemoteEndPoint.ToString());
                sessions[s.SessionId] = s;
                Interlocked.Increment(ref TotalConnections);
                WriteLog(LogLevel.Info, "접속 : #{0} {1}", s.SessionId, s.Address);
                NotifySessions();

                // 세션별 수신 루프 - 기다리지 않고 바로 다음 접속을 받는다
                Task t = RunSessionAsync(s);
            }
        }

        private async Task RunSessionAsync(Session s)
        {
            string reason = "연결 종료";
            try
            {
                while (true)
                {
                    Envelope env;
                    try
                    {
                        env = await s.Stream.ReadAsync(s.Cts.Token).ConfigureAwait(false);
                    }
                    catch (FormatException ex)
                    {
                        // 프레임 길이는 정상이었으므로 다음 패킷은 계속 읽을 수 있다
                        WriteLog(LogLevel.Warn, "{0} : 해석 불가 패킷 무시 ({1})", s.Display, ex.Message);
                        continue;
                    }
                    if (env == null) break;

                    s.LastRecv = DateTime.Now;
                    Interlocked.Increment(ref s.RecvCount);
                    Interlocked.Increment(ref TotalPackets);

                    try
                    {
                        await HandleAsync(s, env).ConfigureAwait(false);
                    }
                    catch (FormatException ex)
                    {
                        WriteLog(LogLevel.Warn, "{0} : 잘못된 요청 본문 {1} ({2})", s.Display, env.Type, ex.Message);
                        await s.ResultAsync(env.Type, false, "요청 형식이 올바르지 않습니다.", env.Seq).ConfigureAwait(false);
                    }
                }
            }
            catch (OperationCanceledException) { reason = "서버에 의해 종료"; }
            catch (InvalidDataException ex) { reason = "프로토콜 오류 - " + ex.Message; }
            catch (IOException ex) { reason = ex.InnerException is SocketException ? "비정상 종료 (" + ((SocketException)ex.InnerException).SocketErrorCode + ")" : "비정상 종료"; }
            catch (ObjectDisposedException) { reason = "연결 닫힘"; }
            catch (Exception ex) { reason = "예외 - " + ex.Message; WriteLog(LogLevel.Error, ex.ToString()); }
            finally
            {
                await DisconnectedAsync(s, reason).ConfigureAwait(false);
            }
        }

        private async Task DisconnectedAsync(Session s, string reason)
        {
            Session removed;
            if (!sessions.TryRemove(s.SessionId, out removed)) return;
            s.Close();

            WriteLog(LogLevel.Info, "접속 해제 : {0} - {1}", s.Display, reason);
            if (s.IsLoggedIn && IsRunning)
            {
                Member m = s.Member;
                s.Member = null;
                await BroadcastSystemAsync(string.Format("{0}님이 퇴장하셨습니다.", m.Name)).ConfigureAwait(false);
                await BroadcastUserListAsync().ConfigureAwait(false);
            }
            NotifySessions();
            NotifyMembers();
        }

        // 하트비트 타임아웃 검사 (Timer 콜백)
        private void CheckTimeout(object state)
        {
            DateTime limit = DateTime.Now.AddSeconds(-Protocol.SessionTimeoutSec);
            foreach (Session s in sessions.Values.Where(x => x.LastRecv < limit).ToList())
            {
                WriteLog(LogLevel.Warn, "{0} : {1}초간 응답 없음 -> 연결 종료", s.Display, Protocol.SessionTimeoutSec);
                s.Close();
            }
        }
        #endregion

        #region 조회 / 전송 도우미
        public List<Session> GetSessions()
        {
            return sessions.Values.OrderBy(s => s.SessionId).ToList();
        }

        public Session FindOnline(string id)
        {
            return sessions.Values.FirstOrDefault(s => s.UserId == id);
        }

        public bool IsOnline(string id)
        {
            return FindOnline(id) != null;
        }

        public int OnlineCount
        {
            get { return sessions.Values.Count(s => s.IsLoggedIn); }
        }

        internal Task BroadcastAsync<T>(PacketType type, T body, Session except = null)
        {
            List<Task> tasks = new List<Task>();
            foreach (Session s in sessions.Values)
                if (s.IsLoggedIn && s != except)
                    tasks.Add(s.SendAsync(type, body));
            return Task.WhenAll(tasks);
        }

        internal Task BroadcastSystemAsync(string text)
        {
            return BroadcastAsync(PacketType.System, new ChatDto { Text = text, Time = DateTime.Now.ToString("HH:mm:ss") });
        }

        internal Task BroadcastUserListAsync()
        {
            UserListDto list = new UserListDto
            {
                Users = sessions.Values.Where(s => s.IsLoggedIn)
                                       .Select(s => s.Member.ToDto(true, true))
                                       .OrderByDescending(u => u.Grade).ThenBy(u => u.Name)
                                       .ToList()
            };
            return BroadcastAsync(PacketType.UserList, list);
        }
        #endregion

        #region 관리자 기능 (서버 화면에서 호출)
        public async Task NoticeAsync(string text)
        {
            text = Validator.Clean(text);
            if (text.Length == 0) return;
            await BroadcastAsync(PacketType.Notice, new ChatDto { From = "server", FromName = "공지", Text = text, Time = DateTime.Now.ToString("HH:mm:ss") }).ConfigureAwait(false);
            WriteLog(LogLevel.Admin, "공지 : {0}", text);
        }

        public async Task KickAsync(int sessionId, string reason)
        {
            Session s;
            if (!sessions.TryGetValue(sessionId, out s)) return;
            await s.SendAsync(PacketType.Kicked, ResultDto.Fail(PacketType.Kicked, reason)).ConfigureAwait(false);
            WriteLog(LogLevel.Admin, "강제 퇴장 : {0} ({1})", s.Display, reason);
            await Task.Delay(200).ConfigureAwait(false);    // 알림이 도착할 시간
            s.Close();
        }

        public async Task<string> AdminUpdateAsync(string id, string name, string email, string phone, int birth, Grade grade, string newPw)
        {
            string err = Validator.Name(name) ?? Validator.Email(email) ?? Validator.Phone(phone) ?? Validator.BirthYear(birth);
            if (err == null && !string.IsNullOrEmpty(newPw)) err = Validator.Password(newPw, id);
            if (err == null && Members.EmailInUse(email, id)) err = "이미 사용 중인 이메일입니다.";
            if (err != null) return err;
            if (id == "admin" && grade != Grade.Admin) return "기본 관리자 계정의 등급은 변경할 수 없습니다.";

            bool ok = Members.Update(id, m =>
            {
                m.Name = name.Trim(); m.Email = email; m.Phone = phone; m.BirthYear = birth; m.Grade = grade;
                if (!string.IsNullOrEmpty(newPw)) m.SetPassword(newPw);
                m.LockUntil = null; m.FailCount = 0;
            });
            if (!ok) return "존재하지 않는 회원입니다.";

            WriteLog(LogLevel.Admin, "회원 정보 수정 : {0}", id);
            NotifyMembers();
            if (IsOnline(id)) await BroadcastUserListAsync().ConfigureAwait(false);
            return null;
        }

        public async Task<string> AdminDeleteAsync(string id)
        {
            if (id == "admin") return "기본 관리자 계정은 삭제할 수 없습니다.";
            Session s = FindOnline(id);
            if (s != null)
            {
                await s.SendAsync(PacketType.Kicked, ResultDto.Fail(PacketType.Kicked, "관리자에 의해 계정이 삭제되었습니다.")).ConfigureAwait(false);
                s.Close();
            }
            if (!Members.Remove(id)) return "존재하지 않는 회원입니다.";
            Memos.RemoveUser(id);
            WriteLog(LogLevel.Admin, "회원 삭제 : {0}", id);
            NotifyMembers();
            return null;
        }

        public string AdminAdd(string id, string pw, string name, string email, string phone, int birth, Grade grade)
        {
            string err = Validator.Id(id) ?? Validator.Password(pw, id) ?? Validator.Name(name)
                      ?? Validator.Email(email) ?? Validator.Phone(phone) ?? Validator.BirthYear(birth);
            if (err != null) return err;
            if (Members.EmailInUse(email, null)) return "이미 사용 중인 이메일입니다.";

            Member m = new Member { Id = id, Name = name.Trim(), Email = email, Phone = phone, BirthYear = birth, Grade = grade, JoinDate = DateTime.Now };
            m.SetPassword(pw);
            if (!Members.Add(m)) return "이미 존재하는 아이디입니다.";
            WriteLog(LogLevel.Admin, "회원 추가 : {0}", id);
            NotifyMembers();
            return null;
        }

        public void Unlock(string id)
        {
            if (Members.Update(id, m => { m.LockUntil = null; m.FailCount = 0; }))
            {
                WriteLog(LogLevel.Admin, "계정 잠금 해제 : {0}", id);
                NotifyMembers();
            }
        }
        #endregion
    }
}
