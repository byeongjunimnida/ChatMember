// Main.cpp - 진입점 : 로그인 화면 <-> 메인 화면 반복
#include "std.h"

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    if (!g_net.Init(hInst))
    {
        MessageBoxW(NULL, L"네트워크 초기화에 실패했습니다.", L"오류", MB_ICONERROR);
        return -1;
    }
    g_app.Load();

    while (true)
    {
        CLoginDlg login;
        if (login.DoModal(NULL) != IDOK)
            break;                      // 종료

        CMainDlg main;
        if (main.DoModal(NULL) != IDRETRY)
            break;                      // 종료 (IDRETRY 면 로그인 화면으로)
    }

    g_net.Close();
    g_app.Save();
    WSACleanup();
    return 0;
}
