// std.h - 클라이언트 공통 헤더
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS     // WSAAsyncSelect 사용

#include <WinSock2.h>
#include <WS2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#include <Windows.h>
#include <CommCtrl.h>
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include <string>
#include <vector>
#include <functional>

#include "resource.h"
#include "../Common/Protocol.h"
#include "../Common/Packet.h"
#include "../Common/Validator.h"

#include "AppState.h"
#include "NetClient.h"
#include "DialogBase.h"
#include "SignupDlg.h"
#include "LoginDlg.h"
#include "MemberDlg.h"
#include "PasswordDlg.h"
#include "MainDlg.h"
