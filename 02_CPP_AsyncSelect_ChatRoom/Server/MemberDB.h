// MemberDB.h - 회원 데이터 관리 (std::map + CSV 파일)
#pragma once

// 서버 내부용 회원 레코드 (비밀번호 해시, 로그인 실패 정보 포함)
struct MemberRecord : public MemberData
{
    std::wstring pwHash;
    int failCount = 0;              // 연속 로그인 실패 횟수 (메모리에만 유지)
    ULONGLONG lockUntil = 0;        // 잠금 해제 시각 (GetTickCount64)
};

class CMemberDB
{
public:
    enum Result { OK, DUPLICATE, NOT_FOUND, WRONG_PW, LOCKED, BANNED, INVALID };

    static const int MAX_FAIL = 5;          // 연속 5회 실패 시
    static const int LOCK_SEC = 60;         // 60초 동안 로그인 잠금

    bool Load(const std::wstring& path);
    bool Save();

    Result Insert(const std::wstring& id, const std::wstring& pw, const std::wstring& name,
                  const std::wstring& phone, const std::wstring& email, int grade = GRADE_NORMAL);
    Result Login(const std::wstring& id, const std::wstring& pw, MemberRecord** out, int* info);
    Result ChangePassword(const std::wstring& id, const std::wstring& oldPw, const std::wstring& newPw);
    Result CheckPassword(const std::wstring& id, const std::wstring& pw);

    MemberRecord* Find(const std::wstring& id);
    bool Exists(const std::wstring& id) { return Find(id) != nullptr; }
    bool Update(const std::wstring& id, const std::wstring& name, const std::wstring& phone, const std::wstring& email);
    bool SetGrade(const std::wstring& id, int grade);
    bool SetBanned(const std::wstring& id, bool banned);
    bool Remove(const std::wstring& id);

    std::vector<MemberRecord*> Search(int field, const std::wstring& keyword);
    int Count() const { return (int)m_map.size(); }

private:
    std::map<std::wstring, MemberRecord> m_map;     // key : 아이디 (자동 정렬)
    std::wstring m_path;
};
