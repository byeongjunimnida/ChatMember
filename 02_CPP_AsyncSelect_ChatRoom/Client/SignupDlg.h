// SignupDlg.h - 회원가입 대화상자
#pragma once

class CSignupDlg : public CDialogBase
{
public:
    CSignupDlg() : CDialogBase(IDD_SIGNUP) {}
    bool HandlePacket(CPacket& pk) override;
    std::wstring SignedId() const { return m_signedId; }

protected:
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

private:
    void OnIdCheck();
    void OnSubmit();
    void UpdatePwStrength();

    std::wstring m_checkedId;   // 중복 확인을 통과한 아이디
    std::wstring m_signedId;    // 가입 완료된 아이디
};
