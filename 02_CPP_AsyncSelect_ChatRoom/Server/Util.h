// Util.h - 문자열/시간/인코딩/해시 도우미
#pragma once

namespace Util
{
    // 현재 시각 문자열
    std::wstring Now(const wchar_t* fmt = L"%04d-%02d-%02d %02d:%02d:%02d");
    std::wstring TimeHM();          // "14:05"
    std::wstring Today();           // "20261214"

    // 인코딩 변환 (파일은 UTF-8 로 저장)
    std::string  ToUtf8(const std::wstring& w);
    std::wstring FromUtf8(const std::string& s);

    // 형식 문자열
    std::wstring Format(const wchar_t* fmt, ...);

    // SHA-256(솔트 + 비밀번호) 16진수 문자열
    std::wstring HashPassword(const std::wstring& id, const std::wstring& pw);

    // 소켓 오류 코드 -> 문자열
    std::wstring SocketError(int code);

    // 실행 파일이 있는 폴더 (끝에 \ 포함)
    std::wstring ExeDir();
}
