// handler.h - 다이얼로그 메시지 처리
#pragma once

INT_PTR OnInit(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnAppMessage(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR OnClose(HWND hDlg);
