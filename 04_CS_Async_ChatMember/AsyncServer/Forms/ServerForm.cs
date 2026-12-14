//ServerForm.cs - 서버 관리 화면 (로그 / 접속자 / 회원 관리 / 통계)
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Net.Sockets;
using System.Text;
using System.Windows.Forms;
using ChatMember.Common;
using ChatMember.Server.Core;
using ChatMember.Server.Data;

namespace ChatMember.Server.Forms
{
    public partial class ServerForm : Form
    {
        private readonly ChatServer server = new ChatServer();
        private bool sessionsDirty, membersDirty;      // 이벤트가 몰려도 타이머에서 한 번만 갱신

        public ServerForm()
        {
            InitializeComponent();

            server.Log += (level, msg) => SafeInvoke(() => AppendLog(level, msg));
            server.SessionsChanged += () => sessionsDirty = true;
            server.MembersChanged += () => membersDirty = true;

            cboField.Items.AddRange(new object[] { "전체", "아이디", "이름", "이메일", "전화번호" });
            cboField.SelectedIndex = 0;
            txtPort.Text = Protocol.DefaultPort.ToString();
            SetRunning(false);
        }

        private void SafeInvoke(Action a)
        {
            if (IsDisposed || !IsHandleCreated) return;
            if (InvokeRequired) BeginInvoke(a);
            else a();
        }

        #region 폼 이벤트
        private void ServerForm_Load(object sender, EventArgs e)
        {
            try
            {
                server.LoadData();
                membersDirty = true;
            }
            catch (Exception ex)
            {
                MessageBox.Show("데이터 파일을 읽을 수 없습니다.\r\n" + ex.Message, "오류", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            uiTimer.Start();
        }

        private void ServerForm_FormClosing(object sender, FormClosingEventArgs e)
        {
            if (server.IsRunning)
            {
                if (MessageBox.Show(string.Format("접속 중인 사용자 {0}명의 연결이 끊어집니다.\r\n서버를 종료할까요?", server.OnlineCount),
                    "서버 종료", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                {
                    e.Cancel = true;
                    return;
                }
                server.Stop();
            }
            SaveLogFile(Path.Combine(LogDir, "server_" + DateTime.Now.ToString("yyyyMMdd_HHmmss") + ".log"));
        }

        private void uiTimer_Tick(object sender, EventArgs e)
        {
            if (sessionsDirty) { sessionsDirty = false; RefreshSessions(); }
            if (membersDirty)  { membersDirty = false; RefreshMembers(); }
            UpdateStats();
        }
        #endregion

        #region 시작 / 중지
        private void btnStart_Click(object sender, EventArgs e)
        {
            int port;
            string err = Validator.Port(txtPort.Text.Trim(), out port);
            if (err != null)
            {
                MessageBox.Show(err, "입력 오류", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                txtPort.Focus();
                return;
            }

            try
            {
                server.Start(port);
                SetRunning(true);
            }
            catch (SocketException ex)
            {
                string msg = ex.SocketErrorCode == SocketError.AddressAlreadyInUse
                    ? string.Format("포트 {0}번이 이미 사용 중입니다. 다른 포트를 입력하세요.", port)
                    : "서버 시작 실패 : " + ex.Message;
                AppendLog(LogLevel.Error, msg);
                MessageBox.Show(msg, "서버 시작 실패", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void btnStop_Click(object sender, EventArgs e)
        {
            if (server.OnlineCount > 0 &&
                MessageBox.Show("접속 중인 사용자의 연결이 모두 끊어집니다. 중지할까요?", "서버 중지",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                return;
            server.Stop();
            SetRunning(false);
        }

        private void SetRunning(bool run)
        {
            btnStart.Enabled = !run;
            txtPort.Enabled = !run;
            btnStop.Enabled = run;
            btnNotice.Enabled = run;
            lblState.Text = run ? "● 실행 중" : "■ 중지됨";
            lblState.ForeColor = run ? Color.Green : Color.Firebrick;
            Text = run ? string.Format("채팅 회원관리 서버 (Async) - 포트 {0}", server.Port) : "채팅 회원관리 서버 (Async)";
            sessionsDirty = true;
        }

        private void UpdateStats()
        {
            TimeSpan up = server.IsRunning ? DateTime.Now - server.StartTime : TimeSpan.Zero;
            lblStats.Text = string.Format("가동시간 {0:00}:{1:00}:{2:00}   |   접속 {3}명 / 로그인 {4}명   |   회원 {5}명   |   누적 접속 {6}   채팅 {7}   패킷 {8}",
                (int)up.TotalHours, up.Minutes, up.Seconds,
                server.GetSessions().Count, server.OnlineCount, server.Members.Count,
                server.TotalConnections, server.TotalChats, server.TotalPackets);
        }
        #endregion

        #region 로그
        private static string LogDir
        {
            get
            {
                string dir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "logs");
                Directory.CreateDirectory(dir);
                return dir;
            }
        }

        private static readonly Dictionary<LogLevel, Color> logColors = new Dictionary<LogLevel, Color>
        {
            { LogLevel.Info,  Color.Black },
            { LogLevel.Warn,  Color.DarkOrange },
            { LogLevel.Error, Color.Red },
            { LogLevel.Chat,  Color.SteelBlue },
            { LogLevel.Admin, Color.Purple },
        };

        private void AppendLog(LogLevel level, string msg)
        {
            if (level == LogLevel.Chat && !chkShowChat.Checked) return;

            // 로그가 너무 길어지면 앞부분 삭제
            if (rtbLog.TextLength > 200000)
            {
                rtbLog.Select(0, 50000);
                rtbLog.SelectedText = "";
            }

            rtbLog.SelectionStart = rtbLog.TextLength;
            rtbLog.SelectionColor = Color.Gray;
            rtbLog.AppendText(DateTime.Now.ToString("[HH:mm:ss] "));
            rtbLog.SelectionColor = logColors[level];
            rtbLog.AppendText(string.Format("[{0}] {1}\n", level, msg));
            if (chkAutoScroll.Checked) rtbLog.ScrollToCaret();
        }

        private void SaveLogFile(string path)
        {
            try { File.WriteAllText(path, rtbLog.Text, Encoding.UTF8); }
            catch (Exception ex) { MessageBox.Show("로그 저장 실패 : " + ex.Message); }
        }

        private void btnSaveLog_Click(object sender, EventArgs e)
        {
            using (SaveFileDialog dlg = new SaveFileDialog { Filter = "로그 파일|*.log|텍스트 파일|*.txt", FileName = "server_" + DateTime.Now.ToString("yyyyMMdd_HHmmss") + ".log", InitialDirectory = LogDir })
            {
                if (dlg.ShowDialog(this) == DialogResult.OK)
                {
                    SaveLogFile(dlg.FileName);
                    AppendLog(LogLevel.Info, "로그 저장 : " + dlg.FileName);
                }
            }
        }

        private void btnClearLog_Click(object sender, EventArgs e)
        {
            rtbLog.Clear();
        }

        private async void btnNotice_Click(object sender, EventArgs e)
        {
            string err = Validator.Chat(txtNotice.Text, Protocol.MaxChatLength);
            if (err != null) { MessageBox.Show(err, "공지"); return; }
            await server.NoticeAsync(txtNotice.Text);
            txtNotice.Clear();
        }

        private void txtNotice_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter && btnNotice.Enabled)
            {
                e.SuppressKeyPress = true;
                btnNotice.PerformClick();
            }
        }
        #endregion

        #region 접속자
        private void RefreshSessions()
        {
            int? selected = lvSessions.SelectedItems.Count > 0 ? (int?)lvSessions.SelectedItems[0].Tag : null;
            lvSessions.BeginUpdate();
            lvSessions.Items.Clear();
            foreach (Session s in server.GetSessions())
            {
                ListViewItem item = new ListViewItem(s.SessionId.ToString());
                item.SubItems.Add(s.Address);
                item.SubItems.Add(s.IsLoggedIn ? s.Member.Id : "(로그인 전)");
                item.SubItems.Add(s.IsLoggedIn ? s.Member.Name : "");
                item.SubItems.Add(s.IsLoggedIn ? GradeText.Of(s.Member.Grade) : "");
                item.SubItems.Add(s.ConnectedAt.ToString("HH:mm:ss"));
                item.SubItems.Add(s.RecvCount.ToString());
                item.SubItems.Add(s.SendCount.ToString());
                item.Tag = s.SessionId;
                if (!s.IsLoggedIn) item.ForeColor = Color.Gray;
                if (s.IsAdmin) item.ForeColor = Color.Purple;
                if (selected == s.SessionId) item.Selected = true;
                lvSessions.Items.Add(item);
            }
            lvSessions.EndUpdate();
            tabSessions.Text = string.Format("접속자 ({0})", lvSessions.Items.Count);
        }

        private async void btnKick_Click(object sender, EventArgs e)
        {
            if (lvSessions.SelectedItems.Count == 0) { MessageBox.Show("강제 퇴장할 접속자를 선택하세요."); return; }
            ListViewItem item = lvSessions.SelectedItems[0];
            string reason = string.IsNullOrWhiteSpace(txtKickReason.Text) ? "관리자에 의해 강제 퇴장되었습니다." : txtKickReason.Text.Trim();
            if (MessageBox.Show(string.Format("{0} ({1}) 을(를) 강제 퇴장할까요?\r\n사유 : {2}", item.SubItems[2].Text, item.SubItems[1].Text, reason),
                "강제 퇴장", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
                return;
            await server.KickAsync((int)item.Tag, reason);
        }
        #endregion

        #region 회원 관리
        private void RefreshMembers()
        {
            string selected = dgvMembers.CurrentRow == null ? null : dgvMembers.CurrentRow.Cells[0].Value as string;
            List<Member> list = server.Members.Search((SearchField)cboField.SelectedIndex, txtSearch.Text);

            dgvMembers.Rows.Clear();
            foreach (Member m in list)
            {
                bool online = server.IsOnline(m.Id);
                string state = m.IsLocked ? "잠금" : online ? "접속 중" : "";
                int idx = dgvMembers.Rows.Add(m.Id, m.Name, m.Email, m.Phone,
                    m.BirthYear > 0 ? (DateTime.Now.Year - m.BirthYear + 1).ToString() : "",
                    GradeText.Of(m.Grade), m.JoinDate.ToString("yyyy-MM-dd"),
                    m.LastLogin.HasValue ? m.LastLogin.Value.ToString("yyyy-MM-dd HH:mm") : "-",
                    m.LoginCount, state);
                DataGridViewRow row = dgvMembers.Rows[idx];
                if (m.IsLocked) row.DefaultCellStyle.ForeColor = Color.Red;
                else if (online) row.DefaultCellStyle.ForeColor = Color.Green;
                if (m.Grade == Grade.Admin) row.DefaultCellStyle.Font = new Font(dgvMembers.Font, FontStyle.Bold);
                if (m.Id == selected) dgvMembers.CurrentCell = row.Cells[0];
            }
            lblMemberCount.Text = string.Format("검색 {0}명 / 전체 {1}명", list.Count, server.Members.Count);
        }

        private string SelectedMemberId()
        {
            if (dgvMembers.CurrentRow == null) { MessageBox.Show("회원을 선택하세요."); return null; }
            return dgvMembers.CurrentRow.Cells[0].Value as string;
        }

        private void btnSearch_Click(object sender, EventArgs e) { RefreshMembers(); }
        private void btnAll_Click(object sender, EventArgs e) { txtSearch.Clear(); cboField.SelectedIndex = 0; RefreshMembers(); }

        private void txtSearch_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; RefreshMembers(); }
        }

        private void btnAdd_Click(object sender, EventArgs e)
        {
            using (MemberEditForm f = new MemberEditForm(server, null))
                if (f.ShowDialog(this) == DialogResult.OK) RefreshMembers();
        }

        private void btnEdit_Click(object sender, EventArgs e)
        {
            string id = SelectedMemberId();
            if (id == null) return;
            Member m = server.Members.Find(id);
            if (m == null) { RefreshMembers(); return; }
            using (MemberEditForm f = new MemberEditForm(server, m))
                if (f.ShowDialog(this) == DialogResult.OK) RefreshMembers();
        }

        private void dgvMembers_CellDoubleClick(object sender, DataGridViewCellEventArgs e)
        {
            if (e.RowIndex >= 0) btnEdit_Click(sender, e);
        }

        private async void btnDelete_Click(object sender, EventArgs e)
        {
            string id = SelectedMemberId();
            if (id == null) return;
            if (MessageBox.Show(string.Format("회원 '{0}' 을(를) 삭제할까요?\r\n접속 중이면 연결이 끊어지고, 주고받은 쪽지도 삭제됩니다.", id),
                "회원 삭제", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
                return;
            string err = await server.AdminDeleteAsync(id);
            if (err != null) MessageBox.Show(err, "삭제 실패", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            RefreshMembers();
        }

        private void btnUnlock_Click(object sender, EventArgs e)
        {
            string id = SelectedMemberId();
            if (id == null) return;
            server.Unlock(id);
            RefreshMembers();
        }

        private void btnExport_Click(object sender, EventArgs e)
        {
            using (SaveFileDialog dlg = new SaveFileDialog { Filter = "CSV 파일|*.csv", FileName = "members_" + DateTime.Now.ToString("yyyyMMdd") + ".csv" })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    StringBuilder sb = new StringBuilder();
                    sb.AppendLine(string.Join(",", dgvMembers.Columns.Cast<DataGridViewColumn>().Select(c => c.HeaderText)));
                    foreach (DataGridViewRow row in dgvMembers.Rows)
                        sb.AppendLine(string.Join(",", row.Cells.Cast<DataGridViewCell>().Select(c => "\"" + Convert.ToString(c.Value).Replace("\"", "\"\"") + "\"")));
                    File.WriteAllText(dlg.FileName, sb.ToString(), new UTF8Encoding(true));   // 엑셀에서 한글이 깨지지 않도록 BOM 포함
                    AppendLog(LogLevel.Admin, "회원 목록 내보내기 : " + dlg.FileName);
                }
                catch (IOException ex)
                {
                    MessageBox.Show("파일 저장 실패 (다른 프로그램에서 열려 있는지 확인하세요)\r\n" + ex.Message, "오류", MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }
        }
        #endregion
    }
}
