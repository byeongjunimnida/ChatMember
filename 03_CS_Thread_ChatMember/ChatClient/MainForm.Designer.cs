namespace wb44.client
{
    partial class MainForm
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
            this.grpServer = new System.Windows.Forms.GroupBox();
            this.lblConn = new System.Windows.Forms.Label();
            this.btnDisconnect = new System.Windows.Forms.Button();
            this.btnConnect = new System.Windows.Forms.Button();
            this.txtPort = new System.Windows.Forms.TextBox();
            this.label2 = new System.Windows.Forms.Label();
            this.txtIp = new System.Windows.Forms.TextBox();
            this.label1 = new System.Windows.Forms.Label();
            this.grpLogin = new System.Windows.Forms.GroupBox();
            this.lblLogin = new System.Windows.Forms.Label();
            this.btnSignup = new System.Windows.Forms.Button();
            this.btnLogout = new System.Windows.Forms.Button();
            this.btnLogin = new System.Windows.Forms.Button();
            this.txtPw = new System.Windows.Forms.TextBox();
            this.label4 = new System.Windows.Forms.Label();
            this.txtId = new System.Windows.Forms.TextBox();
            this.label3 = new System.Windows.Forms.Label();
            this.tabMain = new System.Windows.Forms.TabControl();
            this.tabChat = new System.Windows.Forms.TabPage();
            this.btnClearChat = new System.Windows.Forms.Button();
            this.btnSaveChat = new System.Windows.Forms.Button();
            this.chkWhisper = new System.Windows.Forms.CheckBox();
            this.lblUsers = new System.Windows.Forms.Label();
            this.lstUsers = new System.Windows.Forms.ListBox();
            this.btnSend = new System.Windows.Forms.Button();
            this.txtMessage = new System.Windows.Forms.TextBox();
            this.rtbChat = new System.Windows.Forms.RichTextBox();
            this.tabMember = new System.Windows.Forms.TabPage();
            this.btnExport = new System.Windows.Forms.Button();
            this.btnDelete = new System.Windows.Forms.Button();
            this.btnMyInfo = new System.Windows.Forms.Button();
            this.btnDetail = new System.Windows.Forms.Button();
            this.dgvMembers = new System.Windows.Forms.DataGridView();
            this.lblCount = new System.Windows.Forms.Label();
            this.btnAll = new System.Windows.Forms.Button();
            this.btnSearch = new System.Windows.Forms.Button();
            this.txtSearch = new System.Windows.Forms.TextBox();
            this.statusStrip = new System.Windows.Forms.StatusStrip();
            this.lblStatus = new System.Windows.Forms.ToolStripStatusLabel();
            this.toolTip = new System.Windows.Forms.ToolTip(this.components);
            this.grpServer.SuspendLayout();
            this.grpLogin.SuspendLayout();
            this.tabMain.SuspendLayout();
            this.tabChat.SuspendLayout();
            this.tabMember.SuspendLayout();
            ((System.ComponentModel.ISupportInitialize)(this.dgvMembers)).BeginInit();
            this.statusStrip.SuspendLayout();
            this.SuspendLayout();
            //
            // grpServer
            //
            this.grpServer.Controls.Add(this.lblConn);
            this.grpServer.Controls.Add(this.btnDisconnect);
            this.grpServer.Controls.Add(this.btnConnect);
            this.grpServer.Controls.Add(this.txtPort);
            this.grpServer.Controls.Add(this.label2);
            this.grpServer.Controls.Add(this.txtIp);
            this.grpServer.Controls.Add(this.label1);
            this.grpServer.Location = new System.Drawing.Point(12, 8);
            this.grpServer.Name = "grpServer";
            this.grpServer.Size = new System.Drawing.Size(860, 56);
            this.grpServer.TabIndex = 0;
            this.grpServer.TabStop = false;
            this.grpServer.Text = "서버 연결";
            //
            // label1
            //
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(12, 25);
            this.label1.Name = "label1";
            this.label1.Text = "서버 IP";
            //
            // txtIp
            //
            this.txtIp.Location = new System.Drawing.Point(70, 21);
            this.txtIp.MaxLength = 15;
            this.txtIp.Name = "txtIp";
            this.txtIp.Size = new System.Drawing.Size(110, 21);
            this.txtIp.TabIndex = 1;
            this.txtIp.Text = "127.0.0.1";
            //
            // label2
            //
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(195, 25);
            this.label2.Name = "label2";
            this.label2.Text = "포트";
            //
            // txtPort
            //
            this.txtPort.Location = new System.Drawing.Point(235, 21);
            this.txtPort.MaxLength = 5;
            this.txtPort.Name = "txtPort";
            this.txtPort.Size = new System.Drawing.Size(60, 21);
            this.txtPort.TabIndex = 2;
            this.txtPort.Text = "9000";
            //
            // btnConnect
            //
            this.btnConnect.Location = new System.Drawing.Point(310, 18);
            this.btnConnect.Name = "btnConnect";
            this.btnConnect.Size = new System.Drawing.Size(80, 28);
            this.btnConnect.TabIndex = 3;
            this.btnConnect.Text = "연결";
            this.btnConnect.Click += new System.EventHandler(this.btnConnect_Click);
            //
            // btnDisconnect
            //
            this.btnDisconnect.Location = new System.Drawing.Point(395, 18);
            this.btnDisconnect.Name = "btnDisconnect";
            this.btnDisconnect.Size = new System.Drawing.Size(80, 28);
            this.btnDisconnect.TabIndex = 4;
            this.btnDisconnect.Text = "연결 해제";
            this.btnDisconnect.Click += new System.EventHandler(this.btnDisconnect_Click);
            //
            // lblConn
            //
            this.lblConn.AutoSize = true;
            this.lblConn.Location = new System.Drawing.Point(495, 25);
            this.lblConn.Name = "lblConn";
            this.lblConn.Text = "○ 연결 안 됨";
            //
            // grpLogin
            //
            this.grpLogin.Controls.Add(this.lblLogin);
            this.grpLogin.Controls.Add(this.btnSignup);
            this.grpLogin.Controls.Add(this.btnLogout);
            this.grpLogin.Controls.Add(this.btnLogin);
            this.grpLogin.Controls.Add(this.txtPw);
            this.grpLogin.Controls.Add(this.label4);
            this.grpLogin.Controls.Add(this.txtId);
            this.grpLogin.Controls.Add(this.label3);
            this.grpLogin.Location = new System.Drawing.Point(12, 68);
            this.grpLogin.Name = "grpLogin";
            this.grpLogin.Size = new System.Drawing.Size(860, 56);
            this.grpLogin.TabIndex = 1;
            this.grpLogin.TabStop = false;
            this.grpLogin.Text = "로그인";
            //
            // label3
            //
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(12, 25);
            this.label3.Name = "label3";
            this.label3.Text = "아이디";
            //
            // txtId
            //
            this.txtId.CharacterCasing = System.Windows.Forms.CharacterCasing.Lower;
            this.txtId.Location = new System.Drawing.Point(70, 21);
            this.txtId.MaxLength = 12;
            this.txtId.Name = "txtId";
            this.txtId.Size = new System.Drawing.Size(110, 21);
            this.txtId.TabIndex = 1;
            //
            // label4
            //
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(195, 25);
            this.label4.Name = "label4";
            this.label4.Text = "비밀번호";
            //
            // txtPw
            //
            this.txtPw.Location = new System.Drawing.Point(255, 21);
            this.txtPw.MaxLength = 20;
            this.txtPw.Name = "txtPw";
            this.txtPw.PasswordChar = '●';
            this.txtPw.Size = new System.Drawing.Size(110, 21);
            this.txtPw.TabIndex = 2;
            this.txtPw.KeyDown += new System.Windows.Forms.KeyEventHandler(this.txtPw_KeyDown);
            //
            // btnLogin
            //
            this.btnLogin.Location = new System.Drawing.Point(380, 18);
            this.btnLogin.Name = "btnLogin";
            this.btnLogin.Size = new System.Drawing.Size(80, 28);
            this.btnLogin.TabIndex = 3;
            this.btnLogin.Text = "로그인";
            this.btnLogin.Click += new System.EventHandler(this.btnLogin_Click);
            //
            // btnLogout
            //
            this.btnLogout.Location = new System.Drawing.Point(465, 18);
            this.btnLogout.Name = "btnLogout";
            this.btnLogout.Size = new System.Drawing.Size(80, 28);
            this.btnLogout.TabIndex = 4;
            this.btnLogout.Text = "로그아웃";
            this.btnLogout.Click += new System.EventHandler(this.btnLogout_Click);
            //
            // btnSignup
            //
            this.btnSignup.Location = new System.Drawing.Point(550, 18);
            this.btnSignup.Name = "btnSignup";
            this.btnSignup.Size = new System.Drawing.Size(80, 28);
            this.btnSignup.TabIndex = 5;
            this.btnSignup.Text = "회원가입";
            this.btnSignup.Click += new System.EventHandler(this.btnSignup_Click);
            //
            // lblLogin
            //
            this.lblLogin.AutoSize = true;
            this.lblLogin.Location = new System.Drawing.Point(645, 25);
            this.lblLogin.Name = "lblLogin";
            this.lblLogin.Text = "로그인 안 됨";
            //
            // tabMain
            //
            this.tabMain.Controls.Add(this.tabChat);
            this.tabMain.Controls.Add(this.tabMember);
            this.tabMain.Location = new System.Drawing.Point(12, 130);
            this.tabMain.Name = "tabMain";
            this.tabMain.SelectedIndex = 0;
            this.tabMain.Size = new System.Drawing.Size(860, 400);
            this.tabMain.TabIndex = 2;
            //
            // tabChat
            //
            this.tabChat.Controls.Add(this.btnClearChat);
            this.tabChat.Controls.Add(this.btnSaveChat);
            this.tabChat.Controls.Add(this.chkWhisper);
            this.tabChat.Controls.Add(this.lblUsers);
            this.tabChat.Controls.Add(this.lstUsers);
            this.tabChat.Controls.Add(this.btnSend);
            this.tabChat.Controls.Add(this.txtMessage);
            this.tabChat.Controls.Add(this.rtbChat);
            this.tabChat.Location = new System.Drawing.Point(4, 22);
            this.tabChat.Name = "tabChat";
            this.tabChat.Padding = new System.Windows.Forms.Padding(3);
            this.tabChat.Size = new System.Drawing.Size(852, 374);
            this.tabChat.TabIndex = 0;
            this.tabChat.Text = "채팅";
            this.tabChat.UseVisualStyleBackColor = true;
            //
            // rtbChat
            //
            this.rtbChat.BackColor = System.Drawing.Color.White;
            this.rtbChat.Location = new System.Drawing.Point(8, 8);
            this.rtbChat.Name = "rtbChat";
            this.rtbChat.ReadOnly = true;
            this.rtbChat.Size = new System.Drawing.Size(620, 320);
            this.rtbChat.TabIndex = 0;
            this.rtbChat.Text = "";
            //
            // txtMessage
            //
            this.txtMessage.Location = new System.Drawing.Point(8, 338);
            this.txtMessage.MaxLength = 500;
            this.txtMessage.Name = "txtMessage";
            this.txtMessage.Size = new System.Drawing.Size(520, 21);
            this.txtMessage.TabIndex = 1;
            this.txtMessage.KeyDown += new System.Windows.Forms.KeyEventHandler(this.txtMessage_KeyDown);
            //
            // btnSend
            //
            this.btnSend.Location = new System.Drawing.Point(535, 335);
            this.btnSend.Name = "btnSend";
            this.btnSend.Size = new System.Drawing.Size(93, 28);
            this.btnSend.TabIndex = 2;
            this.btnSend.Text = "전송";
            this.btnSend.Click += new System.EventHandler(this.btnSend_Click);
            //
            // lblUsers
            //
            this.lblUsers.AutoSize = true;
            this.lblUsers.Location = new System.Drawing.Point(640, 10);
            this.lblUsers.Name = "lblUsers";
            this.lblUsers.Text = "접속자 0명";
            //
            // lstUsers
            //
            this.lstUsers.ItemHeight = 12;
            this.lstUsers.Location = new System.Drawing.Point(640, 28);
            this.lstUsers.Name = "lstUsers";
            this.lstUsers.Size = new System.Drawing.Size(200, 244);
            this.lstUsers.TabIndex = 3;
            this.lstUsers.DoubleClick += new System.EventHandler(this.lstUsers_DoubleClick);
            //
            // chkWhisper
            //
            this.chkWhisper.AutoSize = true;
            this.chkWhisper.Location = new System.Drawing.Point(640, 284);
            this.chkWhisper.Name = "chkWhisper";
            this.chkWhisper.TabIndex = 4;
            this.chkWhisper.Text = "선택한 사용자에게 귓속말";
            //
            // btnSaveChat
            //
            this.btnSaveChat.Location = new System.Drawing.Point(640, 308);
            this.btnSaveChat.Name = "btnSaveChat";
            this.btnSaveChat.Size = new System.Drawing.Size(98, 26);
            this.btnSaveChat.TabIndex = 5;
            this.btnSaveChat.Text = "대화 저장";
            this.btnSaveChat.Click += new System.EventHandler(this.btnSaveChat_Click);
            //
            // btnClearChat
            //
            this.btnClearChat.Location = new System.Drawing.Point(742, 308);
            this.btnClearChat.Name = "btnClearChat";
            this.btnClearChat.Size = new System.Drawing.Size(98, 26);
            this.btnClearChat.TabIndex = 6;
            this.btnClearChat.Text = "지우기";
            this.btnClearChat.Click += new System.EventHandler(this.btnClearChat_Click);
            //
            // tabMember
            //
            this.tabMember.Controls.Add(this.btnExport);
            this.tabMember.Controls.Add(this.btnDelete);
            this.tabMember.Controls.Add(this.btnMyInfo);
            this.tabMember.Controls.Add(this.btnDetail);
            this.tabMember.Controls.Add(this.dgvMembers);
            this.tabMember.Controls.Add(this.lblCount);
            this.tabMember.Controls.Add(this.btnAll);
            this.tabMember.Controls.Add(this.btnSearch);
            this.tabMember.Controls.Add(this.txtSearch);
            this.tabMember.Location = new System.Drawing.Point(4, 22);
            this.tabMember.Name = "tabMember";
            this.tabMember.Padding = new System.Windows.Forms.Padding(3);
            this.tabMember.Size = new System.Drawing.Size(852, 374);
            this.tabMember.TabIndex = 1;
            this.tabMember.Text = "회원 관리";
            this.tabMember.UseVisualStyleBackColor = true;
            //
            // txtSearch
            //
            this.txtSearch.Location = new System.Drawing.Point(8, 12);
            this.txtSearch.MaxLength = 20;
            this.txtSearch.Name = "txtSearch";
            this.txtSearch.Size = new System.Drawing.Size(200, 21);
            this.txtSearch.TabIndex = 0;
            this.txtSearch.KeyDown += new System.Windows.Forms.KeyEventHandler(this.txtSearch_KeyDown);
            //
            // btnSearch
            //
            this.btnSearch.Location = new System.Drawing.Point(215, 9);
            this.btnSearch.Name = "btnSearch";
            this.btnSearch.Size = new System.Drawing.Size(80, 26);
            this.btnSearch.TabIndex = 1;
            this.btnSearch.Text = "검색";
            this.btnSearch.Click += new System.EventHandler(this.btnSearch_Click);
            //
            // btnAll
            //
            this.btnAll.Location = new System.Drawing.Point(300, 9);
            this.btnAll.Name = "btnAll";
            this.btnAll.Size = new System.Drawing.Size(80, 26);
            this.btnAll.TabIndex = 2;
            this.btnAll.Text = "전체 조회";
            this.btnAll.Click += new System.EventHandler(this.btnAll_Click);
            //
            // lblCount
            //
            this.lblCount.AutoSize = true;
            this.lblCount.Location = new System.Drawing.Point(392, 15);
            this.lblCount.Name = "lblCount";
            this.lblCount.Text = "아이디 또는 이름으로 검색";
            //
            // dgvMembers
            //
            this.dgvMembers.AllowUserToAddRows = false;
            this.dgvMembers.AllowUserToDeleteRows = false;
            this.dgvMembers.AutoSizeColumnsMode = System.Windows.Forms.DataGridViewAutoSizeColumnsMode.Fill;
            this.dgvMembers.BackgroundColor = System.Drawing.Color.White;
            this.dgvMembers.Location = new System.Drawing.Point(8, 42);
            this.dgvMembers.MultiSelect = false;
            this.dgvMembers.Name = "dgvMembers";
            this.dgvMembers.ReadOnly = true;
            this.dgvMembers.RowHeadersVisible = false;
            this.dgvMembers.SelectionMode = System.Windows.Forms.DataGridViewSelectionMode.FullRowSelect;
            this.dgvMembers.Size = new System.Drawing.Size(835, 284);
            this.dgvMembers.TabIndex = 3;
            this.dgvMembers.CellDoubleClick += new System.Windows.Forms.DataGridViewCellEventHandler(this.dgvMembers_CellDoubleClick);
            //
            // btnDetail
            //
            this.btnDetail.Location = new System.Drawing.Point(8, 334);
            this.btnDetail.Name = "btnDetail";
            this.btnDetail.Size = new System.Drawing.Size(100, 28);
            this.btnDetail.TabIndex = 4;
            this.btnDetail.Text = "상세 조회";
            this.btnDetail.Click += new System.EventHandler(this.btnDetail_Click);
            //
            // btnMyInfo
            //
            this.btnMyInfo.Location = new System.Drawing.Point(114, 334);
            this.btnMyInfo.Name = "btnMyInfo";
            this.btnMyInfo.Size = new System.Drawing.Size(100, 28);
            this.btnMyInfo.TabIndex = 5;
            this.btnMyInfo.Text = "내 정보 수정";
            this.btnMyInfo.Click += new System.EventHandler(this.btnMyInfo_Click);
            //
            // btnDelete
            //
            this.btnDelete.Location = new System.Drawing.Point(220, 334);
            this.btnDelete.Name = "btnDelete";
            this.btnDelete.Size = new System.Drawing.Size(100, 28);
            this.btnDelete.TabIndex = 6;
            this.btnDelete.Text = "회원 탈퇴";
            this.btnDelete.Click += new System.EventHandler(this.btnDelete_Click);
            //
            // btnExport
            //
            this.btnExport.Location = new System.Drawing.Point(743, 334);
            this.btnExport.Name = "btnExport";
            this.btnExport.Size = new System.Drawing.Size(100, 28);
            this.btnExport.TabIndex = 7;
            this.btnExport.Text = "CSV 내보내기";
            this.btnExport.Click += new System.EventHandler(this.btnExport_Click);
            //
            // statusStrip
            //
            this.statusStrip.Items.AddRange(new System.Windows.Forms.ToolStripItem[] { this.lblStatus });
            this.statusStrip.Location = new System.Drawing.Point(0, 538);
            this.statusStrip.Name = "statusStrip";
            this.statusStrip.Size = new System.Drawing.Size(884, 22);
            this.statusStrip.TabIndex = 3;
            //
            // lblStatus
            //
            this.lblStatus.Name = "lblStatus";
            this.lblStatus.Text = "준비";
            //
            // MainForm
            //
            this.AutoScaleDimensions = new System.Drawing.SizeF(7F, 12F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(884, 560);
            this.Controls.Add(this.statusStrip);
            this.Controls.Add(this.tabMain);
            this.Controls.Add(this.grpLogin);
            this.Controls.Add(this.grpServer);
            this.Font = new System.Drawing.Font("맑은 고딕", 9F);
            this.FormBorderStyle = System.Windows.Forms.FormBorderStyle.FixedSingle;
            this.MaximizeBox = false;
            this.Name = "MainForm";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text = "채팅 회원관리 클라이언트";
            this.FormClosing += new System.Windows.Forms.FormClosingEventHandler(this.MainForm_FormClosing);
            this.Load += new System.EventHandler(this.MainForm_Load);
            this.grpServer.ResumeLayout(false);
            this.grpServer.PerformLayout();
            this.grpLogin.ResumeLayout(false);
            this.grpLogin.PerformLayout();
            this.tabMain.ResumeLayout(false);
            this.tabChat.ResumeLayout(false);
            this.tabChat.PerformLayout();
            this.tabMember.ResumeLayout(false);
            this.tabMember.PerformLayout();
            ((System.ComponentModel.ISupportInitialize)(this.dgvMembers)).EndInit();
            this.statusStrip.ResumeLayout(false);
            this.statusStrip.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();
        }
        #endregion

        private System.Windows.Forms.GroupBox grpServer;
        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.TextBox txtIp;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.TextBox txtPort;
        private System.Windows.Forms.Button btnConnect;
        private System.Windows.Forms.Button btnDisconnect;
        private System.Windows.Forms.Label lblConn;
        private System.Windows.Forms.GroupBox grpLogin;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.TextBox txtId;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.TextBox txtPw;
        private System.Windows.Forms.Button btnLogin;
        private System.Windows.Forms.Button btnLogout;
        private System.Windows.Forms.Button btnSignup;
        private System.Windows.Forms.Label lblLogin;
        private System.Windows.Forms.TabControl tabMain;
        private System.Windows.Forms.TabPage tabChat;
        private System.Windows.Forms.RichTextBox rtbChat;
        private System.Windows.Forms.TextBox txtMessage;
        private System.Windows.Forms.Button btnSend;
        private System.Windows.Forms.Label lblUsers;
        private System.Windows.Forms.ListBox lstUsers;
        private System.Windows.Forms.CheckBox chkWhisper;
        private System.Windows.Forms.Button btnSaveChat;
        private System.Windows.Forms.Button btnClearChat;
        private System.Windows.Forms.TabPage tabMember;
        private System.Windows.Forms.TextBox txtSearch;
        private System.Windows.Forms.Button btnSearch;
        private System.Windows.Forms.Button btnAll;
        private System.Windows.Forms.Label lblCount;
        private System.Windows.Forms.DataGridView dgvMembers;
        private System.Windows.Forms.Button btnDetail;
        private System.Windows.Forms.Button btnMyInfo;
        private System.Windows.Forms.Button btnDelete;
        private System.Windows.Forms.Button btnExport;
        private System.Windows.Forms.StatusStrip statusStrip;
        private System.Windows.Forms.ToolStripStatusLabel lblStatus;
        private System.Windows.Forms.ToolTip toolTip;
    }
}
