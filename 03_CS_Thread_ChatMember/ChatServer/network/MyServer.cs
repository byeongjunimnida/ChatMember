//MyServer.cs
/*
 1대 다 통신 구조
 1) 대기 스레드(ListenThread) : Accept -> 통신 소켓 저장 -> 작업 스레드 생성
 2) 작업 스레드(WorkThread)   : 수신 -> RecvMessage 대리자 호출
 3) 송수신 규칙 : [데이터 길이(4byte)] + [UTF-8 문자열]
 4) 연결 해제 시 소켓 정리 + LogMessage 대리자 호출
*/
using System;
using System.Collections.Generic;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using wb44.data;

namespace wb44.network
{
    delegate void NetworkCallBack(Socket sock, string msg);
    delegate void NetworkLogCallBack(LogType type, string ip, int port, string msg);
    delegate void NetworkCloseCallBack(Socket sock);

    class MyServer : IDisposable
    {
        #region delegate(대리자)
        public NetworkLogCallBack LogMessage { get; set; } = null;
        public NetworkCallBack RecvMessage { get; set; } = null;
        public NetworkCloseCallBack CloseMessage { get; set; } = null;
        #endregion

        private const int MAX_DATA_SIZE = 1024 * 1024;     // 1MB 초과 패킷은 비정상으로 간주

        private Socket server;                              //대기소켓
        private readonly List<Socket> clients = new List<Socket>(); //통신소켓
        private readonly object clientsLock = new object();
        private Thread listenThread = null;
        private volatile bool running = false;

        public bool IsRunning { get { return running; } }

        public int ClientCount
        {
            get { lock (clientsLock) return clients.Count; }
        }

        ~MyServer()
        {
            Dispose();
        }

        public void Start(int port)
        {
            server = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
            server.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
            server.Bind(new IPEndPoint(IPAddress.Any, port));     //포트 사용중이면 SocketException
            server.Listen(20);
            running = true;

            listenThread = new Thread(new ThreadStart(ListenThread));
            listenThread.IsBackground = true;
            listenThread.Start();
        }

        private void ListenThread()
        {
            while (running)
            {
                try
                {
                    Socket client = server.Accept();

                    IPEndPoint ip = (IPEndPoint)client.RemoteEndPoint;
                    LogMessage?.Invoke(LogType.Connect, ip.Address.ToString(), ip.Port, "접속");

                    lock (clientsLock) clients.Add(client);

                    //[공부 메모] 1013 회원관리서버 방식 : 접속자 1명당 스레드 1개
                    //  IsBackground = true 로 해야 메인이 끝날 때 같이 종료된다. (안 하면 프로세스가 안 꺼짐)
                    Thread tr = new Thread(new ParameterizedThreadStart(WorkThread));
                    tr.IsBackground = true;
                    tr.Start(client);
                }
                catch (SocketException)
                {
                    // Stop() 에서 대기 소켓을 닫으면 Accept 가 예외를 던지며 종료
                    break;
                }
                catch (ObjectDisposedException)
                {
                    break;
                }
            }
        }

        private void WorkThread(object obj)
        {
            Socket socket = obj as Socket;
            IPEndPoint ip = (IPEndPoint)socket.RemoteEndPoint;
            string reason = "정상 종료";
            try
            {
                while (true)
                {
                    string msg = RecvData(socket);
                    if (msg == null) break;          //상대방 종료
                    RecvMessage?.Invoke(socket, msg);
                }
            }
            catch (SocketException ex)
            {
                reason = "소켓 오류 : " + ex.Message;
            }
            catch (ObjectDisposedException)
            {
                reason = "강제 종료";
            }
            catch (InvalidOperationException ex)
            {
                reason = "프로토콜 오류 : " + ex.Message;
            }

            lock (clientsLock) clients.Remove(socket);
            CloseMessage?.Invoke(socket);
            LogMessage?.Invoke(LogType.DisConnect, ip.Address.ToString(), ip.Port, reason);
            try { socket.Close(); } catch { }
        }

        #region 송수신 : [길이 4byte][데이터]
        private string RecvData(Socket client)
        {
            byte[] sizeBuf = new byte[4];
            if (!ReceiveAll(client, sizeBuf, 4)) return null;

            int size = BitConverter.ToInt32(sizeBuf, 0);
            if (size <= 0 || size > MAX_DATA_SIZE)
                throw new InvalidOperationException("비정상 데이터 크기 " + size);

            byte[] data = new byte[size];
            if (!ReceiveAll(client, data, size)) return null;
            return Encoding.UTF8.GetString(data);
        }

        // size 만큼 모두 받을 때까지 반복 (TCP 는 데이터 경계가 없다)
        private bool ReceiveAll(Socket sock, byte[] buf, int size)
        {
            int total = 0;
            while (total < size)
            {
                int n = sock.Receive(buf, total, size - total, SocketFlags.None);
                if (n == 0) return false;
                total += n;
            }
            return true;
        }

        public bool SendData(Socket client, string msg)
        {
            try
            {
                byte[] data = Encoding.UTF8.GetBytes(msg);
                byte[] packet = new byte[4 + data.Length];
                BitConverter.GetBytes(data.Length).CopyTo(packet, 0);
                data.CopyTo(packet, 4);

                // 여러 스레드가 같은 소켓에 동시에 보내면 데이터가 섞이므로 소켓 단위로 잠근다.
                lock (client)
                {
                    client.Send(packet);
                }
                return true;
            }
            catch (Exception)
            {
                return false;   // 끊어진 소켓 : WorkThread 에서 정리
            }
        }

        public void SendAll(string msg, IEnumerable<Socket> targets)
        {
            foreach (Socket s in targets)
                SendData(s, msg);
        }
        #endregion

        public void Kick(Socket sock)
        {
            try { sock.Shutdown(SocketShutdown.Both); } catch { }
        }

        public void Stop()
        {
            if (!running) return;
            running = false;
            try { server.Close(); } catch { }

            Socket[] copy;
            lock (clientsLock) copy = clients.ToArray();
            foreach (Socket s in copy)
            {
                try { s.Shutdown(SocketShutdown.Both); s.Close(); } catch { }
            }
        }

        public void Dispose()
        {
            Stop();
            GC.SuppressFinalize(this);
        }
    }
}
