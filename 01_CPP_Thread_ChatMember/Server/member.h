// member.h - 회원 데이터 관리 (메모리 + 파일 저장)
#pragma once

#define MEMBER_FILE     TEXT("members.dat")
#define MAX_MEMBER      1000
#define PW_HASH_LEN     65          // SHA-256 16진수 문자열(64) + NULL

// 서버 내부에서만 사용하는 회원 정보 (비밀번호 해시 포함)
struct Member
{
    WCHAR id[MAX_ID];
    WCHAR pwHash[PW_HASH_LEN];
    WCHAR name[MAX_NAME];
    WCHAR phone[MAX_PHONE];
    int age;
    int grade;
    SYSTEMTIME joinDate;
    SYSTEMTIME lastLogin;
    int loginCount;
};

// member_Insert 결과
#define MEMBER_OK           0
#define MEMBER_DUPLICATE    -1
#define MEMBER_FULL         -2

void member_Init();                 // 파일 로드 (+관리자 계정 기본 생성)
void member_Exit();
bool member_Save();

int  member_Insert(const WCHAR* id, const WCHAR* pw, const WCHAR* name, const WCHAR* phone, int age, int grade);
bool member_Exists(const WCHAR* id);
bool member_Find(const WCHAR* id, Member* out);
bool member_Login(const WCHAR* id, const WCHAR* pw, Member* out);
bool member_Update(const WCHAR* id, const WCHAR* newPw, const WCHAR* name, const WCHAR* phone, int age);
bool member_Delete(const WCHAR* id);
int  member_Count();

// keyword 가 이름 또는 아이디에 포함된 회원을 검색 (빈 문자열이면 전체)
int  member_Search(const WCHAR* keyword, MemberInfo* out, int max, int* total);

void member_ToInfo(const Member* m, MemberInfo* info);
void member_HashPassword(const WCHAR* pw, WCHAR* outHash);
