// Protocol.h
// 서버/클라이언트 공통 프로토콜 정의
//
// [패킷 구조] (가변 길이)
//  +----------+----------+------------------------------+
//  | size (2) | type (2) |  payload (CPacket 으로 직렬화) |
//  +----------+----------+------------------------------+
//  - size : 헤더를 포함한 전체 길이
//  - 문자열 : [글자 수(2)][UTF-16 문자들] 형태로 직렬화
//
// WSAAsyncSelect 는 FD_READ 한 번에 패킷이 "잘려서" 또는 "여러 개 붙어서" 올 수 있으므로
// 수신측은 버퍼에 누적한 뒤 size 만큼 모였을 때 하나의 패킷으로 처리한다.
#pragma once
#include <cstdint>

#define DEFAULT_PORT        9100
#define MAX_PACKET          8192
#define HEADER_SIZE         4

#define HEARTBEAT_SEC       5       // 클라이언트 PING 주기
#define TIMEOUT_SEC         20      // 서버 : 이 시간 동안 아무 데이터도 없으면 연결 종료

enum class PacketType : uint16_t
{
    // 회원 / 인증
    C_SIGNUP = 100,     // id, pw, name, phone, email
    C_IDCHECK,          // id
    C_LOGIN,            // id, pw
    C_LOGOUT,
    S_LOGIN,            // result, msg, Member

    // 채팅방
    C_ROOM_LIST = 200,
    S_ROOM_LIST,        // count, [roomId, name, userCount]
    C_ROOM_ENTER,       // roomId
    S_ROOM_ENTER,       // result, roomId, roomName
    S_ROOM_USERS,       // count, [id, name, grade]
    C_CHAT,             // msg
    S_CHAT,             // roomId, id, name, grade, msg, time
    C_WHISPER,          // to, msg
    S_WHISPER,          // from, to, msg, time
    S_NOTICE,           // kind, msg

    // 연결 유지
    C_PING = 300,       // tick
    S_PONG,             // tick

    // 회원 관리
    C_MEMBER_LIST = 400,// field, keyword
    S_MEMBER_LIST,      // count, [Member]
    C_MEMBER_INFO,      // id
    S_MEMBER_INFO,      // result, msg, Member
    C_MEMBER_UPDATE,    // name, phone, email
    C_PW_CHANGE,        // oldPw, newPw
    C_WITHDRAW,         // pw

    // 관리자
    C_ADMIN_GRADE = 500,// id, grade
    C_ADMIN_BAN,        // id, ban
    C_ADMIN_KICK,       // id
    C_STATS,
    S_STATS,            // members, online, chats, uptimeSec

    // 공통 처리 결과
    S_RESULT = 900,     // reqType, result, msg
};

// 공지 종류
enum NoticeKind { NOTICE_INFO = 0, NOTICE_WARN = 1, NOTICE_ADMIN = 2 };

// 회원 등급
enum Grade { GRADE_NORMAL = 0, GRADE_VIP = 1, GRADE_ADMIN = 9 };

// 회원 검색 필드
enum SearchField { FIELD_ALL = 0, FIELD_ID, FIELD_NAME, FIELD_PHONE };

inline const wchar_t* GradeName(int grade)
{
    switch (grade)
    {
    case GRADE_VIP:   return L"VIP";
    case GRADE_ADMIN: return L"관리자";
    default:          return L"일반";
    }
}

// 채팅방 목록 (서버/클라이언트 공통)
#define ROOM_COUNT 4
static const wchar_t* ROOM_NAMES[ROOM_COUNT] = { L"로비", L"자유 수다방", L"스터디방", L"게임방" };
