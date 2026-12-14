// Validator.h - 정규식(std::wregex) 기반 입력값 검증
// 클라이언트(1차)와 서버(2차)가 같은 규칙을 사용한다.
#pragma once
#include <string>
#include <regex>

namespace Validator
{
    // 앞뒤 공백 제거
    inline std::wstring Trim(const std::wstring& s)
    {
        size_t b = s.find_first_not_of(L" \t\r\n");
        if (b == std::wstring::npos) return L"";
        size_t e = s.find_last_not_of(L" \t\r\n");
        return s.substr(b, e - b + 1);
    }

    // 성공 시 빈 문자열, 실패 시 오류 메시지 반환
    inline std::wstring Id(const std::wstring& v)
    {
        static const std::wregex re(L"^[a-z][a-z0-9_]{3,11}$");
        if (v.empty()) return L"아이디를 입력하세요.";
        if (!std::regex_match(v, re)) return L"아이디는 영문 소문자로 시작하는 4~12자(소문자, 숫자, _)입니다.";
        return L"";
    }

    inline std::wstring Password(const std::wstring& v)
    {
        static const std::wregex hasAlpha(L"[A-Za-z]");
        static const std::wregex hasDigit(L"[0-9]");
        static const std::wregex hasSpecial(L"[!@#$%^&*()_+\\-=\\[\\]{};':\",.<>/?]");
        if (v.size() < 8 || v.size() > 20) return L"비밀번호는 8~20자로 입력하세요.";
        if (v.find(L' ') != std::wstring::npos) return L"비밀번호에 공백을 쓸 수 없습니다.";
        if (!std::regex_search(v, hasAlpha) || !std::regex_search(v, hasDigit) || !std::regex_search(v, hasSpecial))
            return L"비밀번호는 영문, 숫자, 특수문자를 모두 포함해야 합니다.";
        return L"";
    }

    inline std::wstring Name(const std::wstring& v)
    {
        static const std::wregex re(L"^[가-힣a-zA-Z]{2,10}$");
        if (!std::regex_match(v, re)) return L"이름은 한글 또는 영문 2~10자로 입력하세요.";
        return L"";
    }

    inline std::wstring Phone(const std::wstring& v)
    {
        static const std::wregex re(L"^01[016789]-\\d{3,4}-\\d{4}$");
        if (!std::regex_match(v, re)) return L"전화번호 형식이 올바르지 않습니다. (예: 010-1234-5678)";
        return L"";
    }

    inline std::wstring Email(const std::wstring& v)
    {
        static const std::wregex re(L"^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$");
        if (v.size() > 50 || !std::regex_match(v, re)) return L"이메일 형식이 올바르지 않습니다. (예: user@mail.com)";
        return L"";
    }

    inline std::wstring Message(const std::wstring& v)
    {
        if (Trim(v).empty()) return L"메시지를 입력하세요.";
        if (v.size() > 300) return L"메시지는 300자 이하로 입력하세요.";
        return L"";
    }

    // 욕설/금칙어 필터 : 해당 단어를 *** 로 치환
    inline std::wstring FilterBadWords(std::wstring msg)
    {
        static const wchar_t* words[] = { L"바보", L"멍청이", L"fuck", L"shit" };
        for (const wchar_t* w : words)
        {
            std::wstring word(w);
            size_t pos = 0;
            while ((pos = msg.find(word, pos)) != std::wstring::npos)
            {
                msg.replace(pos, word.size(), std::wstring(word.size(), L'*'));
                pos += word.size();
            }
        }
        return msg;
    }
}
