// DialogBase.h - 대화상자 기본 클래스
// 정적 DlgProc 에서 this 포인터를 DWLP_USER 에 저장해 멤버 함수로 메시지를 넘긴다.
#pragma once

class CDialogBase
{
public:
    explicit CDialogBase(int resId) : m_resId(resId) {}
    virtual ~CDialogBase() {}

    INT_PTR DoModal(HWND hParent)
    {
        return DialogBoxParamW(GetModuleHandle(NULL), MAKEINTRESOURCEW(m_resId), hParent, DlgProc, (LPARAM)this);
    }
    HWND Handle() const { return m_hDlg; }

    // 상위 화면이 받은 패킷 중 이 대화상자가 처리할 것이 있으면 true
    virtual bool HandlePacket(CPacket& pk) { return false; }

protected:
    virtual INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) = 0;

    std::wstring GetText(int id, bool trim = true)
    {
        wchar_t buf[512] = L"";
        GetDlgItemTextW(m_hDlg, id, buf, 512);
        return trim ? Validator::Trim(buf) : std::wstring(buf);
    }
    void SetText(int id, const std::wstring& s) { SetDlgItemTextW(m_hDlg, id, s.c_str()); }
    void Enable(int id, bool b)                 { EnableWindow(GetDlgItem(m_hDlg, id), b); }
    void Limit(int id, int len)                 { SendDlgItemMessage(m_hDlg, id, EM_LIMITTEXT, len, 0); }

    // 입력 오류 표시 후 해당 컨트롤로 포커스 이동
    void Warn(int ctrlId, const std::wstring& msg)
    {
        MessageBoxW(m_hDlg, msg.c_str(), L"입력 오류", MB_ICONWARNING);
        if (ctrlId)
        {
            HWND h = GetDlgItem(m_hDlg, ctrlId);
            SetFocus(h);
            SendMessage(h, EM_SETSEL, 0, -1);
        }
    }
    void Info(const std::wstring& msg, const wchar_t* title = L"알림")
    {
        MessageBoxW(m_hDlg, msg.c_str(), title, MB_ICONINFORMATION);
    }

    HWND m_hDlg = NULL;

private:
    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        CDialogBase* self;
        if (msg == WM_INITDIALOG)
        {
            self = (CDialogBase*)lParam;
            self->m_hDlg = hDlg;
            SetWindowLongPtr(hDlg, DWLP_USER, (LONG_PTR)self);
        }
        else
            self = (CDialogBase*)GetWindowLongPtr(hDlg, DWLP_USER);
        return self ? self->OnMessage(msg, wParam, lParam) : FALSE;
    }

    int m_resId;
};
