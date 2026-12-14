// packet.h
// 서버와 클라이언트가 함께 사용하는 "약속(프로토콜)" 정의
//
// [송수신 규칙]
//  - 모든 패킷은 PACKET_HEADER 로 시작한다.
//  - header.size : 패킷 전체 크기(헤더 포함), header.type : 패킷 종류
//  - 수신측은 헤더(8byte)를 먼저 recvn 으로 받고, 나머지(size - 8)를 다시 recvn 으로 받는다.
//  - 문자열은 모두 WCHAR(유니코드)로 고정 길이 배열에 담는다.
#pragma once
#include <Windows.h>

#define SERVER_PORT         9000
#define MAX_PACKET_SIZE     8192

#define MAX_ID              16
#define MAX_PW              32
#define MAX_NAME            20
#define MAX_PHONE           16
#define MAX_MSG             256
#define MAX_RESULT_MSG      64
#define MAX_LIST            40      // 한 번에 전송하는 최대 회원 수
#define MAX_USER            40      // 접속자 목록 최대 수

//-----------------------------------------------------------------------------
// 1. 패킷 종류 (Request : Client -> Server / Response, Notify : Server -> Client)
//-----------------------------------------------------------------------------
#define PACK_SIGNUP_REQ             1001    // 회원가입
#define PACK_SIGNUP_RES             1002
#define PACK_IDCHECK_REQ            1003    // 아이디 중복 확인
#define PACK_IDCHECK_RES            1004

#define PACK_LOGIN_REQ              1101    // 로그인
#define PACK_LOGIN_RES              1102
#define PACK_LOGOUT_REQ             1103    // 로그아웃

#define PACK_CHAT_REQ               2001    // 전체 채팅
#define PACK_CHAT_NOTIFY            2002
#define PACK_WHISPER_REQ            2003    // 귓속말
#define PACK_WHISPER_NOTIFY         2004
#define PACK_USERLIST_NOTIFY        2005    // 접속자 목록 갱신
#define PACK_SYSTEM_NOTIFY          2006    // 입장/퇴장/공지/강퇴

#define PACK_MEMBER_SELECT_REQ      3001    // 회원 1명 조회
#define PACK_MEMBER_SELECT_RES      3002
#define PACK_MEMBER_SELECTALL_REQ   3003    // 회원 전체 조회
#define PACK_MEMBER_SELECTALL_RES   3004
#define PACK_MEMBER_UPDATE_REQ      3005    // 회원 정보 수정
#define PACK_MEMBER_UPDATE_RES      3006
#define PACK_MEMBER_DELETE_REQ      3007    // 회원 삭제(탈퇴)
#define PACK_MEMBER_DELETE_RES      3008

// 처리 결과
#define RESULT_FAIL         0
#define RESULT_SUCCESS      1

// 회원 등급
#define GRADE_NORMAL        0
#define GRADE_ADMIN         9

//-----------------------------------------------------------------------------
// 2. 공통 구조체
//-----------------------------------------------------------------------------
struct PACKET_HEADER
{
    int size;       // 패킷 전체 크기
    int type;       // 패킷 종류
};

// 클라이언트에게 보여주는 회원 정보 (비밀번호 제외)
struct MemberInfo
{
    WCHAR id[MAX_ID];
    WCHAR name[MAX_NAME];
    WCHAR phone[MAX_PHONE];
    int age;
    int grade;
    BOOL online;
    SYSTEMTIME joinDate;
};

// 공통 응답(결과 + 메시지)
struct PACK_RESULT
{
    PACKET_HEADER header;
    int result;
    WCHAR message[MAX_RESULT_MSG];
};

//-----------------------------------------------------------------------------
// 3. 회원가입 / 로그인
//-----------------------------------------------------------------------------
struct PACK_SIGNUP
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];
    WCHAR pw[MAX_PW];
    WCHAR name[MAX_NAME];
    WCHAR phone[MAX_PHONE];
    int age;
};
typedef PACK_RESULT PACK_SIGNUP_ACK;

struct PACK_IDCHECK
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];
};
typedef PACK_RESULT PACK_IDCHECK_ACK;

struct PACK_LOGIN
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];
    WCHAR pw[MAX_PW];
};

struct PACK_LOGIN_ACK
{
    PACKET_HEADER header;
    int result;
    WCHAR message[MAX_RESULT_MSG];
    MemberInfo info;        // 성공 시 내 정보
};

struct PACK_LOGOUT
{
    PACKET_HEADER header;
};

//-----------------------------------------------------------------------------
// 4. 채팅
//-----------------------------------------------------------------------------
struct PACK_CHAT
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];       // 보낸 사람 (서버가 다시 채워서 보냄)
    WCHAR msg[MAX_MSG];
    SYSTEMTIME time;
};

struct PACK_WHISPER
{
    PACKET_HEADER header;
    WCHAR from[MAX_ID];
    WCHAR to[MAX_ID];
    WCHAR msg[MAX_MSG];
    SYSTEMTIME time;
};

struct PACK_USERLIST
{
    PACKET_HEADER header;
    int count;
    WCHAR ids[MAX_USER][MAX_ID];
};

struct PACK_SYSTEM
{
    PACKET_HEADER header;
    WCHAR msg[MAX_MSG];
};

//-----------------------------------------------------------------------------
// 5. 회원 관리
//-----------------------------------------------------------------------------
struct PACK_MEMBER_ID
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];
};
typedef PACK_MEMBER_ID PACK_MEMBER_SELECT, PACK_MEMBER_DELETE;
typedef PACK_RESULT    PACK_MEMBER_DELETE_ACK, PACK_MEMBER_UPDATE_ACK;

struct PACK_MEMBER_SELECT_ACK
{
    PACKET_HEADER header;
    int result;
    WCHAR message[MAX_RESULT_MSG];
    MemberInfo info;
};

struct PACK_MEMBER_SELECTALL
{
    PACKET_HEADER header;
    WCHAR keyword[MAX_NAME];    // 이름 검색어(빈 문자열이면 전체)
};

struct PACK_MEMBER_SELECTALL_ACK
{
    PACKET_HEADER header;
    int total;                  // 전체 결과 수
    int count;                  // 이번 패킷에 담긴 수 (최대 MAX_LIST)
    MemberInfo list[MAX_LIST];
};

struct PACK_MEMBER_UPDATE
{
    PACKET_HEADER header;
    WCHAR id[MAX_ID];
    WCHAR newPw[MAX_PW];        // 빈 문자열이면 비밀번호 변경 안 함
    WCHAR name[MAX_NAME];
    WCHAR phone[MAX_PHONE];
    int age;
};

// 수신한 고정 길이 문자열이 반드시 NULL 로 끝나도록 보장 (변조된 패킷 대비)
#define SAFE_TERM(s)    ((s)[_countof(s) - 1] = 0)

//-----------------------------------------------------------------------------
// 6. 패킷 생성 도우미 : 헤더를 채운 0 초기화 패킷을 만든다.
//-----------------------------------------------------------------------------
template <typename T>
inline T pack_Make(int type)
{
    T pack;
    ZeroMemory(&pack, sizeof(T));
    pack.header.size = sizeof(T);
    pack.header.type = type;
    return pack;
}
