//MainForm.cs - 메인 화면 (채팅 / 회원 검색 / 쪽지함) + 자동 재접속
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Media;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using ChatMember.Client.Net;
using ChatMember.Common;

namespace ChatMember.Client.Forms
{
    public class MainForm : Form
    {
        private const int MaxReconnect = 5;

        private readonly NetClient net;
        private readonly ClientSettings settings;
        private MemberDto me;
        private string password;            // 자동 재접속용 (메모리에만 보관)
        private int unreadMemo;
        private bool kicked, reconnecting, closingByUser;
        private string lastWhisperFrom;
        private readonly List<string> sentHistory = new List<string>();
        private int historyIndex;

        // 창이 닫힌 후 로그인 화면으로 돌아갈지 여부
        public bool ReturnToLogin { get; private set; }

        #region 컨트롤
        private readonly MenuStrip menu = new MenuStrip();
        private readonly ToolStripMenuItem mnuShowTime = new ToolStripMenuItem("시간 표시") { CheckOnClick = true };
        private readonly ToolStripMenuItem mnuSound = new ToolStripMenuItem("알림음") { CheckOnClick = true };
        private readonly ToolStripMenuItem mnuReconnect = new ToolStripMenuItem("자동 재접속") { CheckOnClick = true };
        private readonly TabControl tabs = new TabControl { Dock = DockStyle.Fill };
        private readonly TabPage tabChat = new TabPage("채팅");
        private readonly TabPage tabMembers = new TabPage("회원 검색");
        private readonly TabPage tabMemo = new TabPage("쪽지함");

        // 채팅
        private readonly RichTextBox rtbChat = new RichTextBox { Dock = DockStyle.Fill, ReadOnly = true, BackColor = Color.White, Font = new Font("맑은 고딕", 10F), DetectUrls = false };
        private readonly ComboBox cboTarget = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 110, Dock = DockStyle.Left };
        private readonly TextBox txtMessage = new TextBox { Dock = DockStyle.Fill, MaxLength = Protocol.MaxChatLength, Font = new Font("맑은 고딕", 10F) };
        private readonly Button btnSend = new Button { Text = "전송", Width = 70, Dock = DockStyle.Right };
        private readonly ListBox lstUsers = new ListBox { Dock = DockStyle.Fill, IntegralHeight = false, DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 };
        private readonly Label lblUsers = new Label { Dock = DockStyle.Top, Height = 24, TextAlign = ContentAlignment.MiddleLeft, Font = new Font("맑은 고딕", 9F, FontStyle.Bold) };

        // 회원 검색
        private readonly ComboBox cboField = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 90 };
        private readonly TextBox txtKeyword = new TextBox { Width = 180, MaxLength = 30 };
        private readonly CheckBox chkOnline = new CheckBox { Text = "접속자만", AutoSize = true, Padding = new Padding(0, 4, 0, 0) };
        private readonly Button btnSearch = Ui.Button("검색", 70);
        private readonly Label lblMemberCount = new Label { AutoSize = true, Padding = new Padding(8, 7, 0, 0) };
        private readonly DataGridView dgvMembers = new DataGridView();
        private readonly Button btnMemberInfo = Ui.Button("상세 정보");
        private readonly Button btnMemberMemo = Ui.Button("쪽지 보내기");
        private readonly Button btnMemberWhisper = Ui.Button("귓속말");

        // 쪽지
        private readonly RadioButton rdoInbox = new RadioButton { Text = "받은 쪽지함", AutoSize = true, Checked = true, Padding = new Padding(0, 4, 0, 0) };
        private readonly RadioButton rdoSent = new RadioButton { Text = "보낸 쪽지함", AutoSize = true, Padding = new Padding(0, 4, 0, 0) };
        private readonly Button btnMemoRefresh = Ui.Button("새로고침", 80);
        private readonly Button btnMemoWrite = Ui.Button("쪽지 쓰기", 80);
        private readonly Button btnMemoRead = Ui.Button("읽기", 70);
        private readonly Button btnMemoDelete = Ui.Button("삭제", 70);
        private readonly ListView lvMemos = new ListView { Dock = DockStyle.Fill, View = View.Details, FullRowSelect = true, GridLines = true, HideSelection = false };

        private readonly StatusStrip status = new StatusStrip();
        private readonly ToolStripStatusLabel lblConn = new ToolStripStatusLabel();
        private readonly ToolStripStatusLabel lblMe = new ToolStripStatusLabel { Spring = true, TextAlign = ContentAlignment.MiddleLeft };
        private readonly ToolStripStatusLabel lblPing = new ToolStripStatusLabel();
        private readonly Timer pingTimer = new Timer { Interval = 2000 };
        private readonly Timer flashTimer = new Timer { Interval = 600 };
        #endregion

        public MainForm(NetClient net, ClientSettings settings, LoginAck login, string password)
        {
            this.net = net;
            this.settings = settings;
            this.me = login.Me;
            this.password = password;
            this.unreadMemo = login.UnreadMemo;

            BuildUi();
            net.Received += OnReceived;
            HandleCreated += (s, e) => net.SetOwner(this);
            net.Disconnected += OnDisconnected;

            AppendSystem(string.Format("{0}  (서버 시각 {1})", login.Message, login.ServerTime), Color.SeaGreen);
            AppendSystem("명령어 도움말은 /help 를 입력하세요.", Color.Gray);
            if (unreadMemo > 0)
                AppendSystem(string.Format("읽지 않은 쪽지가 {0}개 있습니다.", unreadMemo), Color.DarkOrange);
            UpdateTitle();
            SetConnected(true);
        }

        #region 화면 구성
        private void BuildUi()
        {
            Text = "Async Chat";
            Font = Ui.DefaultFont;
            ClientSize = new Size(880, 600);
            MinimumSize = new Size(700, 480);
            StartPosition = FormStartPosition.CenterScreen;

            // 메뉴
            ToolStripMenuItem file = new ToolStripMenuItem("파일(&F)");
            file.DropDownItems.Add("대화 내용 저장", null, (s, e) => SaveChat());
            file.DropDownItems.Add("대화 내용 지우기", null, (s, e) => rtbChat.Clear());
            file.DropDownItems.Add(new ToolStripSeparator());
            file.DropDownItems.Add("로그아웃", null, async (s, e) => await LogoutAsync());
            file.DropDownItems.Add("종료", null, (s, e) => Close());
            ToolStripMenuItem member = new ToolStripMenuItem("회원(&M)");
            member.DropDownItems.Add("내 정보", null, (s, e) => ShowProfile(me));
            member.DropDownItems.Add("쪽지 쓰기", null, (s, e) => WriteMemo(null));
            ToolStripMenuItem option = new ToolStripMenuItem("설정(&O)");
            option.DropDownItems.AddRange(new ToolStripItem[] { mnuShowTime, mnuSound, mnuReconnect });
            ToolStripMenuItem help = new ToolStripMenuItem("도움말(&H)");
            help.DropDownItems.Add("명령어", null, (s, e) => ShowHelp());
            menu.Items.AddRange(new ToolStripItem[] { file, member, option, help });
            mnuShowTime.Checked = settings.ShowTime;
            mnuSound.Checked = settings.Sound;
            mnuReconnect.Checked = settings.AutoReconnect;
            mnuShowTime.CheckedChanged += (s, e) => { settings.ShowTime = mnuShowTime.Checked; settings.Save(); };
            mnuSound.CheckedChanged += (s, e) => { settings.Sound = mnuSound.Checked; settings.Save(); };
            mnuReconnect.CheckedChanged += (s, e) => { settings.AutoReconnect = mnuReconnect.Checked; settings.Save(); };

            BuildChatTab();
            BuildMemberTab();
            BuildMemoTab();
            tabs.TabPages.AddRange(new[] { tabChat, tabMembers, tabMemo });
            tabs.SelectedIndexChanged += async (s, e) =>
            {
                if (tabs.SelectedTab == tabMemo) await LoadMemosAsync();
                else if (tabs.SelectedTab == tabMembers && dgvMembers.Rows.Count == 0) await SearchMembersAsync();
                else if (tabs.SelectedTab == tabChat) txtMessage.Focus();
            };

            status.Items.AddRange(new ToolStripItem[] { lblConn, lblMe, lblPing });

            Controls.Add(tabs);
            Controls.Add(status);
            Controls.Add(menu);
            MainMenuStrip = menu;

            pingTimer.Tick += (s, e) => lblPing.Text = net.IsConnected ? string.Format("Ping {0}ms", net.LastPingMs) : "";
            pingTimer.Start();
            flashTimer.Tick += (s, e) => { if (ContainsFocus) { flashTimer.Stop(); UpdateTitle(); } else Text = Text.StartsWith("★") ? Text.Substring(2) : "★ " + Text; };

            FormClosing += MainForm_FormClosing;
            Shown += (s, e) => txtMessage.Focus();
        }

        private void BuildChatTab()
        {
            SplitContainer split = new SplitContainer { Dock = DockStyle.Fill, FixedPanel = FixedPanel.Panel2 };
            Panel input = new Panel { Dock = DockStyle.Bottom, Height = 30, Padding = new Padding(0, 3, 0, 0) };
            input.Controls.Add(txtMessage);
            input.Controls.Add(btnSend);
            input.Controls.Add(cboTarget);
            split.Panel1.Controls.Add(rtbChat);
            split.Panel1.Controls.Add(input);
            split.Panel2.Controls.Add(lstUsers);
            split.Panel2.Controls.Add(lblUsers);
            tabChat.Controls.Add(split);
            tabChat.Padding = new Padding(4);
            tabChat.HandleCreated += (s, e) => split.SplitterDistance = Math.Max(100, split.Width - 190);

            cboTarget.Items.Add("전체");
            cboTarget.SelectedIndex = 0;

            ContextMenuStrip ctx = new ContextMenuStrip();
            ctx.Items.Add("귓속말", null, (s, e) => WhisperTo(SelectedUser()));
            ctx.Items.Add("쪽지 보내기", null, (s, e) => WriteMemo(SelectedUser() == null ? null : SelectedUser().Id));
            ctx.Items.Add("정보 보기", null, async (s, e) => { if (SelectedUser() != null) await ShowMemberAsync(SelectedUser().Id); });
            lstUsers.ContextMenuStrip = ctx;
            lstUsers.MouseDown += (s, e) => { int i = lstUsers.IndexFromPoint(e.Location); if (i >= 0) lstUsers.SelectedIndex = i; };
            lstUsers.DoubleClick += (s, e) => WhisperTo(SelectedUser());
            lstUsers.DrawItem += lstUsers_DrawItem;

            btnSend.Click += async (s, e) => await SendMessageAsync();
            txtMessage.KeyDown += txtMessage_KeyDown;
        }

        private void BuildMemberTab()
        {
            FlowLayoutPanel top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 36, Padding = new Padding(2, 4, 0, 0) };
            cboField.Items.AddRange(new object[] { "전체", "아이디", "이름", "이메일", "전화번호" });
            cboField.SelectedIndex = 0;
            top.Controls.AddRange(new Control[] { cboField, txtKeyword, chkOnline, btnSearch, lblMemberCount });

            dgvMembers.Dock = DockStyle.Fill;
            dgvMembers.ReadOnly = true;
            dgvMembers.AllowUserToAddRows = false;
            dgvMembers.AllowUserToResizeRows = false;
            dgvMembers.RowHeadersVisible = false;
            dgvMembers.MultiSelect = false;
            dgvMembers.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
            dgvMembers.AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill;
            dgvMembers.BackgroundColor = Color.White;
            foreach (string h in new[] { "아이디", "이름", "이메일", "전화번호", "나이", "등급", "가입일", "최근 로그인", "상태" })
                dgvMembers.Columns.Add(h, h);

            tabMembers.Controls.Add(dgvMembers);
            tabMembers.Controls.Add(top);
            tabMembers.Controls.Add(Ui.ButtonBar(btnMemberWhisper, btnMemberMemo, btnMemberInfo));
            tabMembers.Padding = new Padding(4);

            btnSearch.Click += async (s, e) => await SearchMembersAsync();
            txtKeyword.KeyDown += async (s, e) => { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; await SearchMembersAsync(); } };
            chkOnline.CheckedChanged += async (s, e) => await SearchMembersAsync();
            dgvMembers.CellDoubleClick += async (s, e) => { if (e.RowIndex >= 0) await ShowSelectedMemberAsync(); };
            btnMemberInfo.Click += async (s, e) => await ShowSelectedMemberAsync();
            btnMemberMemo.Click += (s, e) => { MemberDto m = SelectedMember(); if (m != null) WriteMemo(m.Id); };
            btnMemberWhisper.Click += (s, e) => { MemberDto m = SelectedMember(); if (m != null) WhisperTo(m); };
        }

        private void BuildMemoTab()
        {
            FlowLayoutPanel top = new FlowLayoutPanel { Dock = DockStyle.Top, Height = 36, Padding = new Padding(2, 4, 0, 0) };
            top.Controls.AddRange(new Control[] { rdoInbox, rdoSent, btnMemoRefresh, btnMemoWrite, btnMemoRead, btnMemoDelete });

            lvMemos.Columns.Add("상태", 60);
            lvMemos.Columns.Add("보낸 사람", 110);
            lvMemos.Columns.Add("제목", 380);
            lvMemos.Columns.Add("시각", 140);
            tabMemo.Controls.Add(lvMemos);
            tabMemo.Controls.Add(top);
            tabMemo.Padding = new Padding(4);

            rdoInbox.CheckedChanged += async (s, e) => { if (rdoInbox.Checked) await LoadMemosAsync(); };
            rdoSent.CheckedChanged += async (s, e) => { if (rdoSent.Checked) await LoadMemosAsync(); };
            btnMemoRefresh.Click += async (s, e) => await LoadMemosAsync();
            btnMemoWrite.Click += (s, e) => WriteMemo(null);
            btnMemoRead.Click += async (s, e) => await ReadSelectedMemoAsync();
            lvMemos.DoubleClick += async (s, e) => await ReadSelectedMemoAsync();
            btnMemoDelete.Click += async (s, e) => await DeleteSelectedMemoAsync();
            lvMemos.KeyDown += async (s, e) => { if (e.KeyCode == Keys.Delete) await DeleteSelectedMemoAsync(); };
        }

        private void UpdateTitle()
        {
            Text = string.Format("Async Chat - {0}({1}) [{2}]", me.Name, me.Id, GradeText.Of(me.Grade));
            tabMemo.Text = unreadMemo > 0 ? string.Format("쪽지함 ({0})", unreadMemo) : "쪽지함";
            lblMe.Text = string.Format("{0}({1}) / {2}", me.Name, me.Id, GradeText.Of(me.Grade));
        }

        private void SetConnected(bool connected)
        {
            lblConn.Text = connected ? string.Format("● {0}:{1}", net.Host, net.Port) : "○ 연결 끊김";
            lblConn.ForeColor = connected ? Color.Green : Color.Firebrick;
            txtMessage.Enabled = btnSend.Enabled = connected;
            btnSearch.Enabled = btnMemoRefresh.Enabled = btnMemoWrite.Enabled = connected;
        }

        private void Flash()
        {
            if (!ContainsFocus && !flashTimer.Enabled) flashTimer.Start();
        }
        #endregion

        #region 채팅 출력
        private void Append(string text, Color color, bool bold = false)
        {
            rtbChat.SelectionStart = rtbChat.TextLength;
            rtbChat.SelectionLength = 0;
            rtbChat.SelectionColor = color;
            rtbChat.SelectionFont = new Font(rtbChat.Font, bold ? FontStyle.Bold : FontStyle.Regular);
            rtbChat.AppendText(text);
        }

        private void AppendLine(string time, string prefix, Color prefixColor, string text, Color textColor, bool bold = false)
        {
            if (rtbChat.TextLength > 0) rtbChat.AppendText("\n");
            if (mnuShowTime.Checked && !string.IsNullOrEmpty(time)) Append("[" + time + "] ", Color.Gray);
            if (!string.IsNullOrEmpty(prefix)) Append(prefix, prefixColor, true);
            Append(text, textColor, bold);
            rtbChat.ScrollToCaret();
        }

        private void AppendSystem(string text, Color color)
        {
            AppendLine(DateTime.Now.ToString("HH:mm:ss"), "", color, "※ " + text, color);
        }
        #endregion

        #region 수신 처리
        private void OnReceived(Envelope env)
        {
            try
            {
                switch (env.Type)
                {
                    case PacketType.Chat:
                    {
                        ChatDto c = env.Body<ChatDto>();
                        bool mine = c.From == me.Id;
                        AppendLine(c.Time, string.Format("{0} : ", c.FromName), mine ? Color.SteelBlue : Color.Black, c.Text, Color.Black);
                        if (!mine) Flash();
                        break;
                    }
                    case PacketType.Whisper:
                    {
                        ChatDto c = env.Body<ChatDto>();
                        if (c.From == me.Id)
                            AppendLine(c.Time, string.Format("[귓속말 보냄: {0}] ", c.To), Color.MediumVioletRed, c.Text, Color.MediumVioletRed);
                        else
                        {
                            lastWhisperFrom = c.From;
                            AppendLine(c.Time, string.Format("[귓속말 받음: {0}({1})] ", c.FromName, c.From), Color.MediumVioletRed, c.Text, Color.MediumVioletRed);
                            if (mnuSound.Checked) SystemSounds.Asterisk.Play();
                            Flash();
                        }
                        break;
                    }
                    case PacketType.Notice:
                    {
                        ChatDto c = env.Body<ChatDto>();
                        AppendLine(c.Time, "[공지] ", Color.Red, c.Text, Color.Red, true);
                        if (mnuSound.Checked) SystemSounds.Exclamation.Play();
                        Flash();
                        break;
                    }
                    case PacketType.System:
                    {
                        ChatDto c = env.Body<ChatDto>();
                        AppendLine(c.Time, "", Color.Gray, "※ " + c.Text, Color.Gray);
                        break;
                    }
                    case PacketType.UserList:
                        UpdateUserList(env.Body<UserListDto>().Users);
                        break;
                    case PacketType.MemoArrived:
                    {
                        MemoDto m = env.Body<MemoDto>();
                        unreadMemo++;
                        UpdateTitle();
                        AppendSystem(string.Format("새 쪽지가 도착했습니다. ({0} : {1})", m.From, m.Title), Color.DarkOrange);
                        if (mnuSound.Checked) SystemSounds.Asterisk.Play();
                        Flash();
                        if (tabs.SelectedTab == tabMemo && rdoInbox.Checked) BeginInvoke((Action)(async () => await LoadMemosAsync()));
                        break;
                    }
                    case PacketType.MemberInfo:
                    {
                        // 내 정보가 (관리자 또는 본인에 의해) 변경됨
                        MemberDto m = env.Body<MemberDto>();
                        if (m.Id == me.Id) { me = m; UpdateTitle(); }
                        break;
                    }
                    case PacketType.Kicked:
                    {
                        kicked = true;
                        string reason = env.Body<ResultDto>().Message;
                        AppendSystem("연결 종료 : " + reason, Color.Red);
                        MessageBox.Show(this, reason, "연결 종료", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                        ReturnToLogin = true;
                        closingByUser = true;
                        Close();
                        break;
                    }
                    case PacketType.Result:
                    {
                        // 응답 번호가 없는 요청(채팅 등)의 실패 응답
                        ResultDto r = env.Body<ResultDto>();
                        if (!r.Ok) AppendSystem(r.Message, Color.Firebrick);
                        break;
                    }
                }
            }
            catch (FormatException ex)
            {
                AppendSystem("잘못된 패킷 수신 : " + ex.Message, Color.Firebrick);
            }
        }

        private void UpdateUserList(List<MemberDto> users)
        {
            object selected = lstUsers.SelectedItem;
            string target = cboTarget.SelectedItem as string;

            lstUsers.BeginUpdate();
            lstUsers.Items.Clear();
            foreach (MemberDto u in users) lstUsers.Items.Add(u);
            lstUsers.EndUpdate();
            lblUsers.Text = string.Format(" 접속자 ({0}명)", users.Count);

            cboTarget.Items.Clear();
            cboTarget.Items.Add("전체");
            foreach (MemberDto u in users.Where(x => x.Id != me.Id)) cboTarget.Items.Add(u.Id);
            cboTarget.SelectedItem = target != null && cboTarget.Items.Contains(target) ? target : "전체";
        }

        private void lstUsers_DrawItem(object sender, DrawItemEventArgs e)
        {
            if (e.Index < 0) return;
            MemberDto u = (MemberDto)lstUsers.Items[e.Index];
            e.DrawBackground();
            Color color = (e.State & DrawItemState.Selected) != 0 ? SystemColors.HighlightText
                        : u.Grade == Grade.Admin ? Color.Purple : u.Grade == Grade.Vip ? Color.DarkGoldenrod : Color.Black;
            string icon = u.Grade == Grade.Admin ? "★ " : u.Grade == Grade.Vip ? "◆ " : "● ";
            string text = icon + u.Name + " (" + u.Id + ")" + (u.Id == me.Id ? " - 나" : "");
            TextRenderer.DrawText(e.Graphics, text, lstUsers.Font, new Point(e.Bounds.X + 4, e.Bounds.Y + 3), color);
            e.DrawFocusRectangle();
        }

        private MemberDto SelectedUser()
        {
            return lstUsers.SelectedItem as MemberDto;
        }
        #endregion

        #region 채팅 입력 / 명령어
        private void txtMessage_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter)
            {
                e.SuppressKeyPress = true;
                btnSend.PerformClick();
            }
            else if (e.KeyCode == Keys.Up && sentHistory.Count > 0)      // 이전에 보낸 메시지 불러오기
            {
                e.SuppressKeyPress = true;
                historyIndex = Math.Max(0, historyIndex - 1);
                txtMessage.Text = sentHistory[historyIndex];
                txtMessage.SelectionStart = txtMessage.TextLength;
            }
            else if (e.KeyCode == Keys.Down && sentHistory.Count > 0)
            {
                e.SuppressKeyPress = true;
                historyIndex = Math.Min(sentHistory.Count, historyIndex + 1);
                txtMessage.Text = historyIndex < sentHistory.Count ? sentHistory[historyIndex] : "";
                txtMessage.SelectionStart = txtMessage.TextLength;
            }
        }

        private async Task SendMessageAsync()
        {
            string text = Validator.Clean(txtMessage.Text);
            if (text.Length == 0) return;

            sentHistory.Add(text);
            if (sentHistory.Count > 50) sentHistory.RemoveAt(0);
            historyIndex = sentHistory.Count;
            txtMessage.Clear();

            if (text.StartsWith("/"))
            {
                await RunCommandAsync(text);
                return;
            }

            string err = Validator.Chat(text, Protocol.MaxChatLength);
            if (err != null) { AppendSystem(err, Color.Firebrick); return; }

            string target = cboTarget.SelectedItem as string;
            if (target != null && target != "전체")
                await SendWhisperAsync(target, text);
            else
                await SendSafeAsync(PacketType.Chat, new ChatDto { Text = text });
        }

        private async Task SendSafeAsync<T>(PacketType type, T body)
        {
            try { await net.SendAsync(type, body); }
            catch (Exception ex) { AppendSystem(Ui.Describe(ex), Color.Firebrick); }
        }

        private Task SendWhisperAsync(string to, string text)
        {
            if (to == me.Id) { AppendSystem("자기 자신에게는 귓속말을 보낼 수 없습니다.", Color.Firebrick); return Task.FromResult(0); }
            return SendSafeAsync(PacketType.Whisper, new ChatDto { To = to, Text = text });
        }

        private async Task RunCommandAsync(string line)
        {
            string[] p = line.Split(new[] { ' ' }, 3, StringSplitOptions.RemoveEmptyEntries);
            string cmd = p[0].ToLower();
            switch (cmd)
            {
                case "/help": case "/?":
                    ShowHelp();
                    break;
                case "/w":
                    if (p.Length < 3) { AppendSystem("사용법 : /w 아이디 내용", Color.Gray); break; }
                    await SendWhisperAsync(p[1], line.Substring(line.IndexOf(p[1], 2) + p[1].Length).Trim());
                    break;
                case "/r":
                    if (lastWhisperFrom == null) { AppendSystem("답장할 귓속말이 없습니다.", Color.Gray); break; }
                    if (p.Length < 2) { AppendSystem("사용법 : /r 내용", Color.Gray); break; }
                    await SendWhisperAsync(lastWhisperFrom, line.Substring(2).Trim());
                    break;
                case "/memo":
                    WriteMemo(p.Length > 1 ? p[1] : null);
                    break;
                case "/info":
                    await ShowMemberAsync(p.Length > 1 ? p[1] : me.Id);
                    break;
                case "/clear":
                    rtbChat.Clear();
                    break;
                case "/save":
                    SaveChat();
                    break;
                case "/ping":
                    AppendSystem(string.Format("Ping : {0}ms", net.LastPingMs), Color.Gray);
                    break;
                case "/users":
                    AppendSystem("접속자 : " + string.Join(", ", lstUsers.Items.Cast<MemberDto>().Select(u => u.ToString())), Color.Gray);
                    break;
                default:
                    AppendSystem("알 수 없는 명령어입니다. /help 를 입력하세요.", Color.Firebrick);
                    break;
            }
        }

        private void ShowHelp()
        {
            AppendSystem("명령어 목록", Color.DarkCyan);
            foreach (string s in new[]
            {
                "/w 아이디 내용   : 귓속말",
                "/r 내용          : 마지막 귓속말에 답장",
                "/memo [아이디]   : 쪽지 쓰기",
                "/info [아이디]   : 회원 정보 보기",
                "/users           : 접속자 목록",
                "/ping            : 서버 응답 시간",
                "/clear  /save    : 대화 지우기 / 저장",
                "↑ ↓              : 이전에 보낸 메시지",
            })
                AppendLine(null, "", Color.DarkCyan, "   " + s, Color.DarkCyan);
        }

        private void WhisperTo(MemberDto u)
        {
            if (u == null || u.Id == me.Id) return;
            if (!u.Online && !lstUsers.Items.Cast<MemberDto>().Any(x => x.Id == u.Id))
            {
                AppendSystem(u.Id + "님은 접속 중이 아닙니다. 쪽지를 이용하세요.", Color.Gray);
                return;
            }
            tabs.SelectedTab = tabChat;
            if (!cboTarget.Items.Contains(u.Id)) cboTarget.Items.Add(u.Id);
            cboTarget.SelectedItem = u.Id;
            txtMessage.Focus();
        }

        private void SaveChat()
        {
            using (SaveFileDialog dlg = new SaveFileDialog { Filter = "텍스트 파일|*.txt|서식 있는 문서|*.rtf", FileName = "chat_" + DateTime.Now.ToString("yyyyMMdd_HHmmss") })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK) return;
                try
                {
                    if (dlg.FilterIndex == 2) rtbChat.SaveFile(dlg.FileName, RichTextBoxStreamType.RichText);
                    else File.WriteAllText(dlg.FileName, rtbChat.Text.Replace("\n", "\r\n"), Encoding.UTF8);
                    AppendSystem("대화 내용을 저장했습니다 : " + dlg.FileName, Color.Gray);
                }
                catch (Exception ex) { Ui.Error(this, ex, "저장 실패"); }
            }
        }
        #endregion

        #region 회원 검색
        private async Task SearchMembersAsync()
        {
            if (!net.IsConnected) return;
            btnSearch.Enabled = false;
            try
            {
                MemberListAck ack = await net.CallAsync<MemberSearchReq, MemberListAck>(PacketType.MemberSearch, new MemberSearchReq
                {
                    Field = (SearchField)cboField.SelectedIndex, Keyword = txtKeyword.Text.Trim(), OnlineOnly = chkOnline.Checked
                });

                dgvMembers.Rows.Clear();
                foreach (MemberDto m in ack.Members)
                {
                    int i = dgvMembers.Rows.Add(m.Id, m.Name, m.Email, m.Phone, m.Age > 0 ? m.Age.ToString() : "",
                                                GradeText.Of(m.Grade), m.JoinDate, m.LastLogin, m.Online ? "● 접속" : "");
                    dgvMembers.Rows[i].Tag = m;
                    if (m.Online) dgvMembers.Rows[i].Cells[8].Style.ForeColor = Color.Green;
                    if (m.Id == me.Id) dgvMembers.Rows[i].DefaultCellStyle.BackColor = Color.AliceBlue;
                }
                lblMemberCount.Text = string.Format("검색 결과 {0}명 / 전체 회원 {1}명", ack.Members.Count, ack.Total);
            }
            catch (Exception ex) { Ui.Error(this, ex, "회원 검색 실패"); }
            finally { btnSearch.Enabled = net.IsConnected; }
        }

        private MemberDto SelectedMember()
        {
            if (dgvMembers.CurrentRow == null) { Ui.Warn(this, "회원을 선택하세요.", "알림"); return null; }
            return dgvMembers.CurrentRow.Tag as MemberDto;
        }

        private async Task ShowSelectedMemberAsync()
        {
            MemberDto m = SelectedMember();
            if (m != null) await ShowMemberAsync(m.Id);
        }

        // 서버에서 최신 정보를 받아 상세 화면 표시
        private async Task ShowMemberAsync(string id)
        {
            try
            {
                MemberDto m = await net.CallAsync<MemberInfoReq, MemberDto>(PacketType.MemberInfo, new MemberInfoReq { Id = id });
                ShowProfile(m);
            }
            catch (Exception ex) { Ui.Error(this, ex, "회원 정보"); }
        }

        private void ShowProfile(MemberDto m)
        {
            bool isMe = m.Id == me.Id;
            bool editable = isMe || me.Grade == Grade.Admin;
            using (ProfileForm f = new ProfileForm(net, m, editable, isMe))
            {
                DialogResult r = f.ShowDialog(this);
                if (f.PasswordChanged != null) password = f.PasswordChanged;
                if (f.Withdrawn)
                {
                    ReturnToLogin = true;
                    closingByUser = true;
                    Close();
                    return;
                }
                if (r == DialogResult.OK && tabs.SelectedTab == tabMembers)
                    BeginInvoke((Action)(async () => await SearchMembersAsync()));
            }
        }
        #endregion

        #region 쪽지
        private void WriteMemo(string to, string title = "")
        {
            using (MemoForm f = new MemoForm(net, to, title))
            {
                if (f.ShowDialog(this) == DialogResult.OK && tabs.SelectedTab == tabMemo && rdoSent.Checked)
                    BeginInvoke((Action)(async () => await LoadMemosAsync()));
            }
        }

        private async Task LoadMemosAsync()
        {
            if (!net.IsConnected) return;
            bool sent = rdoSent.Checked;
            try
            {
                MemoListAck ack = await net.CallAsync<MemoListReq, MemoListAck>(PacketType.MemoList, new MemoListReq { Sent = sent });
                lvMemos.Columns[1].Text = sent ? "받는 사람" : "보낸 사람";
                lvMemos.BeginUpdate();
                lvMemos.Items.Clear();
                foreach (MemoDto m in ack.Memos)
                {
                    ListViewItem item = new ListViewItem(m.Read ? "읽음" : "안읽음");
                    item.SubItems.Add(sent ? m.To : m.From);
                    item.SubItems.Add(m.Title);
                    item.SubItems.Add(m.Time);
                    item.Tag = m;
                    if (!m.Read) item.Font = new Font(lvMemos.Font, FontStyle.Bold);
                    lvMemos.Items.Add(item);
                }
                lvMemos.EndUpdate();

                if (!sent)
                {
                    unreadMemo = ack.Memos.Count(m => !m.Read);
                    UpdateTitle();
                }
            }
            catch (Exception ex) { Ui.Error(this, ex, "쪽지함"); }
        }

        private async Task ReadSelectedMemoAsync()
        {
            if (lvMemos.SelectedItems.Count == 0) return;
            MemoDto sel = (MemoDto)lvMemos.SelectedItems[0].Tag;
            bool sent = rdoSent.Checked;
            try
            {
                MemoDto memo = await net.CallAsync<MemoNoReq, MemoDto>(PacketType.MemoRead, new MemoNoReq { No = sel.No });
                bool reply;
                using (MemoForm f = new MemoForm(net, memo, sent))
                    reply = f.ShowDialog(this) == DialogResult.OK && f.ReplyRequested;

                if (!sent && !sel.Read) await LoadMemosAsync();      // 읽음 표시 갱신
                if (reply) WriteMemo(memo.From, memo.Title.StartsWith("RE:") ? memo.Title : "RE: " + memo.Title);
            }
            catch (Exception ex) { Ui.Error(this, ex, "쪽지 읽기"); }
        }

        private async Task DeleteSelectedMemoAsync()
        {
            if (lvMemos.SelectedItems.Count == 0) return;
            MemoDto sel = (MemoDto)lvMemos.SelectedItems[0].Tag;
            if (MessageBox.Show(this, string.Format("'{0}' 쪽지를 삭제할까요?", sel.Title), "쪽지 삭제",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                return;
            try
            {
                ResultDto r = await net.CallAsync<MemoNoReq, ResultDto>(PacketType.MemoDelete, new MemoNoReq { No = sel.No });
                if (!r.Ok) Ui.Warn(this, r.Message);
                await LoadMemosAsync();
            }
            catch (Exception ex) { Ui.Error(this, ex, "쪽지 삭제"); }
        }
        #endregion

        #region 연결 끊김 / 자동 재접속 / 종료
        private async void OnDisconnected(string reason, bool byUser)
        {
            if (byUser || kicked || closingByUser || reconnecting || IsDisposed) return;

            SetConnected(false);
            AppendSystem("서버와의 연결이 끊어졌습니다 : " + reason, Color.Firebrick);

            if (!mnuReconnect.Checked)
            {
                if (MessageBox.Show(this, reason + "\r\n\r\n다시 연결할까요?", "연결 끊김", MessageBoxButtons.YesNo, MessageBoxIcon.Warning) != DialogResult.Yes)
                {
                    ReturnToLogin = true;
                    closingByUser = true;
                    Close();
                    return;
                }
            }
            await ReconnectAsync();
        }

        // 지수 백오프(1,2,4,8,16초)로 재접속 후 자동 로그인
        private async Task ReconnectAsync()
        {
            reconnecting = true;
            try
            {
                for (int i = 1; i <= MaxReconnect; i++)
                {
                    int wait = 1 << (i - 1);
                    for (int sec = wait; sec > 0; sec--)
                    {
                        lblConn.Text = string.Format("○ 재접속 대기 {0}초 ({1}/{2})", sec, i, MaxReconnect);
                        await Task.Delay(1000);
                        if (IsDisposed) return;
                    }

                    lblConn.Text = string.Format("◐ 재접속 시도 중... ({0}/{1})", i, MaxReconnect);
                    try
                    {
                        await net.ConnectAsync(net.Host, net.Port);
                        LoginAck ack = await net.CallAsync<LoginReq, LoginAck>(PacketType.Login, new LoginReq { Id = me.Id, Password = password, Reconnect = true });
                        if (!ack.Ok)
                        {
                            // 비밀번호 변경, 계정 삭제 등 -> 재시도해도 소용 없음
                            MessageBox.Show(this, "자동 로그인 실패 : " + ack.Message, "재접속", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                            break;
                        }

                        me = ack.Me;
                        unreadMemo = ack.UnreadMemo;
                        UpdateTitle();
                        SetConnected(true);
                        AppendSystem("서버에 다시 연결되었습니다.", Color.SeaGreen);
                        return;
                    }
                    catch (Exception ex)
                    {
                        AppendSystem(string.Format("재접속 실패 ({0}/{1}) : {2}", i, MaxReconnect, Ui.Describe(ex)), Color.Gray);
                    }
                }

                if (IsDisposed) return;
                MessageBox.Show(this, "서버에 다시 연결할 수 없습니다.\r\n로그인 화면으로 돌아갑니다.", "연결 실패", MessageBoxButtons.OK, MessageBoxIcon.Error);
                ReturnToLogin = true;
                closingByUser = true;
                Close();
            }
            finally
            {
                reconnecting = false;
            }
        }

        private async Task LogoutAsync()
        {
            if (MessageBox.Show(this, "로그아웃 하시겠습니까?", "로그아웃", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                return;
            try
            {
                if (net.IsConnected)
                    await net.CallAsync<ResultDto, ResultDto>(PacketType.Logout, new ResultDto(), 2000);
            }
            catch (Exception) { }       // 로그아웃 응답 실패는 무시 (어차피 로그인 화면으로 이동)
            ReturnToLogin = true;
            closingByUser = true;
            Close();
        }

        private void MainForm_FormClosing(object sender, FormClosingEventArgs e)
        {
            if (!closingByUser && e.CloseReason == CloseReason.UserClosing &&
                MessageBox.Show(this, "프로그램을 종료하시겠습니까?", "종료", MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
            {
                e.Cancel = true;
                return;
            }
            closingByUser = true;
            pingTimer.Stop();
            flashTimer.Stop();
            net.Received -= OnReceived;
            net.Disconnected -= OnDisconnected;
            if (!ReturnToLogin) net.Close();
        }
        #endregion
    }
}
