//MemberEditForm.cs - 서버 관리자의 회원 추가 / 수정 화면
//  (컨트롤을 코드로 배치 - TableLayoutPanel 사용)
using System;
using System.Drawing;
using System.Windows.Forms;
using ChatMember.Common;
using ChatMember.Server.Core;
using ChatMember.Server.Data;

namespace ChatMember.Server.Forms
{
    public class MemberEditForm : Form
    {
        private readonly ChatServer server;
        private readonly Member member;     // null 이면 신규 추가

        private readonly TextBox txtId = new TextBox { MaxLength = 12 };
        private readonly TextBox txtPw = new TextBox { MaxLength = 20, UseSystemPasswordChar = true };
        private readonly TextBox txtName = new TextBox { MaxLength = 20 };
        private readonly TextBox txtEmail = new TextBox { MaxLength = 50 };
        private readonly TextBox txtPhone = new TextBox { MaxLength = 13 };
        private readonly NumericUpDown numBirth = new NumericUpDown();
        private readonly ComboBox cboGrade = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList };
        private readonly Label lblInfo = new Label { AutoSize = true, ForeColor = Color.DimGray };
        private readonly Button btnOk = new Button { Text = "저장", Width = 80, Height = 28 };
        private readonly Button btnCancel = new Button { Text = "취소", Width = 80, Height = 28, DialogResult = DialogResult.Cancel };
        private readonly ErrorProvider error = new ErrorProvider { BlinkStyle = ErrorBlinkStyle.NeverBlink };

        public MemberEditForm(ChatServer server, Member member)
        {
            this.server = server;
            this.member = member;
            BuildUi();
            LoadMember();
        }

        private void BuildUi()
        {
            Text = member == null ? "회원 추가" : "회원 정보 수정 - " + member.Id;
            Font = new Font("맑은 고딕", 9F);
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = MinimizeBox = false;
            StartPosition = FormStartPosition.CenterParent;
            ClientSize = new Size(380, 340);
            AcceptButton = btnOk;
            CancelButton = btnCancel;

            numBirth.Minimum = DateTime.Now.Year - 120;
            numBirth.Maximum = DateTime.Now.Year;
            numBirth.Value = 2000;
            cboGrade.Items.AddRange(new object[] { GradeText.Of(Grade.Normal), GradeText.Of(Grade.Vip), GradeText.Of(Grade.Admin) });

            TableLayoutPanel t = new TableLayoutPanel { Dock = DockStyle.Top, Height = 270, ColumnCount = 2, Padding = new Padding(12, 12, 24, 0) };
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 100));
            t.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            AddRow(t, "아이디", txtId);
            AddRow(t, member == null ? "비밀번호" : "새 비밀번호", txtPw);
            AddRow(t, "이름", txtName);
            AddRow(t, "이메일", txtEmail);
            AddRow(t, "전화번호", txtPhone);
            AddRow(t, "출생연도", numBirth);
            AddRow(t, "등급", cboGrade);
            t.Controls.Add(lblInfo);
            t.SetColumnSpan(lblInfo, 2);

            FlowLayoutPanel buttons = new FlowLayoutPanel { Dock = DockStyle.Bottom, Height = 46, FlowDirection = FlowDirection.RightToLeft, Padding = new Padding(10, 8, 10, 0) };
            buttons.Controls.Add(btnCancel);
            buttons.Controls.Add(btnOk);

            Controls.Add(t);
            Controls.Add(buttons);

            btnOk.Click += btnOk_Click;
            txtPhone.Leave += (s, e) => txtPhone.Text = Validator.FormatPhone(txtPhone.Text);
        }

        private static void AddRow(TableLayoutPanel t, string label, Control c)
        {
            c.Dock = DockStyle.Fill;
            t.Controls.Add(new Label { Text = label, AutoSize = true, Anchor = AnchorStyles.Left });
            t.Controls.Add(c);
        }

        private void LoadMember()
        {
            if (member == null)
            {
                cboGrade.SelectedIndex = 0;
                lblInfo.Text = "비밀번호 : 영문+숫자+특수문자 8~20자";
                return;
            }

            txtId.Text = member.Id;
            txtId.ReadOnly = true;
            txtName.Text = member.Name;
            txtEmail.Text = member.Email;
            txtPhone.Text = member.Phone;
            if (member.BirthYear >= numBirth.Minimum && member.BirthYear <= numBirth.Maximum)
                numBirth.Value = member.BirthYear;
            cboGrade.SelectedIndex = member.Grade == Grade.Admin ? 2 : member.Grade == Grade.Vip ? 1 : 0;
            cboGrade.Enabled = member.Id != "admin";
            lblInfo.Text = string.Format("가입 {0:yyyy-MM-dd}  /  로그인 {1}회{2}\r\n새 비밀번호를 비워두면 기존 비밀번호를 유지합니다.",
                member.JoinDate, member.LoginCount, member.IsLocked ? "  /  [잠금 상태 - 저장 시 해제]" : "");
        }

        private Grade SelectedGrade
        {
            get { return cboGrade.SelectedIndex == 2 ? Grade.Admin : cboGrade.SelectedIndex == 1 ? Grade.Vip : Grade.Normal; }
        }

        private async void btnOk_Click(object sender, EventArgs e)
        {
            error.Clear();
            txtPhone.Text = Validator.FormatPhone(txtPhone.Text);

            string err;
            btnOk.Enabled = false;
            try
            {
                if (member == null)
                    err = server.AdminAdd(txtId.Text.Trim(), txtPw.Text, txtName.Text, txtEmail.Text.Trim(), txtPhone.Text, (int)numBirth.Value, SelectedGrade);
                else
                    err = await server.AdminUpdateAsync(member.Id, txtName.Text, txtEmail.Text.Trim(), txtPhone.Text, (int)numBirth.Value, SelectedGrade, txtPw.Text);
            }
            finally
            {
                btnOk.Enabled = true;
            }

            if (err != null)
            {
                // 어느 칸의 오류인지 메시지로 판단하여 표시
                Control target = err.Contains("아이디") ? txtId : err.Contains("비밀번호") ? txtPw : err.Contains("이름") ? txtName
                               : err.Contains("이메일") ? txtEmail : err.Contains("전화") ? txtPhone : err.Contains("출생") ? (Control)numBirth : cboGrade;
                error.SetError(target, err);
                target.Focus();
                MessageBox.Show(err, "입력 오류", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            DialogResult = DialogResult.OK;
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) error.Dispose();
            base.Dispose(disposing);
        }
    }
}
