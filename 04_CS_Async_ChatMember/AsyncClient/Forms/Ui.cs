//Ui.cs - 코드로 화면을 구성할 때 쓰는 도우미 + 공통 오류 메시지 처리
using System;
using System.Drawing;
using System.IO;
using System.Net.Sockets;
using System.Windows.Forms;
using ChatMember.Client.Net;

namespace ChatMember.Client.Forms
{
    internal static class Ui
    {
        public static readonly Font DefaultFont = new Font("맑은 고딕", 9F);

        public static void SetupDialog(Form f, string title, int w, int h)
        {
            f.Text = title;
            f.Font = DefaultFont;
            f.FormBorderStyle = FormBorderStyle.FixedDialog;
            f.MaximizeBox = false;
            f.MinimizeBox = false;
            f.StartPosition = FormStartPosition.CenterParent;
            f.ClientSize = new Size(w, h);
        }

        public static TableLayoutPanel Grid(int labelWidth)
        {
            TableLayoutPanel t = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 3, AutoSize = true, Padding = new Padding(12) };
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, labelWidth));
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            t.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            return t;
        }

        // 라벨 + 입력 컨트롤 (+ 선택적으로 오른쪽 버튼) 한 줄 추가
        public static void Row(TableLayoutPanel t, string label, Control input, Control right = null)
        {
            input.Dock = DockStyle.Fill;
            t.Controls.Add(new Label { Text = label, AutoSize = true, Anchor = AnchorStyles.Left });
            t.Controls.Add(input);
            if (right != null) t.Controls.Add(right);
            else t.Controls.Add(new Label { Width = 0 });
        }

        public static void Span(TableLayoutPanel t, Control c)
        {
            t.Controls.Add(c);
            t.SetColumnSpan(c, 3);
        }

        public static Button Button(string text, int w = 90)
        {
            return new Button { Text = text, Width = w, Height = 28 };
        }

        public static FlowLayoutPanel ButtonBar(params Control[] buttons)
        {
            FlowLayoutPanel p = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 46, FlowDirection = FlowDirection.RightToLeft, Padding = new Padding(8, 8, 8, 0) };
            p.Controls.AddRange(buttons);
            return p;
        }

        public static void Warn(IWin32Window owner, string msg, string title = "입력 오류")
        {
            MessageBox.Show(owner, msg, title, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }

        public static void Info(IWin32Window owner, string msg, string title = "알림")
        {
            MessageBox.Show(owner, msg, title, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }

        // 통신 중 발생한 예외를 사용자용 메시지로 변환
        public static string Describe(Exception ex)
        {
            if (ex is ServerException) return ex.Message;
            if (ex is TimeoutException) return ex.Message;
            if (ex is InvalidOperationException) return ex.Message;
            SocketException se = ex as SocketException;
            if (se != null)
            {
                switch (se.SocketErrorCode)
                {
                    case SocketError.ConnectionRefused: return "서버에 연결할 수 없습니다. 서버가 실행 중인지, 주소와 포트가 맞는지 확인하세요.";
                    case SocketError.HostNotFound:      return "서버 주소를 찾을 수 없습니다.";
                    case SocketError.NetworkUnreachable:
                    case SocketError.HostUnreachable:   return "네트워크에 연결할 수 없습니다.";
                    default:                            return string.Format("소켓 오류 ({0}) : {1}", se.SocketErrorCode, se.Message);
                }
            }
            if (ex is IOException) return "네트워크 오류 : " + ex.Message;
            return "오류 : " + ex.Message;
        }

        public static void Error(IWin32Window owner, Exception ex, string title = "오류")
        {
            MessageBox.Show(owner, Describe(ex), title, MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}
