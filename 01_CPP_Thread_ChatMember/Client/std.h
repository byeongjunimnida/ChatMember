// std.h - 클라이언트 공통 헤더
#pragma once
#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS

#include <WinSock2.h>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#include <Windows.h>
#include <CommCtrl.h>
#pragma comment(lib, "comctl32.lib")
#include <commdlg.h>                 // 파일 저장 대화상자 (GetSaveFileName)
#pragma comment(lib, "comdlg32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <stdio.h>
#include <stdlib.h>
#include <tchar.h>

#include "resource.h"
#include "../Common/packet.h"
#include "../Common/validate.h"

#define DEFAULT_IP          TEXT("127.0.0.1")

// 수신 스레드 -> UI 스레드
#define WM_APP_RECV         (WM_APP + 1)    // lParam : char* 패킷 (UI 에서 delete[])
#define WM_APP_DISCONNECT   (WM_APP + 2)    // wParam : 1 = 오류로 끊김, 0 = 정상 종료
// 메인 화면 -> 하위 대화상자로 응답 전달
#define WM_APP_RESULT       (WM_APP + 3)    // wParam : 패킷 type, lParam : 패킷 포인터

#include "myclient.h"
#include "manager.h"
#include "ui.h"
#include "ui_signup.h"
#include "ui_member.h"
#include "handler.h"
