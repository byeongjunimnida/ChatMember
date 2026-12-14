namespace ChatMember.Server.Forms
{
    partial class ServerForm
    {
        private System.ComponentModel.IContainer components = null;

        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
                components.Dispose();
            base.Dispose(disposing);
        }

        #region Windows Form 디자이너에서 생성한 코드
        private void InitializeComponent()
        {
            this.components = new System.ComponentModel.Container();
            this.pnlTop = new System.Windows.Forms.Panel();
            this.lblPort = new System.Windows.Forms.Label();
            this.txtPort = new System.Windows.Forms.TextBox();
            this.btnStart = new System.Windows.Forms.Button();
            this.btnStop = new System.Windows.Forms.Button();
            this.lblState = new System.Windows.Forms.Label();
            this.tabMain = new System.Windows.Forms.TabControl();
            this.tabLog = new System.Windows.Forms.TabPage();
            this.rtbLog = new System.Windows.Forms.RichTextBox();
            this.pnlLogBottom = new System.Windows.Forms.Panel();
            this.lblNotice = new System.Windows.Forms.Label();
            this.txtNotice = new System.Windows.Forms.TextBox();
            this.btnNotice = new System.Windows.Forms.Button();
            this.chkAutoScroll = new System.Windows.Forms.CheckBox();
            this.chkShowChat = new System.Windows.Forms.CheckBox();
            this.btnSaveLog = new System.Windows.Forms.Button();
            this.btnClearLog = new System.Windows.Forms.Button();
            this.tabSessions = new System.Windows.Forms.TabPage();
            this.lvSessions = new System.Windows.Forms.ListView();
            this.pnlSessionBottom = new System.Windows.Forms.Panel();
            this.lblKick = new System.Windows.Forms.Label();
            this.txtKickReason = new System.Windows.Forms.TextBox();
            this.btnKick = new System.Windows.Forms.Button();
            this.tabMembers = new System.Windows.Forms.TabPage();
            this.dgvMembers = new System.Windows.Forms.DataGridView();
            this.pnlMemberTop = new System.Windows.Forms.Panel();
            this.cboField = new System.Windows.Forms.ComboBox();
            this.txtSearch = new System.Windows.Forms.TextBox();
            this.btnSearch = new System.Windows.Forms.Button();
            this.btnAll = new System.Windows.Forms.Button();
            this.lblMemberCount = new System.Windows.Forms.Label();
            this.pnlMemberBottom = new System.Windows.Forms.Panel();
            this.btnAdd = new System.Windows.Forms.Button();
            this.btnEdit = new System.Windows.Forms.Button();
            this.btnDelete = new System.Windows.Forms.Button();
            this.btnUnlock = new System.Windows.Forms.Button();
            this.btnExport = new System.Windows.Forms.Button();
            this.statusStrip = new System.Windows.Forms.StatusStrip();
            this.lblStats = new System.Windows.Forms.ToolStripStatusLabel();
            this.uiTimer = new System.Windows.Forms.Timer(this.components);
            this.pnlTop.SuspendLayout();
            this.tabMain.SuspendLayout();
            this.tabLog.SuspendLayout();
            this.pnlLogBottom.SuspendLayout();
            this.tabSessions.SuspendLayout();
            this.pnlSessionBottom.SuspendLayout();
            this.tabMembers.SuspendLayout();
            ((System.ComponentModel.ISupportInitialize)(this.dgvMembers)).BeginInit();
            this.pnlMemberTop.SuspendLayout();
            this.pnlMemberBottom.SuspendLayout();
            this.statusStrip.SuspendLayout();
            this.SuspendLayout();
            //
            // pnlTop
            //
            this.pnlTop.Controls.Add(this.lblPort);
            this.pnlTop.Controls.Add(this.txtPort);
            this.pnlTop.Controls.Add(this.btnStart);
            this.pnlTop.Controls.Add(this.btnStop);
            this.pnlTop.Controls.Add(this.lblState);
            this.pnlTop.Dock = System.Windows.Forms.DockStyle.Top;
            this.pnlTop.Name = "pnlTop";
            this.pnlTop.Size = new System.Drawing.Size(884, 46);
            this.lblPort.AutoSize = true;
            this.lblPort.Location = new System.Drawing.Point(12, 15);
            this.lblPort.Text = "포트";
            this.txtPort.Location = new System.Drawing.Point(50, 11);
            this.txtPort.MaxLength = 5;
            this.txtPort.Name = "txtPort";
            this.txtPort.Size = new System.Drawing.Size(70, 23);
            this.btnStart.Location = new System.Drawing.Point(130, 9);
            this.btnStart.Name = "btnStart";
            this.btnStart.Size = new System.Drawing.Size(85, 28);
            this.btnStart.Text = "서버 시작";
            this.btnStart.Click += new System.EventHandler(this.btnStart_Click);
            this.btnStop.Location = new System.Drawing.Point(220, 9);
            this.btnStop.Name = "btnStop";
            this.btnStop.Size = new System.Drawing.Size(85, 28);
            this.btnStop.Text = "서버 중지";
            this.btnStop.Click += new System.EventHandler(this.btnStop_Click);
            this.lblState.AutoSize = true;
            this.lblState.Font = new System.Drawing.Font("맑은 고딕", 10F, System.Drawing.FontStyle.Bold);
            this.lblState.Location = new System.Drawing.Point(320, 13);
            this.lblState.Name = "lblState";
            //
            // tabMain
            //
            this.tabMain.Controls.Add(this.tabLog);
            this.tabMain.Controls.Add(this.tabSessions);
            this.tabMain.Controls.Add(this.tabMembers);
            this.tabMain.Dock = System.Windows.Forms.DockStyle.Fill;
            this.tabMain.Name = "tabMain";
            //
            // tabLog
            //
            this.tabLog.Controls.Add(this.rtbLog);
            this.tabLog.Controls.Add(this.pnlLogBottom);
            this.tabLog.Padding = new System.Windows.Forms.Padding(3);
            this.tabLog.Text = "로그";
            this.rtbLog.BackColor = System.Drawing.Color.White;
            this.rtbLog.Dock = System.Windows.Forms.DockStyle.Fill;
            this.rtbLog.Font = new System.Drawing.Font("Consolas", 9.5F);
            this.rtbLog.Name = "rtbLog";
            this.rtbLog.ReadOnly = true;
            this.pnlLogBottom.Controls.Add(this.lblNotice);
            this.pnlLogBottom.Controls.Add(this.txtNotice);
            this.pnlLogBottom.Controls.Add(this.btnNotice);
            this.pnlLogBottom.Controls.Add(this.chkAutoScroll);
            this.pnlLogBottom.Controls.Add(this.chkShowChat);
            this.pnlLogBottom.Controls.Add(this.btnSaveLog);
            this.pnlLogBottom.Controls.Add(this.btnClearLog);
            this.pnlLogBottom.Dock = System.Windows.Forms.DockStyle.Bottom;
            this.pnlLogBottom.Size = new System.Drawing.Size(870, 72);
            this.lblNotice.AutoSize = true;
            this.lblNotice.Location = new System.Drawing.Point(6, 12);
            this.lblNotice.Text = "공지";
            this.txtNotice.Anchor = ((System.Windows.Forms.AnchorStyles)(((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Left) | System.Windows.Forms.AnchorStyles.Right)));
            this.txtNotice.Location = new System.Drawing.Point(44, 8);
            this.txtNotice.MaxLength = 300;
            this.txtNotice.Name = "txtNotice";
            this.txtNotice.Size = new System.Drawing.Size(720, 23);
            this.txtNotice.KeyDown += new System.Windows.Forms.KeyEventHandler(this.txtNotice_KeyDown);
            this.btnNotice.Anchor = ((System.Windows.Forms.AnchorStyles)((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Right)));
            this.btnNotice.Location = new System.Drawing.Point(772, 6);
            this.btnNotice.Name = "btnNotice";
            this.btnNotice.Size = new System.Drawing.Size(90, 27);
            this.btnNotice.Text = "공지 전송";
            this.btnNotice.Click += new System.EventHandler(this.btnNotice_Click);
            this.chkAutoScroll.AutoSize = true;
            this.chkAutoScroll.Checked = true;
            this.chkAutoScroll.Location = new System.Drawing.Point(8, 44);
            this.chkAutoScroll.Text = "자동 스크롤";
            this.chkShowChat.AutoSize = true;
            this.chkShowChat.Checked = true;
            this.chkShowChat.Location = new System.Drawing.Point(110, 44);
            this.chkShowChat.Text = "채팅 내용 표시";
            this.btnSaveLog.Anchor = ((System.Windows.Forms.AnchorStyles)((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Right)));
            this.btnSaveLog.Location = new System.Drawing.Point(676, 39);
            this.btnSaveLog.Size = new System.Drawing.Size(90, 27);
            this.btnSaveLog.Text = "로그 저장";
            this.btnSaveLog.Click += new System.EventHandler(this.btnSaveLog_Click);
            this.btnClearLog.Anchor = ((System.Windows.Forms.AnchorStyles)((System.Windows.Forms.AnchorStyles.Top | System.Windows.Forms.AnchorStyles.Right)));
            this.btnClearLog.Location = new System.Drawing.Point(772, 39);
            this.btnClearLog.Size = new System.Drawing.Size(90, 27);
            this.btnClearLog.Text = "지우기";
            this.btnClearLog.Click += new System.EventHandler(this.btnClearLog_Click);
            //
            // tabSessions
            //
            this.tabSessions.Controls.Add(this.lvSessions);
            this.tabSessions.Controls.Add(this.pnlSessionBottom);
            this.tabSessions.Padding = new System.Windows.Forms.Padding(3);
            this.tabSessions.Text = "접속자";
            this.lvSessions.Columns.AddRange(new System.Windows.Forms.ColumnHeader[] {
                new System.Windows.Forms.ColumnHeader { Text = "No", Width = 50 },
                new System.Windows.Forms.ColumnHeader { Text = "주소", Width = 150 },
                new System.Windows.Forms.ColumnHeader { Text = "아이디", Width = 110 },
                new System.Windows.Forms.ColumnHeader { Text = "이름", Width = 100 },
                new System.Windows.Forms.ColumnHeader { Text = "등급", Width = 80 },
                new System.Windows.Forms.ColumnHeader { Text = "접속 시각", Width = 90 },
                new System.Windows.Forms.ColumnHeader { Text = "수신", Width = 70 },
                new System.Windows.Forms.ColumnHeader { Text = "송신", Width = 70 }});
            this.lvSessions.Dock = System.Windows.Forms.DockStyle.Fill;
            this.lvSessions.FullRowSelect = true;
            this.lvSessions.GridLines = true;
            this.lvSessions.HideSelection = false;
            this.lvSessions.MultiSelect = false;
            this.lvSessions.Name = "lvSessions";
            this.lvSessions.View = System.Windows.Forms.View.Details;
            this.pnlSessionBottom.Controls.Add(this.lblKick);
            this.pnlSessionBottom.Controls.Add(this.txtKickReason);
            this.pnlSessionBottom.Controls.Add(this.btnKick);
            this.pnlSessionBottom.Dock = System.Windows.Forms.DockStyle.Bottom;
            this.pnlSessionBottom.Size = new System.Drawing.Size(870, 42);
            this.lblKick.AutoSize = true;
            this.lblKick.Location = new System.Drawing.Point(6, 13);
            this.lblKick.Text = "퇴장 사유";
            this.txtKickReason.Location = new System.Drawing.Point(70, 9);
            this.txtKickReason.MaxLength = 100;
            this.txtKickReason.Name = "txtKickReason";
            this.txtKickReason.Size = new System.Drawing.Size(400, 23);
            this.btnKick.Location = new System.Drawing.Point(480, 7);
            this.btnKick.Name = "btnKick";
            this.btnKick.Size = new System.Drawing.Size(100, 27);
            this.btnKick.Text = "강제 퇴장";
            this.btnKick.Click += new System.EventHandler(this.btnKick_Click);
            //
            // tabMembers
            //
            this.tabMembers.Controls.Add(this.dgvMembers);
            this.tabMembers.Controls.Add(this.pnlMemberTop);
            this.tabMembers.Controls.Add(this.pnlMemberBottom);
            this.tabMembers.Padding = new System.Windows.Forms.Padding(3);
            this.tabMembers.Text = "회원 관리";
            this.pnlMemberTop.Controls.Add(this.cboField);
            this.pnlMemberTop.Controls.Add(this.txtSearch);
            this.pnlMemberTop.Controls.Add(this.btnSearch);
            this.pnlMemberTop.Controls.Add(this.btnAll);
            this.pnlMemberTop.Controls.Add(this.lblMemberCount);
            this.pnlMemberTop.Dock = System.Windows.Forms.DockStyle.Top;
            this.pnlMemberTop.Size = new System.Drawing.Size(870, 40);
            this.cboField.DropDownStyle = System.Windows.Forms.ComboBoxStyle.DropDownList;
            this.cboField.Location = new System.Drawing.Point(6, 8);
            this.cboField.Name = "cboField";
            this.cboField.Size = new System.Drawing.Size(90, 23);
            this.txtSearch.Location = new System.Drawing.Point(102, 8);
            this.txtSearch.MaxLength = 30;
            this.txtSearch.Name = "txtSearch";
            this.txtSearch.Size = new System.Drawing.Size(200, 23);
            this.txtSearch.KeyDown += new System.Windows.Forms.KeyEventHandler(this.txtSearch_KeyDown);
            this.btnSearch.Location = new System.Drawing.Point(308, 6);
            this.btnSearch.Size = new System.Drawing.Size(70, 27);
            this.btnSearch.Text = "검색";
            this.btnSearch.Click += new System.EventHandler(this.btnSearch_Click);
            this.btnAll.Location = new System.Drawing.Point(382, 6);
            this.btnAll.Size = new System.Drawing.Size(70, 27);
            this.btnAll.Text = "전체";
            this.btnAll.Click += new System.EventHandler(this.btnAll_Click);
            this.lblMemberCount.AutoSize = true;
            this.lblMemberCount.Location = new System.Drawing.Point(465, 12);
            this.lblMemberCount.Name = "lblMemberCount";
            this.dgvMembers.AllowUserToAddRows = false;
            this.dgvMembers.AllowUserToDeleteRows = false;
            this.dgvMembers.AutoSizeColumnsMode = System.Windows.Forms.DataGridViewAutoSizeColumnsMode.Fill;
            this.dgvMembers.BackgroundColor = System.Drawing.Color.White;
            this.dgvMembers.ColumnHeadersHeightSizeMode = System.Windows.Forms.DataGridViewColumnHeadersHeightSizeMode.AutoSize;
            this.dgvMembers.Columns.AddRange(new System.Windows.Forms.DataGridViewColumn[] {
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "아이디", FillWeight = 90 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "이름", FillWeight = 80 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "이메일", FillWeight = 140 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "전화번호", FillWeight = 110 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "나이", FillWeight = 45 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "등급", FillWeight = 70 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "가입일", FillWeight = 85 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "최근 로그인", FillWeight = 115 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "로그인 횟수", FillWeight = 70 },
                new System.Windows.Forms.DataGridViewTextBoxColumn { HeaderText = "상태", FillWeight = 60 }});
            this.dgvMembers.Dock = System.Windows.Forms.DockStyle.Fill;
            this.dgvMembers.MultiSelect = false;
            this.dgvMembers.Name = "dgvMembers";
            this.dgvMembers.ReadOnly = true;
            this.dgvMembers.RowHeadersVisible = false;
            this.dgvMembers.SelectionMode = System.Windows.Forms.DataGridViewSelectionMode.FullRowSelect;
            this.dgvMembers.CellDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.dgvMembers_CellDoubleClick);
            this.pnlMemberBottom.Controls.Add(this.btnAdd);
            this.pnlMemberBottom.Controls.Add(this.btnEdit);
            this.pnlMemberBottom.Controls.Add(this.btnDelete);
            this.pnlMemberBottom.Controls.Add(this.btnUnlock);
            this.pnlMemberBottom.Controls.Add(this.btnExport);
            this.pnlMemberBottom.Dock = System.Windows.Forms.DockStyle.Bottom;
            this.pnlMemberBottom.Size = new System.Drawing.Size(870, 42);
            this.btnAdd.Location = new System.Drawing.Point(6, 7);
            this.btnAdd.Size = new System.Drawing.Size(90, 28);
            this.btnAdd.Text = "회원 추가";
            this.btnAdd.Click += new System.EventHandler(this.btnAdd_Click);
            this.btnEdit.Location = new System.Drawing.Point(102, 7);
            this.btnEdit.Size = new System.Drawing.Size(90, 28);
            this.btnEdit.Text = "정보 수정";
            this.btnEdit.Click += new System.EventHandler(this.btnEdit_Click);
            this.btnDelete.Location = new System.Drawing.Point(198, 7);
            this.btnDelete.Size = new System.Drawing.Size(90, 28);
            this.btnDelete.Text = "회원 삭제";
            this.btnDelete.Click += new System.EventHandler(this.btnDelete_Click);
            this.btnUnlock.Location = new System.Drawing.Point(294, 7);
            this.btnUnlock.Size = new System.Drawing.Size(90, 28);
            this.btnUnlock.Text = "잠금 해제";
            this.btnUnlock.Click += new System.EventHandler(this.btnUnlock_Click);
            this.btnExport.Location = new System.Drawing.Point(390, 7);
            this.btnExport.Size = new System.Drawing.Size(100, 28);
            this.btnExport.Text = "CSV 내보내기";
            this.btnExport.Click += new System.EventHandler(this.btnExport_Click);
            //
            // statusStrip
            //
            this.statusStrip.Items.AddRange(new System.Windows.Forms.ToolStripItem[] { this.lblStats });
            this.statusStrip.Name = "statusStrip";
            this.lblStats.Name = "lblStats";
            //
            // uiTimer
            //
            this.uiTimer.Interval = 1000;
            this.uiTimer.Tick += new System.EventHandler(this.uiTimer_Tick);
            //
            // ServerForm
            //
            this.AutoScaleDimensions = new System.Drawing.SizeF(7F, 15F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(884, 561);
            this.Controls.Add(this.tabMain);
            this.Controls.Add(this.statusStrip);
            this.Controls.Add(this.pnlTop);
            this.Font = new System.Drawing.Font("맑은 고딕", 9F);
            this.MinimumSize = new System.Drawing.Size(760, 480);
            this.Name = "ServerForm";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text = "채팅 회원관리 서버 (Async)";
            this.FormClosing += new System.Windows.Forms.FormClosingEventHandler(this.ServerForm_FormClosing);
            this.Load += new System.EventHandler(this.ServerForm_Load);
            this.pnlTop.ResumeLayout(false);
            this.pnlTop.PerformLayout();
            this.tabMain.ResumeLayout(false);
            this.tabLog.ResumeLayout(false);
            this.pnlLogBottom.ResumeLayout(false);
            this.pnlLogBottom.PerformLayout();
            this.tabSessions.ResumeLayout(false);
            this.pnlSessionBottom.ResumeLayout(false);
            this.pnlSessionBottom.PerformLayout();
            this.tabMembers.ResumeLayout(false);
            ((System.ComponentModel.ISupportInitialize)(this.dgvMembers)).EndInit();
            this.pnlMemberTop.ResumeLayout(false);
            this.pnlMemberTop.PerformLayout();
            this.pnlMemberBottom.ResumeLayout(false);
            this.statusStrip.ResumeLayout(false);
            this.statusStrip.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();
        }
        #endregion

        private System.Windows.Forms.Panel pnlTop;
        private System.Windows.Forms.Label lblPort;
        private System.Windows.Forms.TextBox txtPort;
        private System.Windows.Forms.Button btnStart;
        private System.Windows.Forms.Button btnStop;
        private System.Windows.Forms.Label lblState;
        private System.Windows.Forms.TabControl tabMain;
        private System.Windows.Forms.TabPage tabLog;
        private System.Windows.Forms.RichTextBox rtbLog;
        private System.Windows.Forms.Panel pnlLogBottom;
        private System.Windows.Forms.Label lblNotice;
        private System.Windows.Forms.TextBox txtNotice;
        private System.Windows.Forms.Button btnNotice;
        private System.Windows.Forms.CheckBox chkAutoScroll;
        private System.Windows.Forms.CheckBox chkShowChat;
        private System.Windows.Forms.Button btnSaveLog;
        private System.Windows.Forms.Button btnClearLog;
        private System.Windows.Forms.TabPage tabSessions;
        private System.Windows.Forms.ListView lvSessions;
        private System.Windows.Forms.Panel pnlSessionBottom;
        private System.Windows.Forms.Label lblKick;
        private System.Windows.Forms.TextBox txtKickReason;
        private System.Windows.Forms.Button btnKick;
        private System.Windows.Forms.TabPage tabMembers;
        private System.Windows.Forms.DataGridView dgvMembers;
        private System.Windows.Forms.Panel pnlMemberTop;
        private System.Windows.Forms.ComboBox cboField;
        private System.Windows.Forms.TextBox txtSearch;
        private System.Windows.Forms.Button btnSearch;
        private System.Windows.Forms.Button btnAll;
        private System.Windows.Forms.Label lblMemberCount;
        private System.Windows.Forms.Panel pnlMemberBottom;
        private System.Windows.Forms.Button btnAdd;
        private System.Windows.Forms.Button btnEdit;
        private System.Windows.Forms.Button btnDelete;
        private System.Windows.Forms.Button btnUnlock;
        private System.Windows.Forms.Button btnExport;
        private System.Windows.Forms.StatusStrip statusStrip;
        private System.Windows.Forms.ToolStripStatusLabel lblStats;
        private System.Windows.Forms.Timer uiTimer;
    }
}
