//ConsoleUI.cs - 서버 콘솔 화면 (색상 로그 + 관리자 명령어)
using System;
using wb44.data;

namespace wb44
{
    static class ConsoleUI
    {
        private static readonly object consoleLock = new object();

        public static void PrintLog(LogData log)
        {
            Print(log.ToString(), log.Color);
        }

        // 여러 스레드가 동시에 출력해도 색이 섞이지 않도록 잠금
        public static void Print(string msg, ConsoleColor color)
        {
            lock (consoleLock)
            {
                Console.ForegroundColor = color;
                Console.WriteLine(msg);
                Console.ResetColor();
            }
        }

        public static void PrintLogo(int port)
        {
            Print("==========================================================", ConsoleColor.Cyan);
            Print("        TCP 채팅 + 회원관리 서버  (Thread / 문자열 패킷)", ConsoleColor.Cyan);
            Print("==========================================================", ConsoleColor.Cyan);
            Print(" 포트 : " + port + "   |   /help 로 명령어 확인", ConsoleColor.Cyan);
            Print("", ConsoleColor.Gray);
        }

        public static void PrintHelp()
        {
            Print("-------- 서버 명령어 --------", ConsoleColor.Yellow);
            Print("  /status            서버 상태", ConsoleColor.Yellow);
            Print("  /users             접속자 목록", ConsoleColor.Yellow);
            Print("  /members [검색어]  회원 목록", ConsoleColor.Yellow);
            Print("  /notice 내용       전체 공지", ConsoleColor.Yellow);
            Print("  /kick 아이디       강제 퇴장", ConsoleColor.Yellow);
            Print("  /delete 아이디     회원 삭제", ConsoleColor.Yellow);
            Print("  /save              회원 데이터 저장", ConsoleColor.Yellow);
            Print("  /cls               화면 지우기", ConsoleColor.Yellow);
            Print("  /quit              서버 종료", ConsoleColor.Yellow);
            Print("--------", ConsoleColor.Yellow);
        }

        // 명령어 입력 루프 : /quit 이면 false 반환
        public static bool Command(string line)
        {
            line = (line ?? "").Trim();
            if (line.Length == 0) return true;

            string cmd = line, arg = "";
            int sp = line.IndexOf(' ');
            if (sp > 0)
            {
                cmd = line.Substring(0, sp);
                arg = line.Substring(sp + 1).Trim();
            }

            Manager mgr = Manager.Instance;
            switch (cmd.ToLower())
            {
                case "/help":    PrintHelp(); break;
                case "/status":  mgr.PrintStatus(); break;
                case "/users":   mgr.PrintUsers(); break;
                case "/members": mgr.PrintMembers(arg); break;
                case "/save":    mgr.Save(); break;
                case "/cls":     Console.Clear(); break;
                case "/quit":    return false;
                case "/notice":
                    if (arg == "") Print("사용법 : /notice 공지내용", ConsoleColor.Red);
                    else mgr.Notice(arg);
                    break;
                case "/kick":
                    if (arg == "") Print("사용법 : /kick 아이디", ConsoleColor.Red);
                    else mgr.Kick(arg);
                    break;
                case "/delete":
                    if (arg == "") Print("사용법 : /delete 아이디", ConsoleColor.Red);
                    else
                    {
                        Console.Write("'" + arg + "' 회원을 삭제할까요? (y/n) : ");
                        if ((Console.ReadLine() ?? "").Trim().ToLower() == "y") mgr.Delete(arg);
                    }
                    break;
                default:
                    Print("알 수 없는 명령어입니다. /help 를 입력하세요.", ConsoleColor.Red);
                    break;
            }
            return true;
        }
    }
}
