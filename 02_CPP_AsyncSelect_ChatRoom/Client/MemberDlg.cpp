// MemberDlg.cpp
#include "std.h"

INT_PTR CMemberDlg::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG: OnInit(); return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:             if (m_mine) OnSave(); return TRUE;
        case IDC_BTN_WITHDRAW: OnWithdraw();         return TRUE;
        case IDCANCEL:         EndDialog(m_hDlg, IDCANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

void CMemberDlg::OnInit()
{
    m_mine = (m_data.id == g_app.me.id);

    SetText(IDC_ED_ID, m_data.id);
    SetText(IDC_ED_NAME, m_data.name);
    SetText(IDC_ED_PHONE, m_data.phone);
    SetText(IDC_ED_EMAIL, m_data.email);
    SetText(IDC_ST_GRADE, GradeName(m_data.grade));
    SetText(IDC_ST_STATE, m_data.banned ? L"이용 정지" : (m_data.online ? L"● 접속 중" : L"○ 오프라인"));
    SetText(IDC_ST_JOIN, m_data.joinDate);
    SetText(IDC_ST_LAST, m_data.lastLogin);
    SetText(IDC_ST_COUNT, std::to_wstring(m_data.loginCount) + L"회");
    Limit(IDC_ED_NAME, 10); Limit(IDC_ED_PHONE, 13); Limit(IDC_ED_EMAIL, 50);

    if (m_mine)
    {
        SetWindowTextW(m_hDlg, L"내 정보 수정");
        SetText(IDC_ST_HINT, L"이름, 전화번호, 이메일을 수정할 수 있습니다.");
        if (m_data.id == L"admin") Enable(IDC_BTN_WITHDRAW, false);
    }
    else
    {
        SetWindowTextW(m_hDlg, (m_data.id + L" 님의 회원 정보").c_str());
        int ids[] = { IDC_ED_NAME, IDC_ED_PHONE, IDC_ED_EMAIL };
        for (int id : ids) SendDlgItemMessage(m_hDlg, id, EM_SETREADONLY, TRUE, 0);
        ShowWindow(GetDlgItem(m_hDlg, IDOK), SW_HIDE);
        ShowWindow(GetDlgItem(m_hDlg, IDC_BTN_WITHDRAW), SW_HIDE);
        SetText(IDC_ST_HINT, g_app.me.grade == GRADE_ADMIN ? L"관리자는 메인 화면에서 등급/정지/강퇴를 할 수 있습니다."
                                                          : L"개인정보 보호를 위해 일부 정보는 가려집니다.");
    }
}

void CMemberDlg::OnSave()
{
    std::wstring name = GetText(IDC_ED_NAME), phone = GetText(IDC_ED_PHONE), email = GetText(IDC_ED_EMAIL);
    std::wstring err;
    if (!(err = Validator::Name(name)).empty())   { Warn(IDC_ED_NAME, err); return; }
    if (!(err = Validator::Phone(phone)).empty()) { Warn(IDC_ED_PHONE, err); return; }
    if (!(err = Validator::Email(email)).empty()) { Warn(IDC_ED_EMAIL, err); return; }
    if (name == m_data.name && phone == m_data.phone && email == m_data.email)
    {
        Info(L"변경된 내용이 없습니다.");
        return;
    }

    CPacket pk(PacketType::C_MEMBER_UPDATE);
    pk << name << phone << email;
    if (g_net.Send(pk))
    {
        m_data.name = name; m_data.phone = phone; m_data.email = email;
        Enable(IDOK, false);
    }
    else
        Warn(0, g_net.LastError());
}

void CMemberDlg::OnWithdraw()
{
    if (MessageBoxW(m_hDlg, L"정말 탈퇴하시겠습니까?\n회원 정보가 모두 삭제되며 되돌릴 수 없습니다.",
                    L"회원 탈퇴", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
        return;

    CPasswordDlg dlg(CPasswordDlg::CONFIRM);
    if (dlg.DoModal(m_hDlg) != IDOK)
        return;

    CPacket pk(PacketType::C_WITHDRAW);
    pk << dlg.Password();
    if (!g_net.Send(pk)) Warn(0, g_net.LastError());
}

bool CMemberDlg::HandlePacket(CPacket& pk)
{
    if (pk.Type() != PacketType::S_RESULT)
        return false;
    int req = 0; bool ok = false; std::wstring msg;
    pk >> req >> ok >> msg;

    if (req == (int)PacketType::C_MEMBER_UPDATE)
    {
        Enable(IDOK, true);
        if (ok)
        {
            g_app.me.name = m_data.name;
            g_app.me.phone = m_data.phone;
            g_app.me.email = m_data.email;
            Info(msg);
            EndDialog(m_hDlg, IDOK);
        }
        else
            Warn(0, msg);
        return true;
    }
    if (req == (int)PacketType::C_WITHDRAW)
    {
        if (ok)
        {
            m_withdrawn = true;
            Info(msg, L"회원 탈퇴");
            EndDialog(m_hDlg, IDABORT);
        }
        else
            Warn(0, msg);
        return true;
    }
    return false;
}
