// MemberDlg.h - 회원 정보 조회 / 내 정보 수정 / 회원 탈퇴
#pragma once

class CMemberDlg : public CDialogBase
{
public:
    explicit CMemberDlg(const MemberData& m) : CDialogBase(IDD_MEMBER), m_data(m) {}
    bool HandlePacket(CPacket& pk) override;
    bool Withdrawn() const { return m_withdrawn; }

protected:
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

private:
    void OnInit();
    void OnSave();
    void OnWithdraw();

    MemberData m_data;
    bool m_mine = false;
    bool m_withdrawn = false;
};
