using System;
using System.Threading;
using System.Windows.Forms;
using ChatMember.Server.Forms;

namespace ChatMember.Server
{
    internal static class Program
    {
        [STAThread]
        private static void Main()
        {
            // 서버 중복 실행 방지
            bool created;
            using (Mutex mutex = new Mutex(true, "ChatMember.AsyncServer", out created))
            {
                if (!created)
                {
                    MessageBox.Show("서버가 이미 실행 중입니다.", "알림", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }

                // 처리되지 않은 예외로 프로그램이 조용히 죽지 않도록
                Application.ThreadException += (s, e) =>
                    MessageBox.Show(e.Exception.Message, "오류", MessageBoxButtons.OK, MessageBoxIcon.Error);
                AppDomain.CurrentDomain.UnhandledException += (s, e) =>
                    MessageBox.Show(e.ExceptionObject.ToString(), "치명적 오류", MessageBoxButtons.OK, MessageBoxIcon.Error);

                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new ServerForm());
            }
        }
    }
}
