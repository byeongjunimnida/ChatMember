//Program.cs
using System;
using System.Windows.Forms;

namespace wb44.client
{
    static class Program
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);

            // 처리되지 않은 예외도 프로그램이 바로 꺼지지 않고 메시지로 보여준다.
            Application.ThreadException += (s, e) =>
                MessageBox.Show(e.Exception.Message, "오류", MessageBoxButtons.OK, MessageBoxIcon.Error);

            Application.Run(new MainForm());
        }
    }
}
