//Program.cs
using System;
using System.Text;

namespace wb44
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.OutputEncoding = Encoding.UTF8;
            Console.InputEncoding = Encoding.UTF8;
            Console.Title = "채팅 회원관리 서버";

            // 실행 인자로 포트 지정 가능 : ChatServer.exe 9000
            int port = 9000;
            if (args.Length > 0 && (!int.TryParse(args[0], out port) || port < 1024 || port > 65535))
            {
                Console.WriteLine("포트 번호가 올바르지 않습니다. (1024~65535) 기본 포트 9000 으로 시작합니다.");
                port = 9000;
            }

            ConsoleUI.PrintLogo(port);
            Manager mgr = Manager.Instance;
            mgr.Init();
            if (!mgr.Start(port))
            {
                Console.WriteLine("아무 키나 누르면 종료합니다.");
                Console.ReadKey();
                return;
            }

            // Ctrl+C 로 종료해도 데이터 저장
            Console.CancelKeyPress += (s, e) => { mgr.Stop(); };

            string line;
            while ((line = Console.ReadLine()) != null)
            {
                if (!ConsoleUI.Command(line)) break;
            }

            // 입력 스트림이 닫힌 경우(백그라운드 실행, 입력 리다이렉트) : 명령 없이 Ctrl+C 까지 계속 동작
            if (line == null)
                System.Threading.Thread.Sleep(System.Threading.Timeout.Infinite);

            mgr.Stop();
        }
    }
}
