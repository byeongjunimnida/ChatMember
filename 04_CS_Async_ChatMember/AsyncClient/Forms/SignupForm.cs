//SignupForm.cs - 회원가입 (실시간 입력 검증 + 비밀번호 강도 표시 + 아이디 중복 확인)
using System;
using System.Drawing;
using System.Windows.Forms;
using ChatMember.Client.Net;
using ChatMember.Common;

namespace ChatMember.Client.Forms
{
    public class SignupForm : Form
    {
        private readonly NetClient net;
        private string checkedId;

        private readonly TextBox txtId = new TextBox { MaxLength = 12, CharacterCasing = CharacterCasing.Lower };
        private readonly Button btnCheck = Ui.Button("중복 확인", 80);
        private readonly TextBox txtPw = new TextBox { MaxLength = 20, UseSystemPasswordChar = true };
        private readonly ProgressBar pgStrength = new ProgressBar { Maximum = 4, Height = 8 };
        private readonly Label lblStrength = new Label { AutoSize = true, Width = 80 };
        private readonly TextBox txtPw2 = new TextBox { MaxLength = 20, UseSystemPasswordChar = true };
        private readonly TextBox txtName = new TextBox { MaxLength = 20 };
        private readonly TextBox txtEmail = new TextBox { MaxLength = 50 };
        private readonly TextBox txtPhone = new TextBox { MaxLength = 13 };
        private readonly NumericUpDown numBirth = new NumericUpDown();
        private readonly CheckBox chkAgree = new CheckBox { Text = "개인정보 수집 및 이용에 동의합니다. (필수)", AutoSize = true };
        private readonly Button btnOk = Ui.Button("가입하기");
        private readonly Button btnCancel = Ui.Button("취소");
        private readonly ErrorProvider error = new ErrorProvider { BlinkStyle = ErrorBlinkStyle.NeverBlink };

        public string SignedId { get; private set; }

        public SignupForm(NetClient net)
        {
            this.net = net;
            BuildUi();
        }

        private void BuildUi()
        {
            Ui.SetupDialog(this, "회원가입", 440, 400);

            numBirth.Minimum = DateTime.Now.Year - 120;
            numBirth.Maximum = DateTime.Now.Year;
            numBirth.Value = 2000;

            TableLayoutPanel t = Ui.Grid(95);
            Ui.Row(t, "아이디", txtId, btnCheck);
            Ui.Row(t, "비밀번호", txtPw, lblStrength);
            Ui.Row(t, "", pgStrength);
            Ui.Row(t, "비밀번호 확인", txtPw2);
            Ui.Row(t, "이름", txtName);
            Ui.Row(t, "이메일", txtEmail);
            Ui.Row(t, "전화번호", txtPhone);
            Ui.Row(t, "출생연도", numBirth);
            Ui.Span(t, new Label
            {
                AutoSize = true, ForeColor = Color.DimGray, Padding = new Padding(0, 6, 0, 6),
                Text = "- 아이디 : 영문 소문자로 시작, 소문자/숫자/_ 4~12자\r\n- 비밀번호 : 영문+숫자+특수문자 포함 8~20자\r\n- 전화번호는 숫자만 입력해도 자동으로 '-' 가 들어갑니다."
            });
            Ui.Span(t, chkAgree);

            btnCancel.DialogResult = DialogResult.Cancel;
            Controls.Add(t);
            Controls.Add(Ui.ButtonBar(btnCancel, btnOk));
            AcceptButton = btnOk;
            CancelButton = btnCancel;

            btnCheck.Click += btnCheck_Click;
            btnOk.Click += btnOk_Click;

            // 입력하는 즉시 검증 결과 표시
            txtId.TextChanged += (s, e) =>
            {
                checkedId = null;
                btnCheck.Text = "중복 확인";
                error.SetError(btnCheck, "");
                error.SetError(txtId, txtId.TextLength == 0 ? "" : (Validator.Id(txtId.Text, true) ?? ""));
            };
            txtPw.TextChanged += (s, e) =>
            {
                int score = Validator.PasswordStrength(txtPw.Text);
                pgStrength.Value = score;
                string[] text = { "", "약함", "보통", "강함", "매우 강함" };
                Color[] color = { Color.Gray, Color.Red, Color.DarkOrange, Color.Green, Color.DarkGreen };
                lblStrength.Text = text[score];
                lblStrength.ForeColor = color[score];
                error.SetError(txtPw, txtPw.TextLength == 0 ? "" : (Validator.Password(txtPw.Text, txtId.Text) ?? ""));
            };
            txtPw2.TextChanged += (s, e) => error.SetError(txtPw2, txtPw2.Text == txtPw.Text ? "" : "비밀번호가 일치하지 않습니다.");
            txtName.Leave += (s, e) => error.SetError(txtName, txtName.TextLength == 0 ? "" : (Validator.Name(txtName.Text) ?? ""));
            txtEmail.Leave += (s, e) => error.SetError(txtEmail, txtEmail.TextLength == 0 ? "" : (Validator.Email(txtEmail.Text.Trim()) ?? ""));
            txtPhone.Leave += (s, e) =>
            {
                txtPhone.Text = Validator.FormatPhone(txtPhone.Text);
                error.SetError(txtPhone, txtPhone.TextLength == 0 ? "" : (Validator.Phone(txtPhone.Text) ?? ""));
            };
        }

        private async void btnCheck_Click(object sender, EventArgs e)
        {
            string id = txtId.Text.Trim();
            string err = Validator.Id(id, true);
            if (err != null) { error.SetError(txtId, err); txtId.Focus(); return; }

            btnCheck.Enabled = false;
            try
            {
                ResultDto r = await net.CallAsync<IdCheckReq, ResultDto>(PacketType.IdCheck, new IdCheckReq { Id = id });
                if (r.Ok)
                {
                    checkedId = id;
                    btnCheck.Text = "✔ 확인됨";
                    error.SetError(txtId, "");
                    txtPw.Focus();
                }
                else
                {
                    error.SetError(txtId, r.Message);
                    Ui.Warn(this, r.Message, "아이디 중복 확인");
                }
            }
            catch (Exception ex) { Ui.Error(this, ex); }
            finally { btnCheck.Enabled = true; }
        }

        private bool Check(Control c, string err)
        {
            error.SetError(c, err ?? "");
            if (err == null) return true;
            Ui.Warn(this, err);
            c.Focus();
            return false;
        }

        private async void btnOk_Click(object sender, EventArgs e)
        {
            txtPhone.Text = Validator.FormatPhone(txtPhone.Text);
            string id = txtId.Text.Trim();

            if (!Check(txtId, Validator.Id(id, true))) return;
            if (!Check(btnCheck, checkedId == id ? null : "아이디 중복 확인을 해주세요.")) return;
            if (!Check(txtPw, Validator.Password(txtPw.Text, id))) return;
            if (!Check(txtPw2, txtPw.Text == txtPw2.Text ? null : "비밀번호 확인이 일치하지 않습니다.")) return;
            if (!Check(txtName, Validator.Name(txtName.Text))) return;
            if (!Check(txtEmail, Validator.Email(txtEmail.Text.Trim()))) return;
            if (!Check(txtPhone, Validator.Phone(txtPhone.Text))) return;
            if (!Check(numBirth, Validator.BirthYear((int)numBirth.Value))) return;
            if (!Check(chkAgree, chkAgree.Checked ? null : "개인정보 수집 및 이용에 동의해야 가입할 수 있습니다.")) return;

            btnOk.Enabled = false;
            try
            {
                ResultDto r = await net.CallAsync<SignupReq, ResultDto>(PacketType.Signup, new SignupReq
                {
                    Id = id, Password = txtPw.Text, Name = Validator.Clean(txtName.Text),
                    Email = txtEmail.Text.Trim(), Phone = txtPhone.Text, BirthYear = (int)numBirth.Value
                });
                if (!r.Ok) { Ui.Warn(this, r.Message, "회원가입 실패"); return; }

                Ui.Info(this, r.Message, "회원가입");
                SignedId = id;
                DialogResult = DialogResult.OK;
            }
            catch (Exception ex) { Ui.Error(this, ex, "회원가입 실패"); }
            finally { btnOk.Enabled = true; }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) error.Dispose();
            base.Dispose(disposing);
        }
    }
}
