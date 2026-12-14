// start.cpp - 진입점 (대화상자 기반 Win32 서버)
#include "std.h"

INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG: return OnInit(hDlg, wParam, lParam);
    case WM_COMMAND:    return OnCommand(hDlg, wParam, lParam);
    case WM_CLOSE:      return OnClose(hDlg);
    case WM_APP_LOG:
    case WM_APP_REFRESH_USER:
    case WM_APP_REFRESH_MEMBER:
        return OnAppMessage(hDlg, msg, wParam, lParam);
    }
    return FALSE;
}

int WINAPI _tWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPTSTR lpCmdLine, int nShow)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    DialogBox(hInst, MAKEINTRESOURCE(IDD_SERVER), NULL, DlgProc);
    return 0;
}
