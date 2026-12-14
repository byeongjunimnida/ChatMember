//Session.cs - 접속한 클라이언트 1개의 상태
using System;
using System.Threading;
using System.Threading.Tasks;
using ChatMember.Common;
using ChatMember.Server.Data;

namespace ChatMember.Server.Core
{
    public class Session
    {
        private static int lastId;

        public int SessionId { get; private set; }
        public string Address { get; private set; }
        public PacketStream Stream { get; private set; }
        public DateTime ConnectedAt { get; private set; }
        public CancellationTokenSource Cts { get; private set; }

        // 로그인 전이면 null
        public Member Member { get; set; }
        public bool IsLoggedIn { get { return Member != null; } }
        public bool IsAdmin { get { return Member != null && Member.Grade == Grade.Admin; } }
        public string UserId { get { return Member == null ? null : Member.Id; } }

        // 마지막 수신 시각 (Environment.TickCount64 대체용으로 DateTime 사용)
        private long lastRecvTicks;
        public DateTime LastRecv
        {
            get { return new DateTime(Interlocked.Read(ref lastRecvTicks)); }
            set { Interlocked.Exchange(ref lastRecvTicks, value.Ticks); }
        }

        // 도배 방지
        public DateTime LastChat { get; set; }
        public int FloodWarnings { get; set; }

        public long RecvCount;
        public long SendCount;

        public Session(PacketStream stream, string address)
        {
            SessionId = Interlocked.Increment(ref lastId);
            Stream = stream;
            Address = address;
            ConnectedAt = DateTime.Now;
            LastRecv = DateTime.Now;
            Cts = new CancellationTokenSource();
        }

        public string Display
        {
            get { return IsLoggedIn ? string.Format("{0}({1})", Member.Name, Member.Id) : string.Format("#{0} {1}", SessionId, Address); }
        }

        // 전송 실패는 로그만 남기고 연결 종료는 수신 루프에 맡긴다.
        public async Task<bool> SendAsync<T>(PacketType type, T body, int seq = 0)
        {
            try
            {
                await Stream.WriteAsync(type, body, seq).ConfigureAwait(false);
                Interlocked.Increment(ref SendCount);
                return true;
            }
            catch (Exception)
            {
                Close();
                return false;
            }
        }

        public Task<bool> ResultAsync(PacketType req, bool ok, string msg, int seq = 0)
        {
            return SendAsync(PacketType.Result, new ResultDto { ReqType = req, Ok = ok, Message = msg }, seq);
        }

        public void Close()
        {
            try { Cts.Cancel(); } catch (ObjectDisposedException) { }
            Stream.Dispose();
        }
    }
}
