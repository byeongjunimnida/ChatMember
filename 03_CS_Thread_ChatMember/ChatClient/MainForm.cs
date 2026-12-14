//MainForm.cs - 메인 화면 (연결 / 로그인 / 채팅 / 회원 관리)
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;
using wb44.data;
using wb44.library;
using wb44.network;

namespace wb44.client
{
    // 서버 응답을 받아 처리하는 하위 화면 (회원가입, 회원정보)
    interface IResultForm
    {
        bool HandleResult(PacketType type, string[] f);
    }

    public partial class MainForm : Form
    {
        private readonly MyClient client = new MyClient();
        private MemberInfo me = null;                // 로그인한 내 정보 (null = 미로그인)
        private IResultForm activeForm = null;       // 응답을 기다리는 하위 화면
        private List<MemberInfo> memberList = new List<MemberInfo>();
        private string pendingDeleteId = null;

        public MainForm()
        {
            InitializeComponent();
        }

        private bool IsLogin { get { return me != null; } }
        internal MyClient Client { get { return client; } }
        internal MemberInfo Me { get { return me; } }

        private void MainForm_Load(object sender, EventArgs e)
        {
            // 수신/종료 대리자 연결 (수신 스레드에서 호출됨 -> BeginInvoke 로 UI 스레드에 전달)
            //[공부 메모] 수신 스레드에서 컨트롤을 바로 건드리면 "크로스 스레드 작업이 잘못되었습니다" 예외.
            //  Invoke 는 UI 스레드 처리가 끝날 때까지 기다리고, BeginInvoke 는 넘기고 바로 리턴한다.
            //  창을 닫는 중에 Invoke 로 기다리면 서로 기다리다 멈출 수 있어서 BeginInvoke 사용.
            client.RecvMessage = msg => BeginInvoke(new Action(() => OnRecv(msg)));
            client.CloseMessage = (reason, byUser) =>
            {
                if (!byUser && !IsDisposed) BeginInvoke(new Action(() => OnDisconnected(reason)));
            };

            dgvMembers.Columns.Add("Id", "아이디");
            dgvMembers.Columns.Add("Name", "이름");
            dgvMembers.Columns.Add("Phone", "전화번호");
            dgvMembers.Columns.Add("Age", "나이");
            dgvMembers.Columns.Add("Grade", "등급");
            dgvMembers.Columns.Add("Join", "가입일");
            dgvMembers.Columns.Add("Online", "상태");

            toolTip.SetToolTip(lstUsers, "더블클릭하면 귓속말 모드로 전환됩니다.");
            toolTip.SetToolTip(btnExport, "현재 목록을 CSV 파일로 저장합니다. (엑셀에서 열 수 있음)");

            UpdateState();
            AddChat("서버 IP 와 포트를 확인하고 [연결] 을 누르세요.", Color.Gray);
        }

        #region 화면 상태
        private void UpdateState()
        {
            bool conn = client.IsConnected;
            txtIp.Enabled = txtPort.Enabled = btnConnect.Enabled = !conn;
            btnDisconnect.Enabled = conn;
            txtId.Enabled = txtPw.Enabled = btnLogin.Enabled = btnSignup.Enabled = conn && !IsLogin;
            btnLogout.Enabled = IsLogin;
            txtMessage.Enabled = btnSend.Enabled = chkWhisper.Enabled = IsLogin;
            foreach (Control c in tabMember.Controls)
                if (c != btnExport) c.Enabled = IsLogin;

            lblConn.Text = conn ? "● 연결됨 (" + txtIp.Text + ":" + txtPort.Text + ")" : "○ 연결 안 됨";
            lblConn.ForeColor = conn ? Color.Green : Color.Gray;
            lblLogin.Text = IsLogin ? string.Format("{0}({1}) {2}", me.Name, me.Id, me.IsAdmin ? "[관리자]" : "") : "로그인 안 됨";
            btnDelete.Text = IsLogin && me.IsAdmin ? "회원 삭제" : "회원 탈퇴";
            Text = IsLogin ? "채팅 회원관리 클라이언트 - " + me.Id : "채팅 회원관리 클라이언트";

            if (!IsLogin)
            {
                lstUsers.Items.Clear();
                lblUsers.Text = "접속자 0명";
            }
        }

        private void SetStatus(string msg)
        {
            lblStatus.Text = DateTime.Now.ToString("[HH:mm:ss] ") + msg;
        }

        // 색상을 지정해 채팅창에 한 줄 추가
        private void AddChat(string msg, Color color, bool bold = false)
        {
            if (rtbChat.TextLength > 50000)
            {
                rtbChat.Select(0, rtbChat.TextLength / 3);
                rtbChat.ReadOnly = false;
                rtbChat.SelectedText = "";
                rtbChat.ReadOnly = true;
            }
            rtbChat.SelectionStart = rtbChat.TextLength;
            rtbChat.SelectionLength = 0;
            rtbChat.SelectionColor = color;
            rtbChat.SelectionFont = new Font(rtbChat.Font, bold ? FontStyle.Bold : FontStyle.Regular);
            rtbChat.AppendText(msg + Environment.NewLine);
            rtbChat.ScrollToCaret();
        }

        private bool Send(string packet)
        {
            if (client.Send(packet)) return true;
            MessageBox.Show(client.LastError, "전송 오류", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return false;
        }

        private bool CheckLogin()
        {
            if (IsLogin) return true;
            MessageBox.Show("로그인 후 이용할 수 있습니다.", "알림", MessageBoxButtons.OK, MessageBoxIcon.Information);
            return false;
        }

        private void Warn(Control c, string msg)
        {
            MessageBox.Show(msg, "입력 오류", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            c.Focus();
            if (c is TextBox) ((TextBox)c).SelectAll();
        }
        #endregion

        #region 연결
        private void btnConnect_Click(object sender, EventArgs e)
        {
            string ip = txtIp.Text.Trim();
            int port;
            string err = Validator.Ip(ip);
            if (err != null) { Warn(txtIp, err); return; }
            err = Validator.Port(txtPort.Text.Trim(), out port);
            if (err != null) { Warn(txtPort, err); return; }

            SetStatus("서버에 연결 중...");
            Cursor = Cursors.WaitCursor;
            bool ok = client.Connect(ip, port, 3000);
            Cursor = Cursors.Default;

            if (ok)
            {
                SetStatus("서버에 연결되었습니다.");
                AddChat("*** 서버(" + ip + ":" + port + ")에 연결되었습니다. 로그인 해주세요. ***", Color.Green);
                txtId.Focus();
            }
            else
            {
                SetStatus("연결 실패");
                MessageBox.Show(client.LastError, "연결 실패", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            UpdateState();
        }

        private void btnDisconnect_Click(object sender, EventArgs e)
        {
            if (IsLogin) client.Send(Packet.Logout());
            client.Close();
            me = null;
            AddChat("*** 서버와의 연결을 해제했습니다. ***", Color.Gray);
            SetStatus("연결 해제");
            UpdateState();
        }

        private void OnDisconnected(string reason)
        {
            me = null;
            UpdateState();
            AddChat("*** 연결 끊김 : " + reason + " ***", Color.Red, true);
            SetStatus("연결 끊김");

            if (activeForm is Form) ((Form)activeForm).Close();

            if (MessageBox.Show("서버와의 연결이 끊어졌습니다.\n" + reason + "\n\n다시 연결하시겠습니까?", "연결 끊김",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning) == DialogResult.Yes)
                btnConnect_Click(this, EventArgs.Empty);
        }
        #endregion

        #region 로그인 / 회원가입
        private void btnLogin_Click(object sender, EventArgs e)
        {
            string id = txtId.Text.Trim(), pw = txtPw.Text;
            string err = Validator.Id(id);
            if (err != null) { Warn(txtId, err); return; }
            if (pw.Length == 0) { Warn(txtPw, "비밀번호를 입력하세요."); return; }

            if (Send(Packet.Login(id, pw))) SetStatus("로그인 요청...");
        }

        private void txtPw_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) { btnLogin_Click(sender, e); e.SuppressKeyPress = true; }
        }

        private void btnLogout_Click(object sender, EventArgs e)
        {
            Send(Packet.Logout());
            me = null;
            AddChat("*** 로그아웃 했습니다. ***", Color.Gray);
            dgvMembers.Rows.Clear();
            UpdateState();
        }

        private void btnSignup_Click(object sender, EventArgs e)
        {
            using (SignupForm form = new SignupForm(this))
            {
                activeForm = form;
                if (form.ShowDialog(this) == DialogResult.OK)
                {
                    txtId.Text = form.SignedId;
                    txtPw.Clear();
                    txtPw.Focus();
                }
                activeForm = null;
            }
        }

        internal bool SendPacket(string packet) { return Send(packet); }
        #endregion

        #region 채팅
        private void btnSend_Click(object sender, EventArgs e)
        {
            if (!CheckLogin()) return;
            string msg = Validator.Clean(txtMessage.Text);
            if (msg.Length == 0) { txtMessage.Focus(); return; }

            if (chkWhisper.Checked)
            {
                if (lstUsers.SelectedItem == null)
                {
                    MessageBox.Show("귓속말을 보낼 사용자를 접속자 목록에서 선택하세요.", "알림");
                    return;
                }
                string to = lstUsers.SelectedItem.ToString();
                if (to == me.Id) { MessageBox.Show("자기 자신에게는 귓속말을 보낼 수 없습니다.", "알림"); return; }
                if (!Send(Packet.Whisper(to, msg))) return;
            }
            else if (!Send(Packet.Chat(msg))) return;

            txtMessage.Clear();
            txtMessage.Focus();
        }

        private void txtMessage_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) { btnSend_Click(sender, e); e.SuppressKeyPress = true; }
        }

        private void lstUsers_DoubleClick(object sender, EventArgs e)
        {
            if (lstUsers.SelectedItem == null) return;
            chkWhisper.Checked = true;
            txtMessage.Focus();
            SetStatus(lstUsers.SelectedItem + " 님에게 귓속말 모드");
        }

        private void btnSaveChat_Click(object sender, EventArgs e)
        {
            if (rtbChat.TextLength == 0) { MessageBox.Show("저장할 대화가 없습니다.", "알림"); return; }
            using (SaveFileDialog dlg = new SaveFileDialog())
            {
                dlg.Filter = "텍스트 파일 (*.txt)|*.txt";
                dlg.FileName = "chat_" + DateTime.Now.ToString("yyyyMMdd_HHmm") + ".txt";
                if (dlg.ShowDialog() != DialogResult.OK) return;
                try
                {
                    File.WriteAllText(dlg.FileName, rtbChat.Text, Encoding.UTF8);
                    SetStatus("대화 저장 완료 : " + dlg.FileName);
                }
                catch (IOException ex)
                {
                    MessageBox.Show("파일 저장 실패 : " + ex.Message, "오류");
                }
            }
        }

        private void btnClearChat_Click(object sender, EventArgs e)
        {
            rtbChat.Clear();
        }
        #endregion

        #region 회원 관리
        private void btnSearch_Click(object sender, EventArgs e)
        {
            if (!CheckLogin()) return;
            Send(Packet.MemberSelectAll(Validator.Clean(txtSearch.Text)));
        }

        private void btnAll_Click(object sender, EventArgs e)
        {
            txtSearch.Clear();
            btnSearch_Click(sender, e);
        }

        private void txtSearch_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) { btnSearch_Click(sender, e); e.SuppressKeyPress = true; }
        }

        private string SelectedMemberId()
        {
            if (dgvMembers.SelectedRows.Count == 0) return null;
            return dgvMembers.SelectedRows[0].Cells["Id"].Value as string;
        }

        private void btnDetail_Click(object sender, EventArgs e)
        {
            if (!CheckLogin()) return;
            string id = SelectedMemberId();
            if (id == null) { MessageBox.Show("목록에서 회원을 선택하세요.", "알림"); return; }
            Send(Packet.MemberSelect(id));
        }

        private void dgvMembers_CellDoubleClick(object sender, DataGridViewCellEventArgs e)
        {
            if (e.RowIndex >= 0) btnDetail_Click(sender, e);
        }

        private void btnMyInfo_Click(object sender, EventArgs e)
        {
            if (!CheckLogin()) return;
            Send(Packet.MemberSelect(me.Id));
        }

        private void btnDelete_Click(object sender, EventArgs e)
        {
            if (!CheckLogin()) return;

            string target = me.Id;
            string question = "정말 회원 탈퇴하시겠습니까?\n모든 정보가 삭제되며 복구할 수 없습니다.";
            string sel = SelectedMemberId();
            if (me.IsAdmin && sel != null && sel != me.Id)
            {
                target = sel;
                question = "[관리자] '" + sel + "' 회원을 삭제하시겠습니까?";
            }
            if (MessageBox.Show(question, "확인", MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes)
                return;

            pendingDeleteId = target;
            Send(Packet.MemberDelete(target));
        }

        // 현재 목록을 CSV 로 저장 (엑셀 호환을 위해 UTF-8 BOM)
        private void btnExport_Click(object sender, EventArgs e)
        {
            if (memberList.Count == 0) { MessageBox.Show("내보낼 회원 목록이 없습니다. 먼저 조회하세요.", "알림"); return; }
            using (SaveFileDialog dlg = new SaveFileDialog())
            {
                dlg.Filter = "CSV 파일 (*.csv)|*.csv";
                dlg.FileName = "members_" + DateTime.Now.ToString("yyyyMMdd") + ".csv";
                if (dlg.ShowDialog() != DialogResult.OK) return;

                StringBuilder sb = new StringBuilder("아이디,이름,전화번호,나이,등급,가입일,접속\r\n");
                foreach (MemberInfo m in memberList)
                    sb.AppendFormat("{0},{1},{2},{3},{4},{5},{6}\r\n", m.Id, m.Name, m.Phone, m.Age, m.GradeText, m.JoinDate, m.Online ? "O" : "X");
                try
                {
                    File.WriteAllText(dlg.FileName, sb.ToString(), new UTF8Encoding(true));
                    SetStatus("CSV 저장 완료 : " + memberList.Count + "명");
                }
                catch (IOException ex)
                {
                    MessageBox.Show("파일 저장 실패 : " + ex.Message, "오류");
                }
            }
        }

        private void ShowMemberList(List<MemberInfo> list)
        {
            memberList = list;
            dgvMembers.Rows.Clear();
            foreach (MemberInfo m in list)
            {
                int row = dgvMembers.Rows.Add(m.Id, m.Name, m.Phone, m.Age, m.GradeText, m.JoinDate, m.OnlineText);
                if (m.Online) dgvMembers.Rows[row].Cells["Online"].Style.ForeColor = Color.Green;
                if (m.Id == me.Id) dgvMembers.Rows[row].DefaultCellStyle.BackColor = Color.LightYellow;
            }
            lblCount.Text = string.Format("검색 결과 {0}명 (접속 중 {1}명)", list.Count, list.Count(x => x.Online));
        }
        #endregion

        #region 수신 처리 (UI 스레드)
        private void OnRecv(string msg)
        {
            PacketType type;
            string[] f;
            if (!Packet.Parse(msg, out type, out f)) return;

            // 회원 목록은 별도 형식
            if (type == PacketType.MemberSelectAll)
            {
                if (IsLogin) ShowMemberList(Packet.ParseMemberList(msg));
                return;
            }

            // 하위 화면이 처리할 응답이면 넘긴다.
            if (activeForm != null && activeForm.HandleResult(type, f))
                return;

            try
            {
                switch (type)
                {
                    case PacketType.Login:        OnLogin(f); break;
                    case PacketType.ChatMessage:  OnChat(f); break;
                    case PacketType.Whisper:      OnWhisper(f); break;
                    case PacketType.UserList:     OnUserList(f); break;
                    case PacketType.Notice:       OnNotice(f); break;
                    case PacketType.MemberSelect: OnMemberSelect(f); break;
                    case PacketType.MemberUpdate:
                        MessageBox.Show(f[1], "회원 정보 수정");
                        break;
                    case PacketType.MemberDelete: OnMemberDelete(f); break;
                    case PacketType.Signup:
                    case PacketType.IdCheck:
                        MessageBox.Show(f[1], "알림");
                        break;
                }
            }
            catch (IndexOutOfRangeException)
            {
                SetStatus("잘못된 응답 패킷 : " + type);
            }
        }

        private void OnLogin(string[] f)
        {
            if (f[0] != "S")
            {
                MessageBox.Show(f[1], "로그인 실패", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                txtPw.SelectAll();
                txtPw.Focus();
                return;
            }
            me = MemberInfo.Parse(f[2]);
            txtPw.Clear();
            UpdateState();
            AddChat("*** " + f[1] + " ***", Color.DarkGreen, true);
            SetStatus("로그인 성공");
            txtMessage.Focus();
            btnAll_Click(this, EventArgs.Empty);    // 로그인하면 회원 목록 자동 조회
        }

        //ChatMessage\a아이디\b메시지\b시간
        private void OnChat(string[] f)
        {
            bool mine = IsLogin && f[0] == me.Id;
            AddChat(string.Format("[{0}] {1}{2} : {3}", f[2], f[0], mine ? "(나)" : "", f[1]), mine ? Color.Blue : Color.Black);
        }

        //Whisper\a보낸사람\b받는사람\b메시지\b시간
        private void OnWhisper(string[] f)
        {
            if (IsLogin && f[0] == me.Id)
                AddChat(string.Format("[{0}] (귓속말 보냄: {1}) {2}", f[3], f[1], f[2]), Color.MediumPurple);
            else
            {
                AddChat(string.Format("[{0}] (귓속말 받음: {1}) {2}", f[3], f[0], f[2]), Color.Purple, true);
                if (!ContainsFocus) FlashTitle();
            }
        }

        private void OnUserList(string[] f)
        {
            object sel = lstUsers.SelectedItem;
            lstUsers.Items.Clear();
            foreach (string id in f.Where(x => x.Length > 0))
                lstUsers.Items.Add(id);
            if (sel != null && lstUsers.Items.Contains(sel)) lstUsers.SelectedItem = sel;
            lblUsers.Text = "접속자 " + lstUsers.Items.Count + "명";
        }

        //Notice\a종류\b메시지
        private void OnNotice(string[] f)
        {
            switch (f[0])
            {
                case "Admin":
                    AddChat("📢 [공지] " + f[1], Color.OrangeRed, true);
                    MessageBox.Show(f[1], "서버 공지", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    break;
                case "Warn":
                    AddChat("⚠ " + f[1], Color.Red);
                    break;
                default:
                    AddChat("▷ " + f[1], Color.Gray);
                    break;
            }
        }

        private void OnMemberSelect(string[] f)
        {
            if (f[0] != "S") { MessageBox.Show(f[1], "조회 실패"); return; }
            MemberInfo info = MemberInfo.Parse(f[2]);
            if (info == null) return;

            bool editable = info.Id == me.Id || me.IsAdmin;
            using (MemberForm form = new MemberForm(this, info, editable))
            {
                activeForm = form;
                DialogResult r = form.ShowDialog(this);
                activeForm = null;
                if (r == DialogResult.OK) btnSearch_Click(this, EventArgs.Empty);
            }
        }

        //MemberDelete\aS/F\b메시지\b아이디
        private void OnMemberDelete(string[] f)
        {
            bool ok = f[0] == "S";
            MessageBox.Show(f[1], "회원 삭제", MessageBoxButtons.OK, ok ? MessageBoxIcon.Information : MessageBoxIcon.Warning);
            if (!ok) return;

            if (pendingDeleteId == me.Id)
            {
                me = null;
                dgvMembers.Rows.Clear();
                AddChat("*** 회원 탈퇴가 완료되었습니다. ***", Color.Gray);
                UpdateState();
            }
            else
                btnSearch_Click(this, EventArgs.Empty);
            pendingDeleteId = null;
        }

        // 귓속말이 오면 창 제목을 잠깐 바꿔서 알림
        private void FlashTitle()
        {
            string old = Text;
            Text = "✉ 새 귓속말이 도착했습니다!";
            Timer t = new Timer { Interval = 2000 };
            t.Tick += (s, e) => { Text = old; t.Stop(); t.Dispose(); };
            t.Start();
        }
        #endregion

        private void MainForm_FormClosing(object sender, FormClosingEventArgs e)
        {
            if (IsLogin && MessageBox.Show("로그인 중입니다. 종료하시겠습니까?", "종료",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
            {
                e.Cancel = true;
                return;
            }
            if (IsLogin) client.Send(Packet.Logout());
            client.Close();
        }
    }
}
