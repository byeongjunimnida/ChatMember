// std.h - 서버 공통 헤더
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
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <stdio.h>
#include <stdlib.h>
#include <tchar.h>

#include "resource.h"
#include "../Common/packet.h"
#include "../Common/validate.h"

// 작업 스레드 -> UI 스레드로 보내는 사용자 정의 메시지
#define WM_APP_LOG              (WM_APP + 1)    // lParam : WCHAR* (UI에서 free)
#define WM_APP_REFRESH_USER     (WM_APP + 2)    // 접속자 목록 갱신
#define WM_APP_REFRESH_MEMBER   (WM_APP + 3)    // 회원 목록 갱신

#include "member.h"
#include "myserver.h"
#include "manager.h"
#include "ui.h"
#include "handler.h"
