//SignupForm.cs - 회원가입 (ErrorProvider 로 입력 즉시 검증 표시)
using System;
using System.ComponentModel;
using System.Drawing;
using System.Windows.Forms;
using wb44.library;
using wb44.network;

namespace wb44.client
{
    internal partial class SignupForm : Form, IResultForm
    {
        private readonly MainForm main;
        private string checkedId = null;    // 중복 확인을 통과한 아이디

        public string SignedId { get; private set; }

        internal SignupForm(MainForm main)
        {
            InitializeComponent();
            this.main = main;
        }

        #region 입력값 검증
        // 각 입력칸에서 벗어날 때 검증 -> 오류 아이콘 표시
        private void Field_Validating(object sender, CancelEventArgs e)
        {
            Control c = (Control)sender;
            errorProvider.SetError(c, CheckField(c) ?? "");
        }

        private string CheckField(Control c)
        {
            if (c == txtPw)    return Validator.Password(txtPw.Text);
            if (c == txtPw2)   return txtPw.Text != txtPw2.Text ? "비밀번호 확인이 일치하지 않습니다." : null;
            if (c == txtName)  return Validator.Name(txtName.Text.Trim());
            if (c == txtPhone) return Validator.Phone(txtPhone.Text.Trim());
            if (c == txtId)    return Validator.Id(txtId.Text.Trim()) ?? (checkedId != txtId.Text.Trim() ? "아이디 중복 확인을 해주세요." : null);
            return null;
        }

        private void txtPhone_Leave(object sender, EventArgs e)
        {
            txtPhone.Text = Validator.FormatPhone(txtPhone.Text.Trim());
        }

        private void txtId_TextChanged(object sender, EventArgs e)
        {
            if (checkedId != null && checkedId != txtId.Text.Trim())
            {
                checkedId = null;
                errorProvider.SetError(txtId, "아이디가 변경되었습니다. 중복 확인을 다시 해주세요.");
            }
        }
        #endregion

        private void btnIdCheck_Click(object sender, EventArgs e)
        {
            string id = txtId.Text.Trim();
            string err = Validator.Id(id);
            if (err != null)
            {
                errorProvider.SetError(txtId, err);
                txtId.Focus();
                return;
            }
            main.SendPacket(Packet.IdCheck(id));
        }

        private void btnOk_Click(object sender, EventArgs e)
        {
            txtPhone.Text = Validator.FormatPhone(txtPhone.Text.Trim());

            // 모든 칸을 순서대로 검사해서 첫 번째 오류 칸으로 이동
            Control[] fields = { txtId, txtPw, txtPw2, txtName, txtPhone };
            foreach (Control c in fields)
            {
                string err = CheckField(c);
                errorProvider.SetError(c, err ?? "");
                if (err != null)
                {
                    MessageBox.Show(err, "입력 오류", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    c.Focus();
                    return;
                }
            }

            string packet = Packet.Signup(txtId.Text.Trim(), txtPw.Text, Validator.Clean(txtName.Text), txtPhone.Text.Trim(), (int)numAge.Value);
            if (main.SendPacket(packet))
                btnOk.Enabled = false;      // 응답이 올 때까지 중복 클릭 방지
        }

        // MainForm 이 받은 응답 중 회원가입 관련 응답 처리
        public bool HandleResult(PacketType type, string[] f)
        {
            if (type == PacketType.IdCheck)
            {
                if (f[0] == "S")
                {
                    checkedId = txtId.Text.Trim();
                    errorProvider.SetError(txtId, "");
                    lblHint.ForeColor = Color.Green;
                    lblHint.Text = "✔ " + f[1];
                    txtPw.Focus();
                }
                else
                {
                    checkedId = null;
                    errorProvider.SetError(txtId, f[1]);
                    MessageBox.Show(f[1], "아이디 중복 확인", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                }
                return true;
            }
            if (type == PacketType.Signup)
            {
                btnOk.Enabled = true;
                if (f[0] == "S")
                {
                    MessageBox.Show(f[1], "회원가입", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    SignedId = txtId.Text.Trim();
                    DialogResult = DialogResult.OK;
                    Close();
                }
                else
                    MessageBox.Show(f[1], "회원가입 실패", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return true;
            }
            return false;
        }
    }
}
