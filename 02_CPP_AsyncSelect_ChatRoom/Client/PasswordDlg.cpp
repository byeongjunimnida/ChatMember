// PasswordDlg.cpp
#include "std.h"

INT_PTR CPasswordDlg::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        Limit(IDC_ED_OLDPW, 20); Limit(IDC_ED_PW, 20); Limit(IDC_ED_PW2, 20);
        if (m_mode == CONFIRM)
        {
            // 탈퇴 확인 모드 : 현재 비밀번호만 입력
            SetWindowTextW(m_hDlg, L"회원 탈퇴 - 비밀번호 확인");
            SetText(IDC_ST_LABEL1, L"비밀번호");
            int hide[] = { IDC_ST_LABEL2, IDC_ED_PW, IDC_ST_LABEL3, IDC_ED_PW2 };
            for (int id : hide) ShowWindow(GetDlgItem(m_hDlg, id), SW_HIDE);
            SetText(IDOK, L"탈퇴");
        }
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:     OnOk(); return TRUE;
        case IDCANCEL: EndDialog(m_hDlg, IDCANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

void CPasswordDlg::OnOk()
{
    std::wstring oldPw = GetText(IDC_ED_OLDPW, false);
    if (oldPw.empty()) { Warn(IDC_ED_OLDPW, L"현재 비밀번호를 입력하세요."); return; }

    if (m_mode == CONFIRM)
    {
        m_password = oldPw;
        EndDialog(m_hDlg, IDOK);
        return;
    }

    std::wstring newPw = GetText(IDC_ED_PW, false), newPw2 = GetText(IDC_ED_PW2, false);
    std::wstring err = Validator::Password(newPw);
    if (!err.empty())     { Warn(IDC_ED_PW, err); return; }
    if (newPw != newPw2)  { Warn(IDC_ED_PW2, L"새 비밀번호 확인이 일치하지 않습니다."); return; }
    if (newPw == oldPw)   { Warn(IDC_ED_PW, L"현재 비밀번호와 다른 비밀번호를 입력하세요."); return; }

    CPacket pk(PacketType::C_PW_CHANGE);
    pk << oldPw << newPw;
    if (g_net.Send(pk))
    {
        m_password = newPw;
        Enable(IDOK, false);
    }
    else
        Warn(0, g_net.LastError());
}

bool CPasswordDlg::HandlePacket(CPacket& pk)
{
    if (m_mode != CHANGE || pk.Type() != PacketType::S_RESULT)
        return false;

    int req = 0; bool ok = false; std::wstring msg;
    pk >> req >> ok >> msg;
    if (req != (int)PacketType::C_PW_CHANGE)
        return false;

    Enable(IDOK, true);
    if (ok)
    {
        g_app.password = m_password;    // 자동 재접속용 비밀번호 갱신
        Info(msg, L"비밀번호 변경");
        EndDialog(m_hDlg, IDOK);
    }
    else
        Warn(IDC_ED_OLDPW, msg);
    return true;
}
