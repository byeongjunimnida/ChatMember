namespace wb44.client
{
    partial class MemberForm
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
            this.label1 = new System.Windows.Forms.Label();
            this.txtId = new System.Windows.Forms.TextBox();
            this.label2 = new System.Windows.Forms.Label();
            this.txtName = new System.Windows.Forms.TextBox();
            this.label3 = new System.Windows.Forms.Label();
            this.txtPhone = new System.Windows.Forms.TextBox();
            this.label4 = new System.Windows.Forms.Label();
            this.numAge = new System.Windows.Forms.NumericUpDown();
            this.label5 = new System.Windows.Forms.Label();
            this.lblGrade = new System.Windows.Forms.Label();
            this.label6 = new System.Windows.Forms.Label();
            this.lblJoin = new System.Windows.Forms.Label();
            this.label7 = new System.Windows.Forms.Label();
            this.lblOnline = new System.Windows.Forms.Label();
            this.grpPw = new System.Windows.Forms.GroupBox();
            this.label8 = new System.Windows.Forms.Label();
            this.txtPw = new System.Windows.Forms.TextBox();
            this.label9 = new System.Windows.Forms.Label();
            this.txtPw2 = new System.Windows.Forms.TextBox();
            this.lblHint = new System.Windows.Forms.Label();
            this.btnSave = new System.Windows.Forms.Button();
            this.btnClose = new System.Windows.Forms.Button();
            ((System.ComponentModel.ISupportInitialize)(this.numAge)).BeginInit();
            this.grpPw.SuspendLayout();
            this.SuspendLayout();
            //
            // labels
            //
            this.label1.AutoSize = true;
            this.label1.Location = new System.Drawing.Point(20, 20);
            this.label1.Text = "아이디";
            this.label2.AutoSize = true;
            this.label2.Location = new System.Drawing.Point(20, 52);
            this.label2.Text = "이름";
            this.label3.AutoSize = true;
            this.label3.Location = new System.Drawing.Point(20, 84);
            this.label3.Text = "전화번호";
            this.label4.AutoSize = true;
            this.label4.Location = new System.Drawing.Point(20, 116);
            this.label4.Text = "나이";
            this.label5.AutoSize = true;
            this.label5.Location = new System.Drawing.Point(20, 146);
            this.label5.Text = "등급";
            this.label6.AutoSize = true;
            this.label6.Location = new System.Drawing.Point(20, 168);
            this.label6.Text = "가입일";
            this.label7.AutoSize = true;
            this.label7.Location = new System.Drawing.Point(20, 190);
            this.label7.Text = "상태";
            //
            // txtId
            //
            this.txtId.Location = new System.Drawing.Point(100, 16);
            this.txtId.Name = "txtId";
            this.txtId.ReadOnly = true;
            this.txtId.Size = new System.Drawing.Size(230, 23);
            this.txtId.TabStop = false;
            //
            // txtName
            //
            this.txtName.Location = new System.Drawing.Point(100, 48);
            this.txtName.MaxLength = 10;
            this.txtName.Name = "txtName";
            this.txtName.Size = new System.Drawing.Size(230, 23);
            this.txtName.TabIndex = 0;
            //
            // txtPhone
            //
            this.txtPhone.Location = new System.Drawing.Point(100, 80);
            this.txtPhone.MaxLength = 13;
            this.txtPhone.Name = "txtPhone";
            this.txtPhone.Size = new System.Drawing.Size(230, 23);
            this.txtPhone.TabIndex = 1;
            //
            // numAge
            //
            this.numAge.Location = new System.Drawing.Point(100, 112);
            this.numAge.Maximum = new decimal(new int[] { 120, 0, 0, 0 });
            this.numAge.Minimum = new decimal(new int[] { 1, 0, 0, 0 });
            this.numAge.Name = "numAge";
            this.numAge.Size = new System.Drawing.Size(80, 23);
            this.numAge.TabIndex = 2;
            this.numAge.Value = new decimal(new int[] { 1, 0, 0, 0 });
            //
            // lblGrade / lblJoin / lblOnline
            //
            this.lblGrade.AutoSize = true;
            this.lblGrade.Location = new System.Drawing.Point(100, 146);
            this.lblGrade.Name = "lblGrade";
            this.lblJoin.AutoSize = true;
            this.lblJoin.Location = new System.Drawing.Point(100, 168);
            this.lblJoin.Name = "lblJoin";
            this.lblOnline.AutoSize = true;
            this.lblOnline.Location = new System.Drawing.Point(100, 190);
            this.lblOnline.Name = "lblOnline";
            //
            // grpPw
            //
            this.grpPw.Controls.Add(this.label8);
            this.grpPw.Controls.Add(this.txtPw);
            this.grpPw.Controls.Add(this.label9);
            this.grpPw.Controls.Add(this.txtPw2);
            this.grpPw.Location = new System.Drawing.Point(15, 215);
            this.grpPw.Name = "grpPw";
            this.grpPw.Size = new System.Drawing.Size(315, 85);
            this.grpPw.TabStop = false;
            this.grpPw.Text = "비밀번호 변경 (바꾸지 않으려면 비워 두세요)";
            this.label8.AutoSize = true;
            this.label8.Location = new System.Drawing.Point(10, 26);
            this.label8.Text = "새 비밀번호";
            this.txtPw.Location = new System.Drawing.Point(95, 22);
            this.txtPw.MaxLength = 20;
            this.txtPw.Name = "txtPw";
            this.txtPw.PasswordChar = '●';
            this.txtPw.Size = new System.Drawing.Size(210, 23);
            this.txtPw.TabIndex = 3;
            this.label9.AutoSize = true;
            this.label9.Location = new System.Drawing.Point(10, 56);
            this.label9.Text = "확인";
            this.txtPw2.Location = new System.Drawing.Point(95, 52);
            this.txtPw2.MaxLength = 20;
            this.txtPw2.Name = "txtPw2";
            this.txtPw2.PasswordChar = '●';
            this.txtPw2.Size = new System.Drawing.Size(210, 23);
            this.txtPw2.TabIndex = 4;
            //
            // lblHint
            //
            this.lblHint.ForeColor = System.Drawing.Color.DimGray;
            this.lblHint.Location = new System.Drawing.Point(15, 306);
            this.lblHint.Name = "lblHint";
            this.lblHint.Size = new System.Drawing.Size(315, 18);
            //
            // btnSave
            //
            this.btnSave.Location = new System.Drawing.Point(160, 330);
            this.btnSave.Name = "btnSave";
            this.btnSave.Size = new System.Drawing.Size(80, 30);
            this.btnSave.TabIndex = 5;
            this.btnSave.Text = "수정";
            this.btnSave.Click += new System.EventHandler(this.btnSave_Click);
            //
            // btnClose
            //
            this.btnClose.DialogResult = System.Windows.Forms.DialogResult.Cancel;
            this.btnClose.Location = new System.Drawing.Point(250, 330);
            this.btnClose.Name = "btnClose";
            this.btnClose.Size = new System.Drawing.Size(80, 30);
            this.btnClose.TabIndex = 6;
            this.btnClose.Text = "닫기";
            //
            // MemberForm
            //
            this.AcceptButton = this.btnSave;
            this.AutoScaleDimensions = new System.Drawing.SizeF(7F, 15F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.CancelButton = this.btnClose;
            this.ClientSize = new System.Drawing.Size(350, 375);
            this.Controls.Add(this.label1);
            this.Controls.Add(this.txtId);
            this.Controls.Add(this.label2);
            this.Controls.Add(this.txtName);
            this.Controls.Add(this.label3);
            this.Controls.Add(this.txtPhone);
            this.Controls.Add(this.label4);
            this.Controls.Add(this.numAge);
            this.Controls.Add(this.label5);
            this.Controls.Add(this.lblGrade);
            this.Controls.Add(this.label6);
            this.Controls.Add(this.lblJoin);
            this.Controls.Add(this.label7);
            this.Controls.Add(this.lblOnline);
            this.Controls.Add(this.grpPw);
            this.Controls.Add(this.lblHint);
            this.Controls.Add(this.btnSave);
            this.Controls.Add(this.btnClose);
            this.Font = new System.Drawing.Font("맑은 고딕", 9F);
            this.FormBorderStyle = System.Windows.Forms.FormBorderStyle.FixedDialog;
            this.MaximizeBox = false;
            this.MinimizeBox = false;
            this.Name = "MemberForm";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterParent;
            this.Text = "회원 정보";
            this.Load += new System.EventHandler(this.MemberForm_Load);
            ((System.ComponentModel.ISupportInitialize)(this.numAge)).EndInit();
            this.grpPw.ResumeLayout(false);
            this.grpPw.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();
        }
        #endregion

        private System.Windows.Forms.Label label1;
        private System.Windows.Forms.TextBox txtId;
        private System.Windows.Forms.Label label2;
        private System.Windows.Forms.TextBox txtName;
        private System.Windows.Forms.Label label3;
        private System.Windows.Forms.TextBox txtPhone;
        private System.Windows.Forms.Label label4;
        private System.Windows.Forms.NumericUpDown numAge;
        private System.Windows.Forms.Label label5;
        private System.Windows.Forms.Label lblGrade;
        private System.Windows.Forms.Label label6;
        private System.Windows.Forms.Label lblJoin;
        private System.Windows.Forms.Label label7;
        private System.Windows.Forms.Label lblOnline;
        private System.Windows.Forms.GroupBox grpPw;
        private System.Windows.Forms.Label label8;
        private System.Windows.Forms.TextBox txtPw;
        private System.Windows.Forms.Label label9;
        private System.Windows.Forms.TextBox txtPw2;
        private System.Windows.Forms.Label lblHint;
        private System.Windows.Forms.Button btnSave;
        private System.Windows.Forms.Button btnClose;
    }
}
