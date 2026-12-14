using System;
using System.Threading;
using System.Windows.Forms;
using ChatMember.Client.Forms;
using ChatMember.Client.Net;

namespace ChatMember.Client
{
    internal static class Program
    {
        [STAThread]
        private static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.ThreadException += (s, e) =>
                MessageBox.Show(e.Exception.Message, "오류", MessageBoxButtons.OK, MessageBoxIcon.Error);


            ClientSettings settings = ClientSettings.Load();
            NetClient net = new NetClient();

            // 로그인 -> 메인 -> (로그아웃 시) 다시 로그인
            while (true)
            {
                LoginForm login = new LoginForm(net, settings);
                if (login.ShowDialog() != DialogResult.OK) break;

                MainForm main = new MainForm(net, settings, login.Result, login.Password);
                login.Dispose();
                Application.Run(main);
                if (!main.ReturnToLogin) break;
            }

            net.Close();
        }
    }
}
