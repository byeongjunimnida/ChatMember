// validate.h
// 입력값 검증 함수 모음 (클라이언트: 전송 전 1차 검증 / 서버: 수신 후 2차 검증)
// 검증 실패 시 false 를 반환하고 err 에 사용자에게 보여줄 메시지를 담는다.
#pragma once
#include <Windows.h>
#include <wchar.h>
#include <wctype.h>
#include "packet.h"

// 아이디 : 영문 소문자로 시작, 영문 소문자/숫자 4~12자
inline bool valid_Id(const WCHAR* id, const WCHAR** err)
{
    size_t len = wcslen(id);
    if (len < 4 || len > 12)            { *err = L"아이디는 4~12자로 입력하세요."; return false; }
    if (!(id[0] >= L'a' && id[0] <= L'z')) { *err = L"아이디는 영문 소문자로 시작해야 합니다."; return false; }
    for (size_t i = 0; i < len; i++)
    {
        WCHAR c = id[i];
        if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9')))
        {
            *err = L"아이디는 영문 소문자와 숫자만 사용할 수 있습니다.";
            return false;
        }
    }
    return true;
}

// 비밀번호 : 6~20자, 영문과 숫자를 각각 1개 이상 포함
inline bool valid_Pw(const WCHAR* pw, const WCHAR** err)
{
    size_t len = wcslen(pw);
    if (len < 6 || len > 20) { *err = L"비밀번호는 6~20자로 입력하세요."; return false; }
    bool alpha = false, digit = false;
    for (size_t i = 0; i < len; i++)
    {
        if (iswalpha(pw[i]) && pw[i] < 128) alpha = true;
        else if (pw[i] >= L'0' && pw[i] <= L'9') digit = true;
        else if (pw[i] == L' ') { *err = L"비밀번호에 공백을 사용할 수 없습니다."; return false; }
    }
    if (!alpha || !digit) { *err = L"비밀번호는 영문과 숫자를 모두 포함해야 합니다."; return false; }
    return true;
}

// 이름 : 2~10자, 공백/특수문자 불가 (한글, 영문만)
inline bool valid_Name(const WCHAR* name, const WCHAR** err)
{
    size_t len = wcslen(name);
    if (len < 2 || len > 10) { *err = L"이름은 2~10자로 입력하세요."; return false; }
    for (size_t i = 0; i < len; i++)
    {
        WCHAR c = name[i];
        bool hangul = (c >= 0xAC00 && c <= 0xD7A3);
        bool eng = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
        if (!hangul && !eng) { *err = L"이름은 한글 또는 영문만 입력할 수 있습니다."; return false; }
    }
    return true;
}

// 전화번호 : 010-1234-5678 형식
inline bool valid_Phone(const WCHAR* phone, const WCHAR** err)
{
    // 형식 : 3자리-3~4자리-4자리
    int part[3] = { 0, 0, 0 };
    int idx = 0;
    for (size_t i = 0; phone[i] != 0; i++)
    {
        if (phone[i] == L'-')
        {
            if (++idx > 2) break;
        }
        else if (phone[i] >= L'0' && phone[i] <= L'9') part[idx]++;
        else { idx = 99; break; }
    }
    if (idx != 2 || part[0] != 3 || part[1] < 3 || part[1] > 4 || part[2] != 4 || wcsncmp(phone, L"01", 2) != 0)
    {
        *err = L"전화번호는 010-1234-5678 형식으로 입력하세요.";
        return false;
    }
    return true;
}

// 나이 : 1 ~ 120
inline bool valid_Age(int age, const WCHAR** err)
{
    if (age < 1 || age > 120) { *err = L"나이는 1~120 사이의 숫자로 입력하세요."; return false; }
    return true;
}

// 채팅 메시지 : 공백만 있는 메시지 / 너무 긴 메시지 금지
inline bool valid_Message(const WCHAR* msg, const WCHAR** err)
{
    size_t len = wcslen(msg);
    if (len == 0) { *err = L"메시지를 입력하세요."; return false; }
    if (len >= MAX_MSG) { *err = L"메시지는 255자 이하로 입력하세요."; return false; }
    for (size_t i = 0; i < len; i++)
        if (!iswspace(msg[i])) return true;
    *err = L"공백만 입력할 수 없습니다.";
    return false;
}

// 문자열 앞뒤 공백 제거 (in-place)
inline void str_Trim(WCHAR* s)
{
    size_t len = wcslen(s);
    while (len > 0 && iswspace(s[len - 1])) s[--len] = 0;
    size_t start = 0;
    while (s[start] && iswspace(s[start])) start++;
    if (start > 0) memmove(s, s + start, (len - start + 1) * sizeof(WCHAR));
}
