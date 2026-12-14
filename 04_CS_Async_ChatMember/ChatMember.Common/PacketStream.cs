//PacketStream.cs - NetworkStream 위에 [길이 4byte + JSON] 프레이밍을 비동기로 구현
using System;
using System.IO;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace ChatMember.Common
{
    public class PacketStream : IDisposable
    {
        private readonly TcpClient client;
        private readonly NetworkStream stream;
        private readonly SemaphoreSlim writeLock = new SemaphoreSlim(1, 1);   // 여러 Task 가 동시에 Write 하지 않도록
        private int disposed;

        public PacketStream(TcpClient client)
        {
            this.client = client;
            this.client.NoDelay = true;
            this.stream = client.GetStream();
        }

        public bool Connected { get { return disposed == 0 && client.Connected; } }

        // 정해진 크기만큼 모두 받을 때까지 읽는다. (recvn 과 같은 역할)
        //[공부 메모] async 로 바꿔도 TCP 는 그대로라서 ReadAsync 도 요청한 만큼 안 올 수 있다.
        //  ConfigureAwait(false) : 라이브러리 코드라 UI 스레드로 돌아올 필요가 없음 (교착 방지)
        private async Task<bool> ReadExactAsync(byte[] buf, int size, CancellationToken token)
        {
            int total = 0;
            while (total < size)
            {
                int n = await stream.ReadAsync(buf, total, size - total, token).ConfigureAwait(false);
                if (n == 0) return false;       // 상대방이 정상 종료
                total += n;
            }
            return true;
        }

        // 패킷 1개 수신. 연결이 정상 종료되면 null.
        public async Task<Envelope> ReadAsync(CancellationToken token)
        {
            byte[] head = new byte[4];
            if (!await ReadExactAsync(head, 4, token).ConfigureAwait(false))
                return null;

            int size = BitConverter.ToInt32(head, 0);
            if (size <= 0 || size > Protocol.MaxPacketSize)
                throw new InvalidDataException("잘못된 패킷 크기 : " + size);

            byte[] body = new byte[size];
            if (!await ReadExactAsync(body, size, token).ConfigureAwait(false))
                return null;

            return Json.Deserialize<Envelope>(Encoding.UTF8.GetString(body));
        }

        public async Task WriteAsync(Envelope env)
        {
            byte[] body = Encoding.UTF8.GetBytes(Json.Serialize(env));
            if (body.Length > Protocol.MaxPacketSize)
                throw new InvalidDataException("패킷이 너무 큽니다.");

            byte[] packet = new byte[4 + body.Length];
            Buffer.BlockCopy(BitConverter.GetBytes(body.Length), 0, packet, 0, 4);
            Buffer.BlockCopy(body, 0, packet, 4, body.Length);

            await writeLock.WaitAsync().ConfigureAwait(false);
            try
            {
                await stream.WriteAsync(packet, 0, packet.Length).ConfigureAwait(false);
            }
            finally
            {
                writeLock.Release();
            }
        }

        public Task WriteAsync<T>(PacketType type, T body, int seq = 0)
        {
            return WriteAsync(Json.Wrap(type, body, seq));
        }

        public void Dispose()
        {
            if (Interlocked.Exchange(ref disposed, 1) == 1) return;
            try { client.Client.Shutdown(SocketShutdown.Both); } catch { }
            try { stream.Dispose(); } catch { }
            try { client.Close(); } catch { }
        }
    }
}
