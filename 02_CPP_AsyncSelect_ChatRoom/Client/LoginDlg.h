// LoginDlg.h - 로그인 대화상자 (서버 연결 + 로그인 + 회원가입 진입)
#pragma once

class CLoginDlg : public CDialogBase, public INetListener
{
public:
    CLoginDlg() : CDialogBase(IDD_LOGIN) {}

    // INetListener
    void OnConnected(bool ok, const std::wstring& error) override;
    void OnPacket(CPacket& pk) override;
    void OnDisconnected(const std::wstring& reason) override;

protected:
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

private:
    enum Pending { NONE, LOGIN, SIGNUP };

    void OnLogin();
    void OnSignup();
    bool ReadServer();
    void Connect(Pending next);
    void SendLogin();
    void SetBusy(bool busy, const std::wstring& status = L"");

    Pending m_pending = NONE;
    CSignupDlg* m_signup = nullptr;     // 열려 있는 회원가입 창
};
