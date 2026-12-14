// PasswordDlg.h - 비밀번호 변경 / 비밀번호 확인(탈퇴용) 대화상자
#pragma once

class CPasswordDlg : public CDialogBase
{
public:
    enum Mode { CHANGE, CONFIRM };

    explicit CPasswordDlg(Mode mode) : CDialogBase(IDD_PASSWORD), m_mode(mode) {}
    bool HandlePacket(CPacket& pk) override;
    std::wstring Password() const { return m_password; }

protected:
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

private:
    void OnOk();
    Mode m_mode;
    std::wstring m_password;
};
