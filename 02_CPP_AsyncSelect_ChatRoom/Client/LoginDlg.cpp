// LoginDlg.cpp
#include "std.h"

INT_PTR CLoginDlg::OnMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        g_net.SetListener(this);
        SetText(IDC_ED_IP, g_app.ip);
        SetDlgItemInt(m_hDlg, IDC_ED_PORT, g_app.port, FALSE);
        CheckDlgButton(m_hDlg, IDC_CHK_SAVEID, g_app.saveId ? BST_CHECKED : BST_UNCHECKED);
        SetText(IDC_ED_ID, g_app.saveId ? g_app.savedId : L"");
        Limit(IDC_ED_IP, 15); Limit(IDC_ED_PORT, 5); Limit(IDC_ED_ID, 12); Limit(IDC_ED_PW, 20);
        SetText(IDC_ST_STATUS, g_net.IsConnected() ? L"● 서버에 연결되어 있습니다." : L"서버 주소를 확인하고 로그인하세요.");

        // 저장된 아이디가 있으면 비밀번호 칸으로 바로 포커스
        SetFocus(GetDlgItem(m_hDlg, g_app.savedId.empty() || !g_app.saveId ? IDC_ED_ID : IDC_ED_PW));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:           OnLogin();  return TRUE;
        case IDC_BTN_SIGNUP: OnSignup(); return TRUE;
        case IDCANCEL:
            g_net.Close();
            EndDialog(m_hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void CLoginDlg::SetBusy(bool busy, const std::wstring& status)
{
    Enable(IDOK, !busy);
    Enable(IDC_BTN_SIGNUP, !busy);
    Enable(IDC_ED_IP, !busy && !g_net.IsConnected());
    Enable(IDC_ED_PORT, !busy && !g_net.IsConnected());
    if (!status.empty()) SetText(IDC_ST_STATUS, status);
}

// 서버 주소 입력 검증
bool CLoginDlg::ReadServer()
{
    std::wstring ip = GetText(IDC_ED_IP);
    IN_ADDR tmp;
    if (InetPtonW(AF_INET, ip.c_str(), &tmp) != 1)
    {
        Warn(IDC_ED_IP, L"IP 주소 형식이 올바르지 않습니다. (예: 127.0.0.1)");
        return false;
    }
    BOOL ok = FALSE;
    UINT port = GetDlgItemInt(m_hDlg, IDC_ED_PORT, &ok, FALSE);
    if (!ok || port < 1024 || port > 65535)
    {
        Warn(IDC_ED_PORT, L"포트 번호는 1024 ~ 65535 사이로 입력하세요.");
        return false;
    }
    g_app.ip = ip;
    g_app.port = (int)port;
    return true;
}

void CLoginDlg::Connect(Pending next)
{
    if (g_net.IsConnected())
    {
        m_pending = next;
        OnConnected(true, L"");
        return;
    }
    if (!ReadServer()) return;

    m_pending = next;
    if (!g_net.Connect(g_app.ip, g_app.port, 5000))
    {
        Warn(IDC_ED_IP, g_net.LastError());
        return;
    }
    SetBusy(true, L"서버에 연결 중... (" + g_app.ip + L":" + std::to_wstring(g_app.port) + L")");
}

void CLoginDlg::OnLogin()
{
    std::wstring id = GetText(IDC_ED_ID), pw = GetText(IDC_ED_PW, false);
    std::wstring err = Validator::Id(id);
    if (!err.empty()) { Warn(IDC_ED_ID, err); return; }
    if (pw.empty())   { Warn(IDC_ED_PW, L"비밀번호를 입력하세요."); return; }
    Connect(LOGIN);
}

void CLoginDlg::OnSignup()
{
    Connect(SIGNUP);
}

void CLoginDlg::SendLogin()
{
    g_app.password = GetText(IDC_ED_PW, false);
    CPacket pk(PacketType::C_LOGIN);
    pk << GetText(IDC_ED_ID) << g_app.password;
    g_net.Send(pk);
    SetBusy(true, L"로그인 중...");
}

//---------------------------------------------------------------------
// INetListener
//---------------------------------------------------------------------
void CLoginDlg::OnConnected(bool ok, const std::wstring& error)
{
    SetBusy(false, ok ? L"● 서버에 연결되었습니다." : L"○ 연결 실패");
    if (!ok)
    {
        m_pending = NONE;
        MessageBoxW(m_hDlg, error.c_str(), L"연결 실패", MB_ICONERROR);
        return;
    }

    Pending p = m_pending;
    m_pending = NONE;
    if (p == LOGIN)
        SendLogin();
    else if (p == SIGNUP)
    {
        CSignupDlg dlg;
        m_signup = &dlg;
        INT_PTR r = dlg.DoModal(m_hDlg);
        m_signup = nullptr;
        if (r == IDOK)
        {
            SetText(IDC_ED_ID, dlg.SignedId());
            SetText(IDC_ED_PW, L"");
            SetFocus(GetDlgItem(m_hDlg, IDC_ED_PW));
        }
    }
}

void CLoginDlg::OnPacket(CPacket& pk)
{
    // 회원가입 창이 열려 있으면 먼저 넘긴다.
    if (m_signup && m_signup->HandlePacket(pk))
        return;

    if (pk.Type() == PacketType::S_LOGIN)
    {
        bool ok = false;
        std::wstring msg;
        pk >> ok >> msg;
        SetBusy(false, ok ? L"로그인 성공" : L"로그인 실패");
        if (!ok)
        {
            Warn(IDC_ED_PW, msg);
            return;
        }
        pk >> g_app.me;
        g_app.saveId = IsDlgButtonChecked(m_hDlg, IDC_CHK_SAVEID) == BST_CHECKED;
        g_app.savedId = g_app.me.id;
        g_app.Save();
        EndDialog(m_hDlg, IDOK);    // -> 메인 화면
    }
}

void CLoginDlg::OnDisconnected(const std::wstring& reason)
{
    SetBusy(false, L"○ 연결 끊김");
    if (m_signup)
        EndDialog(m_signup->Handle(), IDCANCEL);
    MessageBoxW(m_hDlg, reason.c_str(), L"연결 끊김", MB_ICONWARNING);
}
