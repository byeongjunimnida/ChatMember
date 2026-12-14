// Main.cpp - 진입점
#include "std.h"

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    CServerDlg dlg;
    dlg.DoModal(hInst);
    return 0;
}
