// myclient.h - TCP 클라이언트 네트워크 모듈
#pragma once

/************************************************************
서버 연결 : socket -> (논블로킹 connect + select 타임아웃) -> 수신 스레드
수신한 패킷은 hNotify 창으로 WM_APP_RECV 메시지를 보내 UI 스레드에서 처리한다.
*************************************************************/
bool myclient_Connect(const WCHAR* ip, int port, HWND hNotify, int timeoutSec);
void myclient_Close();
bool myclient_IsConnected();
bool myclient_Send(const void* data, int size);

// 마지막 오류 메시지 (운영체제 오류 문자열)
const WCHAR* myclient_GetError();
