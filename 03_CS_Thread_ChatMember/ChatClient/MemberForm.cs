//MemberForm.cs - 회원 정보 조회 / 수정
using System;
using System.Drawing;
using System.Windows.Forms;
using wb44.data;
using wb44.library;
using wb44.network;

namespace wb44.client
{
    internal partial class MemberForm : Form, IResultForm
    {
        private readonly MainForm main;
        private readonly MemberInfo info;
        private readonly bool editable;

        internal MemberForm(MainForm main, MemberInfo info, bool editable)
        {
            InitializeComponent();
            this.main = main;
            this.info = info;
            this.editable = editable;
        }

        private void MemberForm_Load(object sender, EventArgs e)
        {
            txtId.Text = info.Id;
            txtName.Text = info.Name;
            txtPhone.Text = info.Phone;
            numAge.Value = Math.Max(1, Math.Min(120, info.Age));
            lblGrade.Text = info.GradeText;
            lblJoin.Text = info.JoinDate;
            lblOnline.Text = info.Online ? "● 접속 중" : "○ 오프라인";
            lblOnline.ForeColor = info.Online ? Color.Green : Color.Gray;

            bool mine = info.Id == main.Me.Id;
            if (!editable)
            {
                // 다른 회원 : 조회만 가능
                txtName.ReadOnly = txtPhone.ReadOnly = true;
                numAge.Enabled = false;
                grpPw.Visible = false;
                btnSave.Visible = false;
                lblHint.Text = "다른 회원의 정보는 조회만 가능합니다.";
                Text = info.Id + " 님의 회원 정보";
            }
            else
            {
                Text = mine ? "내 정보 수정" : "회원 정보 수정 (관리자)";
                lblHint.Text = mine ? "" : "관리자 권한으로 다른 회원의 정보를 수정합니다.";
            }
        }

        private void Warn(Control c, string msg)
        {
            MessageBox.Show(msg, "입력 오류", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            c.Focus();
        }

        private void btnSave_Click(object sender, EventArgs e)
        {
            string name = Validator.Clean(txtName.Text);
            string phone = Validator.FormatPhone(txtPhone.Text.Trim());
            txtPhone.Text = phone;
            int age = (int)numAge.Value;
            string pw = txtPw.Text;

            string err;
            if ((err = Validator.Name(name)) != null)   { Warn(txtName, err); return; }
            if ((err = Validator.Phone(phone)) != null) { Warn(txtPhone, err); return; }
            if (pw.Length > 0)
            {
                if ((err = Validator.Password(pw)) != null) { Warn(txtPw, err); return; }
                if (pw != txtPw2.Text) { Warn(txtPw2, "새 비밀번호 확인이 일치하지 않습니다."); return; }
            }
            if (pw.Length == 0 && name == info.Name && phone == info.Phone && age == info.Age)
            {
                MessageBox.Show("변경된 내용이 없습니다.", "알림");
                return;
            }

            if (main.SendPacket(Packet.MemberUpdate(info.Id, pw, name, phone, age)))
                btnSave.Enabled = false;
        }

        public bool HandleResult(PacketType type, string[] f)
        {
            if (type != PacketType.MemberUpdate) return false;

            btnSave.Enabled = true;
            if (f[0] == "S")
            {
                MessageBox.Show(f[1], "회원 정보 수정", MessageBoxButtons.OK, MessageBoxIcon.Information);
                DialogResult = DialogResult.OK;
                Close();
            }
            else
                MessageBox.Show(f[1], "수정 실패", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return true;
        }
    }
}
