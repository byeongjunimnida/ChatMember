//MemoForm.cs - 쪽지 쓰기 / 읽기
using System;
using System.Drawing;
using System.Windows.Forms;
using ChatMember.Client.Net;
using ChatMember.Common;

namespace ChatMember.Client.Forms
{
    public class MemoForm : Form
    {
        private readonly NetClient net;
        private readonly MemoDto readMemo;      // null 이면 쓰기 모드

        private readonly TextBox txtTo = new TextBox { MaxLength = 12, CharacterCasing = CharacterCasing.Lower };
        private readonly TextBox txtTitle = new TextBox { MaxLength = 50 };
        private readonly TextBox txtText = new TextBox { Multiline = true, ScrollBars = ScrollBars.Vertical, Height = 180, MaxLength = Protocol.MaxMemoLength };
        private readonly Label lblCount = new Label { AutoSize = true, ForeColor = Color.DimGray };
        private readonly Button btnSend = Ui.Button("보내기");
        private readonly Button btnReply = Ui.Button("답장");
        private readonly Button btnClose = Ui.Button("닫기");

        // 읽기 모드에서 답장을 누르면 설정
        public bool ReplyRequested { get; private set; }

        // 쪽지 쓰기
        public MemoForm(NetClient net, string to, string title = "")
        {
            this.net = net;
            BuildUi();
            txtTo.Text = to ?? "";
            txtTitle.Text = title ?? "";
            Text = "쪽지 쓰기";
            btnReply.Visible = false;
        }

        // 쪽지 읽기
        public MemoForm(NetClient net, MemoDto memo, bool sentBox)
        {
            this.net = net;
            this.readMemo = memo;
            BuildUi();
            Text = sentBox ? "보낸 쪽지" : "받은 쪽지";
            txtTo.Text = sentBox ? memo.To : memo.From;
            txtTitle.Text = memo.Title;
            txtText.Text = (memo.Text ?? "").Replace("\n", "\r\n").Replace("\r\r", "\r");
            lblCount.Text = memo.Time;
            txtTo.ReadOnly = txtTitle.ReadOnly = txtText.ReadOnly = true;
            btnSend.Visible = false;
            btnReply.Visible = !sentBox && memo.From != "admin";
        }

        private void BuildUi()
        {
            Ui.SetupDialog(this, "쪽지", 420, 340);
            TableLayoutPanel t = Ui.Grid(70);
            Ui.Row(t, readMemo == null ? "받는 사람" : "상대방", txtTo);
            Ui.Row(t, "제목", txtTitle);
            Ui.Row(t, "내용", txtText);
            Ui.Row(t, "", lblCount);

            btnClose.DialogResult = DialogResult.Cancel;
            Controls.Add(t);
            Controls.Add(Ui.ButtonBar(btnClose, btnSend, btnReply));
            CancelButton = btnClose;

            txtText.TextChanged += (s, e) => lblCount.Text = string.Format("{0} / {1}자", txtText.TextLength, Protocol.MaxMemoLength);
            btnSend.Click += btnSend_Click;
            btnReply.Click += (s, e) => { ReplyRequested = true; DialogResult = DialogResult.OK; };
            Shown += (s, e) => { if (readMemo == null) (txtTo.TextLength == 0 ? txtTo : txtTitle.TextLength == 0 ? txtTitle : (Control)txtText).Focus(); };
        }

        private async void btnSend_Click(object sender, EventArgs e)
        {
            string to = txtTo.Text.Trim();
            string title = Validator.Clean(txtTitle.Text);
            string text = Validator.Clean(txtText.Text);

            string err = Validator.Id(to);
            if (err != null) { Ui.Warn(this, "받는 사람 : " + err); txtTo.Focus(); return; }
            if (title.Length == 0) { Ui.Warn(this, "제목을 입력하세요."); txtTitle.Focus(); return; }
            if ((err = Validator.Chat(text, Protocol.MaxMemoLength)) != null) { Ui.Warn(this, err); txtText.Focus(); return; }

            btnSend.Enabled = false;
            try
            {
                ResultDto r = await net.CallAsync<MemoDto, ResultDto>(PacketType.MemoSend, new MemoDto { To = to, Title = title, Text = text });
                if (!r.Ok) { Ui.Warn(this, r.Message, "쪽지 전송 실패"); return; }
                Ui.Info(this, r.Message, "쪽지");
                DialogResult = DialogResult.OK;
            }
            catch (Exception ex) { Ui.Error(this, ex, "쪽지 전송 실패"); }
            finally { btnSend.Enabled = true; }
        }
    }
}
