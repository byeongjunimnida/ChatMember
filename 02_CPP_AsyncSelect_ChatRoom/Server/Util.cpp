// Util.cpp
#include "std.h"
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#include <cstdarg>

namespace Util
{
    std::wstring Now(const wchar_t* fmt)
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        return Format(fmt, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    }

    std::wstring TimeHM()
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        return Format(L"%02d:%02d", st.wHour, st.wMinute);
    }

    std::wstring Today()
    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        return Format(L"%04d%02d%02d", st.wYear, st.wMonth, st.wDay);
    }

    std::string ToUtf8(const std::wstring& w)
    {
        if (w.empty()) return "";
        int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
        std::string s(n, 0);
        WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, NULL, NULL);
        return s;
    }

    std::wstring FromUtf8(const std::string& s)
    {
        if (s.empty()) return L"";
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
        std::wstring w(n, 0);
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
        return w;
    }

    std::wstring Format(const wchar_t* fmt, ...)
    {
        wchar_t buf[1024];
        va_list args;
        va_start(args, fmt);
        _vsnwprintf_s(buf, _TRUNCATE, fmt, args);
        va_end(args);
        return buf;
    }

    std::wstring HashPassword(const std::wstring& id, const std::wstring& pw)
    {
        // 아이디를 솔트로 사용 -> 같은 비밀번호라도 회원마다 해시가 달라진다.
        std::string data = ToUtf8(L"chatroom$" + id + L"$" + pw);
        BYTE digest[32] = { 0 };

        BCRYPT_ALG_HANDLE hAlg = NULL;
        if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) == 0)
        {
            BCryptHash(hAlg, NULL, 0, (PUCHAR)data.data(), (ULONG)data.size(), digest, sizeof(digest));
            BCryptCloseAlgorithmProvider(hAlg, 0);
        }

        std::wstring hex;
        for (BYTE b : digest)
            hex += Format(L"%02x", b);
        return hex;
    }

    std::wstring SocketError(int code)
    {
        wchar_t* msg = NULL;
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, NULL, code,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPWSTR)&msg, 0, NULL);
        std::wstring s = msg ? Validator::Trim(msg) : L"알 수 없는 오류";
        if (msg) LocalFree(msg);
        return Format(L"%s (코드 %d)", s.c_str(), code);
    }

    std::wstring ExeDir()
    {
        wchar_t path[MAX_PATH];
        GetModuleFileNameW(NULL, path, MAX_PATH);
        std::wstring s(path);
        return s.substr(0, s.find_last_of(L'\\') + 1);
    }
}
