// start.cpp - 진입점 (대화상자 기반 Win32 클라이언트)
#include "std.h"

INT_PTR CALLBACK DlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:     return OnInit(hDlg, wParam, lParam);
    case WM_COMMAND:        return OnCommand(hDlg, wParam, lParam);
    case WM_NOTIFY:         return OnNotify(hDlg, wParam, lParam);
    case WM_APP_RECV:       return OnRecv(hDlg, wParam, lParam);
    case WM_APP_DISCONNECT: return OnDisconnect(hDlg, wParam, lParam);
    case WM_CLOSE:          return OnClose(hDlg);
    }
    return FALSE;
}

int WINAPI _tWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPTSTR lpCmdLine, int nShow)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    DialogBox(hInst, MAKEINTRESOURCE(IDD_CLIENT), NULL, DlgProc);
    return 0;
}
