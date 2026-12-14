// ServerDlg.h - 서버 화면 (대화상자 클래스)
#pragma once

class CServerDlg : public IServerEvent
{
public:
    INT_PTR DoModal(HINSTANCE hInst);

    // IServerEvent
    void OnSessionChanged() override;
    void OnMemberChanged() override;

private:
    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void OnInit();
    void OnCommand(int id, int code);
    void OnTimer(UINT_PTR id);
    void OnClose();

    void OnStart();
    void OnStop();
    void OnKick();
    void OnNotice();
    void OnSearch(bool all);
    void OnGradeChange();
    void OnBanToggle();
    void OnDelete();

    void InitListView(HWND hList, const wchar_t** titles, const int* widths, int count);
    std::wstring GetSelectedText(HWND hList, int col);
    std::wstring GetText(int id);
    void UpdateStats();

    HWND m_hDlg = NULL;
    HWND m_hSession = NULL;
    HWND m_hMember = NULL;
    CServer m_server;
};
