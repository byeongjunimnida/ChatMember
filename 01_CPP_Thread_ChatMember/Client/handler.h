// handler.h - 메인 대화상자 메시지 처리
#pragma once

INT_PTR OnInit(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnCommand(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnNotify(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnRecv(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnDisconnect(HWND hDlg, WPARAM wParam, LPARAM lParam);
INT_PTR OnClose(HWND hDlg);
