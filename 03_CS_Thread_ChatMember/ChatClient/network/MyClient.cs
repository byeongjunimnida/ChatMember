//MyClient.cs - TCP 클라이언트
/*
 1) Connect : BeginConnect + 타임아웃 (서버가 꺼져 있으면 오래 기다리지 않도록)
 2) 수신 스레드 : [길이 4byte][UTF-8 문자열] 단위로 받아서 RecvMessage 대리자 호출
 3) 끊김 감지 : 수신 스레드가 끝나면 CloseMessage 대리자 호출
 ※ 대리자는 수신 스레드에서 호출되므로 UI 는 BeginInvoke 로 갱신해야 한다.
*/
using System;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;

namespace wb44.network
{
    delegate void RecvCallBack(string msg);
    delegate void CloseCallBack(string reason, bool byUser);

    class MyClient
    {
        public RecvCallBack RecvMessage { get; set; }
        public CloseCallBack CloseMessage { get; set; }
        public string LastError { get; private set; } = "";
        public bool IsConnected { get { return sock != null && sock.Connected; } }

        private Socket sock = null;
        private Thread recvThread = null;
        private volatile bool userClose = false;
        private readonly object sendLock = new object();

        public bool Connect(string ip, int port, int timeoutMs = 3000)
        {
            IPAddress addr;
            if (!IPAddress.TryParse(ip, out addr))
            {
                LastError = "IP 주소 형식이 올바르지 않습니다.";
                return false;
            }

            Socket s = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
            try
            {
                IAsyncResult ar = s.BeginConnect(new IPEndPoint(addr, port), null, null);
                if (!ar.AsyncWaitHandle.WaitOne(timeoutMs))
                {
                    s.Close();
                    LastError = "연결 시간 초과 (" + timeoutMs / 1000 + "초). 서버가 실행 중인지 확인하세요.";
                    return false;
                }
                s.EndConnect(ar);
            }
            catch (SocketException ex)
            {
                s.Close();
                LastError = "서버에 연결할 수 없습니다.\n" + ex.Message + " (코드 " + ex.ErrorCode + ")";
                return false;
            }
            catch (ObjectDisposedException)
            {
                LastError = "연결이 취소되었습니다.";
                return false;
            }

            sock = s;
            userClose = false;
            recvThread = new Thread(RecvThread) { IsBackground = true };
            recvThread.Start();
            return true;
        }

        public void Close()
        {
            if (sock == null) return;
            userClose = true;
            try { sock.Shutdown(SocketShutdown.Both); } catch { }
            try { sock.Close(); } catch { }
            sock = null;
        }

        public bool Send(string msg)
        {
            Socket s = sock;
            if (s == null)
            {
                LastError = "서버에 연결되어 있지 않습니다.";
                return false;
            }
            try
            {
                byte[] data = Encoding.UTF8.GetBytes(msg);
                byte[] packet = new byte[4 + data.Length];
                BitConverter.GetBytes(data.Length).CopyTo(packet, 0);
                data.CopyTo(packet, 4);
                lock (sendLock) s.Send(packet);
                return true;
            }
            catch (SocketException ex)
            {
                LastError = "전송 실패 : " + ex.Message;
                return false;
            }
            catch (ObjectDisposedException)
            {
                LastError = "연결이 종료되었습니다.";
                return false;
            }
        }

        private void RecvThread()
        {
            Socket s = sock;
            string reason = "서버가 연결을 종료했습니다.";
            try
            {
                byte[] sizeBuf = new byte[4];
                while (true)
                {
                    if (!ReceiveAll(s, sizeBuf, 4)) break;
                    int size = BitConverter.ToInt32(sizeBuf, 0);
                    if (size <= 0 || size > 1024 * 1024)
                    {
                        reason = "서버로부터 잘못된 데이터를 받았습니다.";
                        break;
                    }
                    byte[] data = new byte[size];
                    if (!ReceiveAll(s, data, size)) break;

                    RecvMessage?.Invoke(Encoding.UTF8.GetString(data));
                }
            }
            catch (SocketException ex)
            {
                reason = "네트워크 오류 : " + ex.Message;
            }
            catch (ObjectDisposedException)
            {
                reason = "연결 종료";
            }

            if (!userClose) Close();
            CloseMessage?.Invoke(reason, userClose);
        }

        private static bool ReceiveAll(Socket s, byte[] buf, int size)
        {
            int total = 0;
            while (total < size)
            {
                int n = s.Receive(buf, total, size - total, SocketFlags.None);
                if (n == 0) return false;
                total += n;
            }
            return true;
        }
    }
}
