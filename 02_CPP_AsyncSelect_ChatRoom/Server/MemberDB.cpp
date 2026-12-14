// MemberDB.cpp
// CSV 형식 (UTF-8) : id,pwHash,name,phone,email,grade,banned,joinDate,lastLogin,loginCount
// 입력값 검증 규칙상 각 필드에 쉼표가 들어갈 수 없으므로 단순 분리로 처리한다.
#include "std.h"
#include <fstream>
#include <sstream>

static std::vector<std::wstring> Split(const std::wstring& line, wchar_t sep)
{
    std::vector<std::wstring> out;
    std::wstringstream ss(line);
    std::wstring item;
    while (std::getline(ss, item, sep))
        out.push_back(item);
    if (!line.empty() && line.back() == sep)
        out.push_back(L"");
    return out;
}

bool CMemberDB::Load(const std::wstring& path)
{
    m_path = path;
    m_map.clear();

    std::ifstream file(path, std::ios::binary);
    if (file.is_open())
    {
        std::stringstream ss;
        ss << file.rdbuf();
        std::string text = ss.str();
        if (text.size() >= 3 && (unsigned char)text[0] == 0xEF)     // UTF-8 BOM 제거
            text = text.substr(3);

        std::wstringstream lines(Util::FromUtf8(text));
        std::wstring line;
        int lineNo = 0, skipped = 0;
        while (std::getline(lines, line))
        {
            lineNo++;
            if (!line.empty() && line.back() == L'\r') line.pop_back();
            if (lineNo == 1 || line.empty()) continue;      // 헤더 줄

            std::vector<std::wstring> f = Split(line, L',');
            if (f.size() != 10) { skipped++; continue; }

            MemberRecord m;
            m.id = f[0]; m.pwHash = f[1]; m.name = f[2]; m.phone = f[3]; m.email = f[4];
            m.grade = _wtoi(f[5].c_str());
            m.banned = f[6] == L"1";
            m.joinDate = f[7]; m.lastLogin = f[8];
            m.loginCount = _wtoi(f[9].c_str());
            m_map[m.id] = m;
        }
        LOG(L"[DB] 회원 %d명 로드 (%s)%s", (int)m_map.size(), path.c_str(),
            skipped ? Util::Format(L" - 손상된 줄 %d개 무시", skipped).c_str() : L"");
    }
    else
        LOG(L"[DB] 회원 파일이 없어 새로 만듭니다.");

    if (!Exists(L"admin"))
    {
        Insert(L"admin", L"admin1234!", L"관리자", L"010-0000-0000", L"admin@chat.com", GRADE_ADMIN);
        LOG(L"[DB] 기본 관리자 계정 생성 (admin / admin1234!)");
    }
    return true;
}

bool CMemberDB::Save()
{
    // 임시 파일에 먼저 쓰고 교체 -> 저장 도중 오류가 나도 기존 파일이 깨지지 않는다.
    std::wstring tmp = m_path + L".tmp";
    std::ofstream file(tmp, std::ios::binary | std::ios::trunc);
    if (!file.is_open())
    {
        LOG(L"[오류] 회원 파일 저장 실패 : %s", tmp.c_str());
        return false;
    }

    std::wstring text = L"id,pwHash,name,phone,email,grade,banned,joinDate,lastLogin,loginCount\r\n";
    for (auto& kv : m_map)
    {
        const MemberRecord& m = kv.second;
        text += m.id + L"," + m.pwHash + L"," + m.name + L"," + m.phone + L"," + m.email + L","
              + std::to_wstring(m.grade) + L"," + (m.banned ? L"1" : L"0") + L","
              + m.joinDate + L"," + m.lastLogin + L"," + std::to_wstring(m.loginCount) + L"\r\n";
    }
    file << "\xEF\xBB\xBF" << Util::ToUtf8(text);    // 엑셀에서 열 수 있도록 BOM 포함
    file.close();

    if (!MoveFileExW(tmp.c_str(), m_path.c_str(), MOVEFILE_REPLACE_EXISTING))
    {
        LOG(L"[오류] 회원 파일 교체 실패 : %s", Util::SocketError(GetLastError()).c_str());
        return false;
    }
    return true;
}

CMemberDB::Result CMemberDB::Insert(const std::wstring& id, const std::wstring& pw, const std::wstring& name,
                                    const std::wstring& phone, const std::wstring& email, int grade)
{
    if (Exists(id))
        return DUPLICATE;

    MemberRecord m;
    m.id = id;
    m.pwHash = Util::HashPassword(id, pw);
    m.name = name;
    m.phone = phone;
    m.email = email;
    m.grade = grade;
    m.joinDate = Util::Now(L"%04d-%02d-%02d %02d:%02d");
    m.lastLogin = L"-";
    m_map[id] = m;
    Save();
    return OK;
}

// info : LOCKED 이면 남은 초, WRONG_PW 이면 남은 시도 횟수
CMemberDB::Result CMemberDB::Login(const std::wstring& id, const std::wstring& pw, MemberRecord** out, int* info)
{
    MemberRecord* m = Find(id);
    if (!m)
        return NOT_FOUND;

    ULONGLONG now = GetTickCount64();
    if (m->lockUntil > now)
    {
        *info = (int)((m->lockUntil - now) / 1000) + 1;
        return LOCKED;
    }
    if (m->pwHash != Util::HashPassword(id, pw))
    {
        if (++m->failCount >= MAX_FAIL)
        {
            m->failCount = 0;
            m->lockUntil = now + LOCK_SEC * 1000ULL;
            *info = LOCK_SEC;
            return LOCKED;
        }
        *info = MAX_FAIL - m->failCount;
        return WRONG_PW;
    }
    if (m->banned)
        return BANNED;

    m->failCount = 0;
    m->loginCount++;
    m->lastLogin = Util::Now(L"%04d-%02d-%02d %02d:%02d");
    Save();
    *out = m;
    return OK;
}

CMemberDB::Result CMemberDB::CheckPassword(const std::wstring& id, const std::wstring& pw)
{
    MemberRecord* m = Find(id);
    if (!m) return NOT_FOUND;
    return m->pwHash == Util::HashPassword(id, pw) ? OK : WRONG_PW;
}

CMemberDB::Result CMemberDB::ChangePassword(const std::wstring& id, const std::wstring& oldPw, const std::wstring& newPw)
{
    Result r = CheckPassword(id, oldPw);
    if (r != OK) return r;
    Find(id)->pwHash = Util::HashPassword(id, newPw);
    Save();
    return OK;
}

MemberRecord* CMemberDB::Find(const std::wstring& id)
{
    auto it = m_map.find(id);
    return it == m_map.end() ? nullptr : &it->second;
}

bool CMemberDB::Update(const std::wstring& id, const std::wstring& name, const std::wstring& phone, const std::wstring& email)
{
    MemberRecord* m = Find(id);
    if (!m) return false;
    m->name = name;
    m->phone = phone;
    m->email = email;
    Save();
    return true;
}

bool CMemberDB::SetGrade(const std::wstring& id, int grade)
{
    MemberRecord* m = Find(id);
    if (!m) return false;
    m->grade = grade;
    Save();
    return true;
}

bool CMemberDB::SetBanned(const std::wstring& id, bool banned)
{
    MemberRecord* m = Find(id);
    if (!m) return false;
    m->banned = banned;
    Save();
    return true;
}

bool CMemberDB::Remove(const std::wstring& id)
{
    if (m_map.erase(id) == 0) return false;
    Save();
    return true;
}

std::vector<MemberRecord*> CMemberDB::Search(int field, const std::wstring& keyword)
{
    std::vector<MemberRecord*> out;
    for (auto& kv : m_map)
    {
        MemberRecord& m = kv.second;
        bool match = keyword.empty();
        if (!match)
        {
            switch (field)
            {
            case FIELD_ID:    match = m.id.find(keyword) != std::wstring::npos; break;
            case FIELD_NAME:  match = m.name.find(keyword) != std::wstring::npos; break;
            case FIELD_PHONE: match = m.phone.find(keyword) != std::wstring::npos; break;
            default:
                match = m.id.find(keyword) != std::wstring::npos || m.name.find(keyword) != std::wstring::npos
                     || m.phone.find(keyword) != std::wstring::npos || m.email.find(keyword) != std::wstring::npos;
            }
        }
        if (match) out.push_back(&m);
    }
    return out;
}
