// Packet.h - 가변 길이 패킷 직렬화 클래스
//
//  [쓰기]  CPacket pk(PacketType::C_LOGIN);
//          pk << id << pw;
//          send(sock, pk.Data(), pk.Size(), 0);
//
//  [읽기]  CPacket pk(buffer, size);
//          std::wstring id, pw;
//          pk >> id >> pw;
//          if (pk.IsError()) ...   // 데이터가 부족하거나 변조된 경우
#pragma once
#include <vector>
#include <string>
#include <cstring>
#include "Protocol.h"

class CPacket
{
public:
    // 보내기용 : 헤더 공간을 확보하고 type 기록
    explicit CPacket(PacketType type)
        : m_buf(HEADER_SIZE, 0), m_read(HEADER_SIZE), m_error(false)
    {
        uint16_t t = (uint16_t)type;
        memcpy(&m_buf[2], &t, 2);
        UpdateSize();
    }

    // 받기용 : 수신한 완전한 패킷 1개를 복사
    CPacket(const char* data, int size)
        : m_buf(data, data + size), m_read(HEADER_SIZE), m_error(size < HEADER_SIZE)
    {
    }

    PacketType Type() const
    {
        uint16_t t = 0;
        if (m_buf.size() >= HEADER_SIZE) memcpy(&t, &m_buf[2], 2);
        return (PacketType)t;
    }

    const char* Data() const { return m_buf.data(); }
    int Size() const         { return (int)m_buf.size(); }
    bool IsError() const     { return m_error; }

    //----------------------------------------------------- 쓰기
    CPacket& operator<<(int v)                { Append(&v, sizeof(v)); return *this; }
    CPacket& operator<<(uint32_t v)           { Append(&v, sizeof(v)); return *this; }
    CPacket& operator<<(bool v)               { int i = v ? 1 : 0; return *this << i; }
    CPacket& operator<<(const std::wstring& s)
    {
        uint16_t len = (uint16_t)(s.size() > 1000 ? 1000 : s.size());
        Append(&len, 2);
        Append(s.data(), len * sizeof(wchar_t));
        return *this;
    }
    CPacket& operator<<(const wchar_t* s)     { return *this << std::wstring(s ? s : L""); }

    //----------------------------------------------------- 읽기 (부족하면 m_error = true)
    CPacket& operator>>(int& v)               { Read(&v, sizeof(v)); return *this; }
    CPacket& operator>>(uint32_t& v)          { Read(&v, sizeof(v)); return *this; }
    CPacket& operator>>(bool& v)              { int i = 0; Read(&i, sizeof(i)); v = (i != 0); return *this; }
    CPacket& operator>>(std::wstring& s)
    {
        uint16_t len = 0;
        if (!Read(&len, 2) || len > 1000) { m_error = true; s.clear(); return *this; }
        s.resize(len);
        if (len > 0 && !Read(&s[0], len * sizeof(wchar_t))) s.clear();
        return *this;
    }

private:
    void Append(const void* p, size_t n)
    {
        const char* c = (const char*)p;
        m_buf.insert(m_buf.end(), c, c + n);
        UpdateSize();
    }
    bool Read(void* p, size_t n)
    {
        if (m_error || m_read + n > m_buf.size()) { m_error = true; return false; }
        memcpy(p, &m_buf[m_read], n);
        m_read += n;
        return true;
    }
    void UpdateSize()
    {
        uint16_t size = (uint16_t)m_buf.size();
        memcpy(&m_buf[0], &size, 2);
    }

    std::vector<char> m_buf;
    size_t m_read;
    bool m_error;
};

//-----------------------------------------------------------------------------
// 수신 버퍼 : 스트림으로 들어오는 바이트를 모아 완성된 패킷 단위로 꺼낸다.
//-----------------------------------------------------------------------------
class CRecvBuffer
{
public:
    void Push(const char* data, int len) { m_buf.insert(m_buf.end(), data, data + len); }

    // 완성된 패킷이 있으면 out 에 담고 1, 아직 부족하면 0, 비정상 크기면 -1
    int Pop(std::vector<char>& out)
    {
        if (m_buf.size() < HEADER_SIZE) return 0;
        uint16_t size = 0;
        memcpy(&size, m_buf.data(), 2);
        if (size < HEADER_SIZE || size > MAX_PACKET) return -1;
        if (m_buf.size() < size) return 0;

        out.assign(m_buf.begin(), m_buf.begin() + size);
        m_buf.erase(m_buf.begin(), m_buf.begin() + size);
        return 1;
    }
    void Clear() { m_buf.clear(); }

private:
    std::vector<char> m_buf;
};

//-----------------------------------------------------------------------------
// 회원 정보 (직렬화 포함)
//-----------------------------------------------------------------------------
struct MemberData
{
    std::wstring id;
    std::wstring name;
    std::wstring phone;
    std::wstring email;
    int grade = GRADE_NORMAL;
    bool banned = false;
    bool online = false;
    std::wstring joinDate;
    std::wstring lastLogin;
    int loginCount = 0;
};

inline CPacket& operator<<(CPacket& pk, const MemberData& m)
{
    return pk << m.id << m.name << m.phone << m.email << m.grade << m.banned << m.online
              << m.joinDate << m.lastLogin << m.loginCount;
}

inline CPacket& operator>>(CPacket& pk, MemberData& m)
{
    return pk >> m.id >> m.name >> m.phone >> m.email >> m.grade >> m.banned >> m.online
              >> m.joinDate >> m.lastLogin >> m.loginCount;
}
