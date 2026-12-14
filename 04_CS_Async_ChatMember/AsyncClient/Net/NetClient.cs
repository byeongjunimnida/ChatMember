//NetClient.cs - async/await 기반 TCP 클라이언트
//  - CallAsync : 요청에 번호(Seq)를 붙여 보내고 같은 번호의 응답을 await 로 받는다 (타임아웃 포함)
//  - 서버가 먼저 보내는 패킷(채팅, 공지, 쪽지 알림 등)은 Received 이벤트로 UI 스레드에 전달
//  - 하트비트(PING) 를 주기적으로 보내고 응답이 없으면 연결 끊김으로 처리
using System;
using System.Collections.Concurrent;
using System.IO;
using System.Net.Sockets;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using ChatMember.Common;

namespace ChatMember.Client.Net
{
    // 서버가 처리 실패(Result.Ok=false)를 돌려준 경우
    public class ServerException : Exception
    {
        public ServerException(string msg) : base(msg) { }
    }

    public class NetClient
    {
        private const int RequestTimeoutMs = 7000;

        private readonly ConcurrentQueue<Action> queue = new ConcurrentQueue<Action>();
        private volatile Control owner;
        private readonly ConcurrentDictionary<int, TaskCompletionSource<Envelope>> pending = new ConcurrentDictionary<int, TaskCompletionSource<Envelope>>();
        private PacketStream stream;
        private CancellationTokenSource cts;
        private int seq;
        private int closed = 1;
        private bool closedByUser;
        private long lastRecvTicks;

        public event Action<Envelope> Received;
        public event Action<string, bool> Disconnected;    // (사유, 사용자가 직접 끊었는지)

        public string Host { get; private set; }
        public int Port { get; private set; }
        public bool IsConnected { get { return closed == 0; } }
        public int LastPingMs { get; private set; }

        // 이벤트를 전달할 UI 컨트롤 지정.
        // 로그인 화면 -> 메인 화면으로 바뀌는 사이에 도착한 패킷(접속자 목록 등)은
        // 큐에 보관했다가 새 화면이 지정되면 전달한다.
        public void SetOwner(Control owner)
        {
            this.owner = owner;
            Pump();
        }

        private void Post(Action a)
        {
            queue.Enqueue(a);
            Pump();
        }

        private void Pump()
        {
            Control c = owner;
            if (c == null || c.IsDisposed || !c.IsHandleCreated) return;
            try { c.BeginInvoke((Action)Drain); }
            catch (InvalidOperationException) { }      // 창이 닫히는 중
        }

        private void Drain()
        {
            Action a;
            while (queue.TryDequeue(out a)) a();
        }

        #region 연결 / 종료
        public async Task ConnectAsync(string host, int port, int timeoutMs = 3000)
        {
            if (IsConnected) Close();

            TcpClient tcp = new TcpClient();
            Task connect = tcp.ConnectAsync(host, port);
            if (await Task.WhenAny(connect, Task.Delay(timeoutMs)) != connect)
            {
                tcp.Close();
                throw new TimeoutException(string.Format("서버({0}:{1}) 연결 시간이 초과되었습니다.", host, port));
            }
            try
            {
                await connect;      // 연결 실패 시 SocketException
            }
            catch
            {
                tcp.Close();
                throw;
            }

            Host = host;
            Port = port;
            stream = new PacketStream(tcp);
            cts = new CancellationTokenSource();
            closedByUser = false;
            Interlocked.Exchange(ref lastRecvTicks, DateTime.Now.Ticks);
            Interlocked.Exchange(ref closed, 0);

            Task recv = Task.Run(() => ReceiveLoopAsync(stream, cts.Token));
            Task beat = Task.Run(() => HeartbeatLoopAsync(stream, cts.Token));
        }

        // 사용자 요청에 의한 종료 (재접속하지 않음)
        public void Close()
        {
            closedByUser = true;
            if (stream != null) OnClosed(stream, "연결을 종료했습니다.");
        }

        private void OnClosed(PacketStream ps, string reason)
        {
            if (ps != stream) return;                          // 이미 교체된 이전 연결
            if (Interlocked.Exchange(ref closed, 1) == 1) return;
            cts.Cancel();
            stream.Dispose();

            // 응답을 기다리던 요청은 모두 실패 처리
            foreach (var key in pending.Keys)
            {
                TaskCompletionSource<Envelope> tcs;
                if (pending.TryRemove(key, out tcs))
                    tcs.TrySetException(new IOException("서버와의 연결이 끊어졌습니다."));
            }

            bool byUser = closedByUser;
            Post(() => { var h = Disconnected; if (h != null) h(reason, byUser); });
        }
        #endregion

        #region 수신 / 하트비트
        private async Task ReceiveLoopAsync(PacketStream ps, CancellationToken token)
        {
            string reason = "서버가 연결을 종료했습니다.";
            try
            {
                while (true)
                {
                    Envelope env;
                    try
                    {
                        env = await ps.ReadAsync(token).ConfigureAwait(false);
                    }
                    catch (FormatException) { continue; }   // 해석 불가 패킷은 무시
                    if (env == null) break;

                    Interlocked.Exchange(ref lastRecvTicks, DateTime.Now.Ticks);

                    TaskCompletionSource<Envelope> tcs;
                    if (env.Seq != 0 && pending.TryRemove(env.Seq, out tcs))
                        tcs.TrySetResult(env);
                    else if (env.Type != PacketType.Pong)
                        Post(() => { var h = Received; if (h != null) h(env); });
                }
            }
            catch (OperationCanceledException) { reason = "연결을 종료했습니다."; }
            catch (ObjectDisposedException) { reason = "연결을 종료했습니다."; }
            catch (IOException ex)
            {
                SocketException se = ex.InnerException as SocketException;
                reason = se != null && se.SocketErrorCode == SocketError.ConnectionReset
                    ? "서버와의 연결이 비정상적으로 끊어졌습니다."
                    : "네트워크 오류 : " + ex.Message;
            }
            catch (InvalidDataException ex) { reason = "프로토콜 오류 : " + ex.Message; }
            catch (Exception ex) { reason = "수신 오류 : " + ex.Message; }
            finally
            {
                OnClosed(ps, reason);
            }
        }

        private async Task HeartbeatLoopAsync(PacketStream ps, CancellationToken token)
        {
            try
            {
                while (!token.IsCancellationRequested)
                {
                    await Task.Delay(Protocol.HeartbeatSec * 1000, token).ConfigureAwait(false);

                    TimeSpan silent = DateTime.Now - new DateTime(Interlocked.Read(ref lastRecvTicks));
                    if (silent.TotalSeconds > Protocol.HeartbeatSec * 3)
                    {
                        OnClosed(ps, "서버 응답이 없습니다. (하트비트 시간 초과)");
                        return;
                    }

                    DateTime start = DateTime.Now;
                    try
                    {
                        await CallAsync<ResultDto, ResultDto>(PacketType.Ping, new ResultDto()).ConfigureAwait(false);
                        LastPingMs = (int)(DateTime.Now - start).TotalMilliseconds;
                    }
                    catch (TimeoutException) { }        // 다음 주기에 다시 검사
                }
            }
            catch (OperationCanceledException) { }
            catch (Exception) { }
        }
        #endregion

        #region 송신
        // 응답이 필요 없는 패킷 전송
        public async Task SendAsync<T>(PacketType type, T body)
        {
            if (!IsConnected) throw new InvalidOperationException("서버에 연결되어 있지 않습니다.");
            try
            {
                await stream.WriteAsync(type, body).ConfigureAwait(false);
            }
            catch (Exception ex)
            {
                OnClosed(stream, "전송 실패 : " + ex.Message);
                throw new IOException("메시지를 전송하지 못했습니다.", ex);
            }
        }

        // 요청을 보내고 응답을 기다린다.
        // 서버가 Result(Ok=false) 로 응답하면 TRes 가 ResultDto 가 아닌 경우 ServerException 발생
        //[공부 메모] 3번 버전에서는 응답이 오면 타입만 보고 switch 로 처리해서
        //  "어느 요청에 대한 응답인지" 알 수가 없었다. (같은 요청을 연속으로 보내면 구분 불가)
        //  1. 요청마다 Seq 번호를 붙이고 pending 에 TaskCompletionSource 저장
        //  2. 수신 루프에서 같은 Seq 의 응답이 오면 SetResult
        //  3. 호출한 쪽은 await 로 응답을 바로 받는다 -> 코드가 위에서 아래로 읽힘
        public async Task<TRes> CallAsync<TReq, TRes>(PacketType type, TReq body, int timeoutMs = RequestTimeoutMs)
        {
            if (!IsConnected) throw new InvalidOperationException("서버에 연결되어 있지 않습니다.");

            int id = Interlocked.Increment(ref seq);
            var tcs = new TaskCompletionSource<Envelope>(TaskCreationOptions.RunContinuationsAsynchronously);
            pending[id] = tcs;

            try
            {
                await stream.WriteAsync(type, body, id).ConfigureAwait(false);
            }
            catch (Exception ex)
            {
                pending.TryRemove(id, out tcs);
                OnClosed(stream, "전송 실패 : " + ex.Message);
                throw new IOException("요청을 전송하지 못했습니다.", ex);
            }

            Task done = await Task.WhenAny(tcs.Task, Task.Delay(timeoutMs)).ConfigureAwait(false);
            if (done != tcs.Task)
            {
                pending.TryRemove(id, out tcs);
                throw new TimeoutException("서버 응답 시간이 초과되었습니다.");
            }

            Envelope env = await tcs.Task.ConfigureAwait(false);
            if (env.Type == PacketType.Result && typeof(TRes) != typeof(ResultDto))
                throw new ServerException(env.Body<ResultDto>().Message);
            return env.Body<TRes>();
        }
        #endregion
    }
}
