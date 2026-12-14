// SignupDlg.cpp - 회원가입
#include "std.h"

INT_PTR CSignupDlg::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        Limit(IDC_ED_ID, 12); Limit(IDC_ED_PW, 20); Limit(IDC_ED_PW2, 20);
        Limit(IDC_ED_NAME, 10); Limit(IDC_ED_PHONE, 13); Limit(IDC_ED_EMAIL, 50);
        SendDlgItemMessage(m_hDlg, IDC_ED_PHONE, EM_SETCUEBANNER, TRUE, (LPARAM)L"010-1234-5678");
        SendDlgItemMessage(m_hDlg, IDC_ED_EMAIL, EM_SETCUEBANNER, TRUE, (LPARAM)L"user@mail.com");
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_BTN_IDCHECK: OnIdCheck(); return TRUE;
        case IDOK:            OnSubmit();  return TRUE;
        case IDCANCEL:        EndDialog(m_hDlg, IDCANCEL); return TRUE;
        case IDC_ED_ID:
            if (HIWORD(wParam) == EN_CHANGE && !m_checkedId.empty() && GetText(IDC_ED_ID) != m_checkedId)
            {
                m_checkedId.clear();
                SetText(IDC_ST_HINT, L"아이디가 바뀌었습니다. 중복 확인을 다시 해주세요.");
            }
            return TRUE;
        case IDC_ED_PW:
            if (HIWORD(wParam) == EN_CHANGE) UpdatePwStrength();
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// 비밀번호 강도 표시 (실시간)
void CSignupDlg::UpdatePwStrength()
{
    std::wstring pw = GetText(IDC_ED_PW, false);
    int score = 0;
    if (pw.size() >= 8)  score++;
    if (pw.size() >= 12) score++;
    if (std::regex_search(pw, std::wregex(L"[A-Z]")) && std::regex_search(pw, std::wregex(L"[a-z]"))) score++;
    if (std::regex_search(pw, std::wregex(L"[0-9]"))) score++;
    if (std::regex_search(pw, std::wregex(L"[^A-Za-z0-9]"))) score++;

    const wchar_t* text = pw.empty() ? L"" : score <= 2 ? L"강도 : 약함" : score <= 3 ? L"강도 : 보통" : L"강도 : 강함";
    SetText(IDC_ST_PWSTRENGTH, text);
}

void CSignupDlg::OnIdCheck()
{
    std::wstring id = GetText(IDC_ED_ID);
    std::wstring err = Validator::Id(id);
    if (!err.empty()) { Warn(IDC_ED_ID, err); return; }

    CPacket pk(PacketType::C_IDCHECK);
    pk << id;
    if (!g_net.Send(pk)) Warn(0, g_net.LastError());
}

void CSignupDlg::OnSubmit()
{
    std::wstring id = GetText(IDC_ED_ID), pw = GetText(IDC_ED_PW, false), pw2 = GetText(IDC_ED_PW2, false);
    std::wstring name = GetText(IDC_ED_NAME), phone = GetText(IDC_ED_PHONE), email = GetText(IDC_ED_EMAIL);
    std::wstring err;

    if (!(err = Validator::Id(id)).empty())           { Warn(IDC_ED_ID, err); return; }
    if (m_checkedId != id)                            { Warn(IDC_ED_ID, L"아이디 중복 확인을 해주세요."); return; }
    if (!(err = Validator::Password(pw)).empty())     { Warn(IDC_ED_PW, err); return; }
    if (pw != pw2)                                    { Warn(IDC_ED_PW2, L"비밀번호 확인이 일치하지 않습니다."); return; }
    if (pw.find(id) != std::wstring::npos)            { Warn(IDC_ED_PW, L"비밀번호에 아이디를 포함할 수 없습니다."); return; }
    if (!(err = Validator::Name(name)).empty())       { Warn(IDC_ED_NAME, err); return; }
    if (!(err = Validator::Phone(phone)).empty())     { Warn(IDC_ED_PHONE, err); return; }
    if (!(err = Validator::Email(email)).empty())     { Warn(IDC_ED_EMAIL, err); return; }

    CPacket pk(PacketType::C_SIGNUP);
    pk << id << pw << name << phone << email;
    if (g_net.Send(pk))
        Enable(IDOK, false);    // 응답 올 때까지 중복 클릭 방지
    else
        Warn(0, g_net.LastError());
}

bool CSignupDlg::HandlePacket(CPacket& pk)
{
    if (pk.Type() != PacketType::S_RESULT)
        return false;

    int req = 0;
    bool ok = false;
    std::wstring msg;
    pk >> req >> ok >> msg;

    if (req == (int)PacketType::C_IDCHECK)
    {
        if (ok)
        {
            m_checkedId = GetText(IDC_ED_ID);
            SetText(IDC_ST_HINT, L"✔ " + msg);
            SetFocus(GetDlgItem(m_hDlg, IDC_ED_PW));
        }
        else
        {
            m_checkedId.clear();
            Warn(IDC_ED_ID, msg);
        }
        return true;
    }
    if (req == (int)PacketType::C_SIGNUP)
    {
        Enable(IDOK, true);
        if (ok)
        {
            m_signedId = GetText(IDC_ED_ID);
            Info(msg, L"회원가입");
            EndDialog(m_hDlg, IDOK);
        }
        else
            Warn(0, msg);
        return true;
    }
    return false;
}
