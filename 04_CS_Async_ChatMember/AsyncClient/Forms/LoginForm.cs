//LoginForm.cs - 서버 접속 + 로그인 화면
using System;
using System.Drawing;
using System.Windows.Forms;
using ChatMember.Client.Net;
using ChatMember.Common;

namespace ChatMember.Client.Forms
{
    public class LoginForm : Form
    {
        private readonly NetClient net;
        private readonly ClientSettings settings;

        private readonly TextBox txtHost = new TextBox { MaxLength = 50 };
        private readonly TextBox txtPort = new TextBox { MaxLength = 5 };
        private readonly TextBox txtId = new TextBox { MaxLength = 12, CharacterCasing = CharacterCasing.Lower };
        private readonly TextBox txtPw = new TextBox { MaxLength = 20, UseSystemPasswordChar = true };
        private readonly CheckBox chkSaveId = new CheckBox { Text = "아이디 저장", AutoSize = true };
        private readonly CheckBox chkShowPw = new CheckBox { Text = "비밀번호 표시", AutoSize = true };
        private readonly Button btnLogin = Ui.Button("로그인", 100);
        private readonly Button btnSignup = Ui.Button("회원가입", 100);
        private readonly Label lblStatus = new Label { AutoSize = false, Height = 36, Dock = DockStyle.Fill, ForeColor = Color.DimGray };

        public LoginAck Result { get; private set; }
        public string Password { get; private set; }

        public LoginForm(NetClient net, ClientSettings settings)
        {
            this.net = net;
            this.settings = settings;
            BuildUi();

            txtHost.Text = settings.Host;
            txtPort.Text = settings.Port.ToString();
            chkSaveId.Checked = settings.SaveId;
            if (settings.SaveId) txtId.Text = settings.SavedId;

            net.Disconnected += OnDisconnected;
            HandleCreated += (s, e) => net.SetOwner(this);
        }

        private void BuildUi()
        {
            Ui.SetupDialog(this, "채팅 회원관리 - 로그인", 360, 330);
            StartPosition = FormStartPosition.CenterScreen;
            MinimizeBox = true;

            Label title = new Label
            {
                Text = "💬 Async Chat", Font = new Font("맑은 고딕", 16F, FontStyle.Bold),
                ForeColor = Color.SteelBlue, Dock = DockStyle.Top, Height = 50, TextAlign = ContentAlignment.MiddleCenter
            };

            TableLayoutPanel t = Ui.Grid(80);
            Ui.Row(t, "서버 주소", txtHost);
            Ui.Row(t, "포트", txtPort);
            Ui.Span(t, new Label { Height = 6 });
            Ui.Row(t, "아이디", txtId);
            Ui.Row(t, "비밀번호", txtPw);
            FlowLayoutPanel checks = new FlowLayoutPanel { AutoSize = true, Dock = DockStyle.Fill };
            checks.Controls.Add(chkSaveId);
            checks.Controls.Add(chkShowPw);
            Ui.Row(t, "", checks);
            Ui.Span(t, lblStatus);

            Controls.Add(t);
            Controls.Add(title);
            Controls.Add(Ui.ButtonBar(btnSignup, btnLogin));

            AcceptButton = btnLogin;
            btnLogin.Click += btnLogin_Click;
            btnSignup.Click += btnSignup_Click;
            chkShowPw.CheckedChanged += (s, e) => txtPw.UseSystemPasswordChar = !chkShowPw.Checked;
            Shown += (s, e) => { if (txtId.TextLength > 0) txtPw.Focus(); else txtId.Focus(); };
            FormClosed += (s, e) => net.Disconnected -= OnDisconnected;
        }

        private void SetStatus(string msg, bool error = false)
        {
            lblStatus.ForeColor = error ? Color.Firebrick : Color.DimGray;
            lblStatus.Text = msg;
        }

        private void SetBusy(bool busy)
        {
            btnLogin.Enabled = btnSignup.Enabled = !busy;
            txtHost.Enabled = txtPort.Enabled = !busy;
            Cursor = busy ? Cursors.WaitCursor : Cursors.Default;
        }

        private void OnDisconnected(string reason, bool byUser)
        {
            if (!byUser) SetStatus("연결 끊김 : " + reason, true);
        }

        // 서버 주소가 바뀌었거나 연결이 없으면 접속
        private async System.Threading.Tasks.Task<bool> EnsureConnectedAsync()
        {
            string host = txtHost.Text.Trim();
            int port;
            string err = Validator.Port(txtPort.Text.Trim(), out port) ?? Validator.Ip(host);
            if (err != null)
            {
                Ui.Warn(this, err);
                return false;
            }

            if (net.IsConnected && net.Host == host && net.Port == port) return true;

            SetStatus(string.Format("{0}:{1} 에 연결하는 중...", host, port));
            try
            {
                await net.ConnectAsync(host, port);
                settings.Host = host;
                settings.Port = port;
                settings.Save();
                SetStatus("서버에 연결되었습니다.");
                return true;
            }
            catch (Exception ex)
            {
                SetStatus(Ui.Describe(ex), true);
                return false;
            }
        }

        private async void btnLogin_Click(object sender, EventArgs e)
        {
            string id = txtId.Text.Trim();
            string err = Validator.Id(id);
            if (err != null) { Ui.Warn(this, err); txtId.Focus(); return; }
            if (txtPw.TextLength == 0) { Ui.Warn(this, "비밀번호를 입력하세요."); txtPw.Focus(); return; }

            SetBusy(true);
            try
            {
                if (!await EnsureConnectedAsync()) return;

                SetStatus("로그인 중...");
                LoginAck ack = await net.CallAsync<LoginReq, LoginAck>(PacketType.Login, new LoginReq { Id = id, Password = txtPw.Text });
                if (!ack.Ok)
                {
                    SetStatus(ack.Message, true);
                    txtPw.SelectAll();
                    txtPw.Focus();
                    return;
                }

                settings.SaveId = chkSaveId.Checked;
                settings.SavedId = chkSaveId.Checked ? id : "";
                settings.Save();

                Result = ack;
                Password = txtPw.Text;
                DialogResult = DialogResult.OK;
            }
            catch (Exception ex)
            {
                SetStatus(Ui.Describe(ex), true);
            }
            finally
            {
                SetBusy(false);
            }
        }

        private async void btnSignup_Click(object sender, EventArgs e)
        {
            SetBusy(true);
            bool ok;
            try { ok = await EnsureConnectedAsync(); }
            finally { SetBusy(false); }
            if (!ok) return;

            using (SignupForm f = new SignupForm(net))
            {
                if (f.ShowDialog(this) == DialogResult.OK)
                {
                    txtId.Text = f.SignedId;
                    txtPw.Clear();
                    txtPw.Focus();
                    SetStatus("회원가입 완료! 비밀번호를 입력하고 로그인하세요.");
                }
            }
        }
    }
}
