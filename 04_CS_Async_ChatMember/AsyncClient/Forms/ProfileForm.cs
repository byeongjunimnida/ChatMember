//ProfileForm.cs - 회원 정보 보기 / 내 정보 수정 / 비밀번호 변경 / 회원 탈퇴
using System;
using System.Drawing;
using System.Windows.Forms;
using ChatMember.Client.Net;
using ChatMember.Common;

namespace ChatMember.Client.Forms
{
    public class ProfileForm : Form
    {
        private readonly NetClient net;
        private readonly MemberDto member;
        private readonly bool editable;
        private readonly bool isMe;

        private readonly TextBox txtId = new TextBox { ReadOnly = true };
        private readonly TextBox txtName = new TextBox { MaxLength = 20 };
        private readonly TextBox txtEmail = new TextBox { MaxLength = 50 };
        private readonly TextBox txtPhone = new TextBox { MaxLength = 13 };
        private readonly NumericUpDown numBirth = new NumericUpDown();
        private readonly Label lblInfo = new Label { AutoSize = true, ForeColor = Color.DimGray };
        private readonly Button btnSave = Ui.Button("정보 수정");
        private readonly Button btnPassword = Ui.Button("비밀번호 변경", 100);
        private readonly Button btnWithdraw = Ui.Button("회원 탈퇴");
        private readonly Button btnClose = Ui.Button("닫기", 70);

        // 탈퇴 완료시 true -> 메인 화면이 로그인 화면으로 돌아감
        public bool Withdrawn { get; private set; }

        public ProfileForm(NetClient net, MemberDto member, bool editable, bool isMe)
        {
            this.net = net;
            this.member = member;
            this.editable = editable;
            this.isMe = isMe;
            BuildUi();
            Fill();
        }

        private void BuildUi()
        {
            Ui.SetupDialog(this, isMe ? "내 정보" : member.Id + " 님의 정보", 440, 300);
            numBirth.Minimum = DateTime.Now.Year - 120;
            numBirth.Maximum = DateTime.Now.Year;

            TableLayoutPanel t = Ui.Grid(80);
            Ui.Row(t, "아이디", txtId);
            Ui.Row(t, "이름", txtName);
            Ui.Row(t, "이메일", txtEmail);
            Ui.Row(t, "전화번호", txtPhone);
            Ui.Row(t, "출생연도", numBirth);
            Ui.Span(t, lblInfo);

            btnClose.DialogResult = DialogResult.Cancel;
            Controls.Add(t);
            Controls.Add(Ui.ButtonBar(btnClose, btnSave, btnPassword, btnWithdraw));
            CancelButton = btnClose;

            btnSave.Click += btnSave_Click;
            btnPassword.Click += btnPassword_Click;
            btnWithdraw.Click += btnWithdraw_Click;
            txtPhone.Leave += (s, e) => txtPhone.Text = Validator.FormatPhone(txtPhone.Text);
        }

        private void Fill()
        {
            txtId.Text = member.Id;
            txtName.Text = member.Name;
            txtEmail.Text = member.Email;
            txtPhone.Text = member.Phone;
            if (member.BirthYear >= numBirth.Minimum && member.BirthYear <= numBirth.Maximum)
                numBirth.Value = member.BirthYear;
            lblInfo.Text = string.Format("등급 : {0}   |   가입일 : {1}   |   최근 로그인 : {2}\r\n상태 : {3}",
                GradeText.Of(member.Grade), member.JoinDate, member.LastLogin, member.Online ? "● 접속 중" : "○ 오프라인");

            txtName.ReadOnly = txtEmail.ReadOnly = txtPhone.ReadOnly = !editable;
            numBirth.Enabled = editable;
            btnSave.Visible = editable;
            btnPassword.Visible = btnWithdraw.Visible = isMe;
        }

        private async void btnSave_Click(object sender, EventArgs e)
        {
            txtPhone.Text = Validator.FormatPhone(txtPhone.Text);
            string err = Validator.Name(txtName.Text) ?? Validator.Email(txtEmail.Text.Trim())
                      ?? Validator.Phone(txtPhone.Text) ?? Validator.BirthYear((int)numBirth.Value);
            if (err != null) { Ui.Warn(this, err); return; }

            btnSave.Enabled = false;
            try
            {
                ResultDto r = await net.CallAsync<MemberUpdateReq, ResultDto>(PacketType.MemberUpdate, new MemberUpdateReq
                {
                    Id = member.Id, Name = Validator.Clean(txtName.Text), Email = txtEmail.Text.Trim(),
                    Phone = txtPhone.Text, BirthYear = (int)numBirth.Value
                });
                if (!r.Ok) { Ui.Warn(this, r.Message, "수정 실패"); return; }
                Ui.Info(this, r.Message);
                DialogResult = DialogResult.OK;
            }
            catch (Exception ex) { Ui.Error(this, ex); }
            finally { btnSave.Enabled = true; }
        }

        private async void btnPassword_Click(object sender, EventArgs e)
        {
            TextBox cur = new TextBox { UseSystemPasswordChar = true, MaxLength = 20 };
            TextBox pw1 = new TextBox { UseSystemPasswordChar = true, MaxLength = 20 };
            TextBox pw2 = new TextBox { UseSystemPasswordChar = true, MaxLength = 20 };
            using (Form f = new Form())
            {
                Ui.SetupDialog(f, "비밀번호 변경", 340, 170);
                TableLayoutPanel t = Ui.Grid(100);
                Ui.Row(t, "현재 비밀번호", cur);
                Ui.Row(t, "새 비밀번호", pw1);
                Ui.Row(t, "새 비밀번호 확인", pw2);
                Button ok = Ui.Button("변경", 80), cancel = Ui.Button("취소", 80);
                cancel.DialogResult = DialogResult.Cancel;
                f.Controls.Add(t);
                f.Controls.Add(Ui.ButtonBar(cancel, ok));
                f.AcceptButton = ok;
                f.CancelButton = cancel;
                ok.Click += (s, ev) =>
                {
                    string err = cur.TextLength == 0 ? "현재 비밀번호를 입력하세요." : Validator.Password(pw1.Text, member.Id);
                    if (err == null && pw1.Text != pw2.Text) err = "새 비밀번호 확인이 일치하지 않습니다.";
                    if (err == null && pw1.Text == cur.Text) err = "현재 비밀번호와 다른 비밀번호를 입력하세요.";
                    if (err != null) { Ui.Warn(f, err); return; }
                    f.DialogResult = DialogResult.OK;
                };
                if (f.ShowDialog(this) != DialogResult.OK) return;
            }

            try
            {
                ResultDto r = await net.CallAsync<PasswordChangeReq, ResultDto>(PacketType.PasswordChange, new PasswordChangeReq { Current = cur.Text, NewPassword = pw1.Text });
                if (r.Ok)
                {
                    PasswordChanged = pw1.Text;
                    Ui.Info(this, r.Message);
                }
                else Ui.Warn(this, r.Message, "비밀번호 변경 실패");
            }
            catch (Exception ex) { Ui.Error(this, ex); }
        }

        // 비밀번호를 바꾼 경우 새 비밀번호 (자동 재접속에 사용)
        public string PasswordChanged { get; private set; }

        private async void btnWithdraw_Click(object sender, EventArgs e)
        {
            if (MessageBox.Show(this, "정말 탈퇴하시겠습니까?\r\n회원 정보와 쪽지가 모두 삭제되며 복구할 수 없습니다.", "회원 탈퇴",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.Yes)
                return;

            TextBox pw = new TextBox { UseSystemPasswordChar = true, MaxLength = 20 };
            using (Form f = new Form())
            {
                Ui.SetupDialog(f, "본인 확인", 300, 100);
                TableLayoutPanel t = Ui.Grid(70);
                Ui.Row(t, "비밀번호", pw);
                Button ok = Ui.Button("탈퇴", 80);
                ok.DialogResult = DialogResult.OK;
                f.Controls.Add(t);
                f.Controls.Add(Ui.ButtonBar(ok));
                f.AcceptButton = ok;
                if (f.ShowDialog(this) != DialogResult.OK || pw.TextLength == 0) return;
            }

            try
            {
                ResultDto r = await net.CallAsync<WithdrawReq, ResultDto>(PacketType.Withdraw, new WithdrawReq { Password = pw.Text });
                if (!r.Ok) { Ui.Warn(this, r.Message, "탈퇴 실패"); return; }
                Ui.Info(this, r.Message, "회원 탈퇴");
                Withdrawn = true;
                DialogResult = DialogResult.OK;
            }
            catch (Exception ex) { Ui.Error(this, ex); }
        }
    }
}
