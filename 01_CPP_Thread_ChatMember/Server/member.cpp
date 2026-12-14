// member.cpp - 회원 데이터 관리
// 여러 클라이언트 스레드가 동시에 접근하므로 CRITICAL_SECTION 으로 보호한다.
#include "std.h"
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

static Member g_members[MAX_MEMBER];
static int g_count = 0;
static CRITICAL_SECTION g_cs;

#define FILE_MAGIC      0x42444D43      // "CMDB"
#define FILE_VERSION    1

//---------------------------------------------------------------------
// 내부 함수
//---------------------------------------------------------------------
static int FindIndex(const WCHAR* id)
{
    for (int i = 0; i < g_count; i++)
        if (wcscmp(g_members[i].id, id) == 0)
            return i;
    return -1;
}

// 비밀번호를 그대로 저장하지 않고 SHA-256 해시로 저장한다.
void member_HashPassword(const WCHAR* pw, WCHAR* outHash)
{
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    BYTE digest[32] = { 0 };

    // 솔트(고정 문자열)를 붙여 단순 사전공격을 어렵게 한다.
    WCHAR salted[MAX_PW + 32];
    swprintf_s(salted, L"wb44::%s::chat", pw);

    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0) == 0)
    {
        if (BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0) == 0)
        {
            BCryptHashData(hHash, (PUCHAR)salted, (ULONG)(wcslen(salted) * sizeof(WCHAR)), 0);
            BCryptFinishHash(hHash, digest, sizeof(digest), 0);
            BCryptDestroyHash(hHash);
        }
        BCryptCloseAlgorithmProvider(hAlg, 0);
    }

    for (int i = 0; i < 32; i++)
        swprintf_s(outHash + i * 2, 3, L"%02x", digest[i]);
    outHash[64] = 0;
}

void member_ToInfo(const Member* m, MemberInfo* info)
{
    ZeroMemory(info, sizeof(MemberInfo));
    wcscpy_s(info->id, m->id);
    wcscpy_s(info->name, m->name);
    wcscpy_s(info->phone, m->phone);
    info->age = m->age;
    info->grade = m->grade;
    info->joinDate = m->joinDate;
    info->online = myserver_IsLogin(m->id) ? TRUE : FALSE;
}

//---------------------------------------------------------------------
// 파일 입출력 (바이너리 : [MAGIC][VERSION][COUNT][Member * COUNT])
//---------------------------------------------------------------------
static bool LoadFile()
{
    HANDLE hFile = CreateFile(MEMBER_FILE, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    DWORD read = 0;
    int header[3] = { 0 };
    bool ok = false;
    if (ReadFile(hFile, header, sizeof(header), &read, NULL) && read == sizeof(header)
        && header[0] == FILE_MAGIC && header[1] == FILE_VERSION
        && header[2] >= 0 && header[2] <= MAX_MEMBER)
    {
        DWORD need = sizeof(Member) * header[2];
        if (need == 0 || (ReadFile(hFile, g_members, need, &read, NULL) && read == need))
        {
            g_count = header[2];
            ok = true;
        }
    }
    CloseHandle(hFile);
    return ok;
}

bool member_Save()
{
    EnterCriticalSection(&g_cs);
    bool ok = false;
    HANDLE hFile = CreateFile(MEMBER_FILE, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        DWORD written = 0;
        int header[3] = { FILE_MAGIC, FILE_VERSION, g_count };
        ok = WriteFile(hFile, header, sizeof(header), &written, NULL)
            && WriteFile(hFile, g_members, sizeof(Member) * g_count, &written, NULL);
        CloseHandle(hFile);
    }
    LeaveCriticalSection(&g_cs);

    if (!ok)
        ui_Log(TEXT("[오류] 회원 파일 저장 실패 (%d)"), GetLastError());
    return ok;
}

//---------------------------------------------------------------------
// 초기화 / 종료
//---------------------------------------------------------------------
//[공부 메모] 동기화 (0914 공유메모리 수업)
//  클라이언트마다 WorkThread 가 있어서 회원 배열에 동시에 접근할 수 있다.
//  CRITICAL_SECTION : 같은 프로세스 안의 스레드끼리만 쓰는 가벼운 동기화 객체 (Mutex 보다 빠름)
//  Enter 했으면 return 전에 반드시 Leave -> 빠뜨리면 다른 스레드가 영원히 대기
void member_Init()
{
    InitializeCriticalSection(&g_cs);

    if (LoadFile())
        ui_Log(TEXT("[회원] 회원 파일 로드 완료 : %d명"), g_count);
    else
        ui_Log(TEXT("[회원] 회원 파일이 없거나 손상되어 새로 시작합니다."));

    // 관리자 계정이 없으면 기본 생성 (admin / admin1234)
    if (!member_Exists(L"admin"))
    {
        member_Insert(L"admin", L"admin1234", L"관리자", L"010-0000-0000", 30, GRADE_ADMIN);
        ui_Log(TEXT("[회원] 기본 관리자 계정 생성 (admin / admin1234)"));
    }
}

void member_Exit()
{
    member_Save();
    DeleteCriticalSection(&g_cs);
}

//---------------------------------------------------------------------
// CRUD
//---------------------------------------------------------------------
int member_Insert(const WCHAR* id, const WCHAR* pw, const WCHAR* name, const WCHAR* phone, int age, int grade)
{
    EnterCriticalSection(&g_cs);
    int ret = MEMBER_OK;
    if (FindIndex(id) != -1)
        ret = MEMBER_DUPLICATE;
    else if (g_count >= MAX_MEMBER)
        ret = MEMBER_FULL;
    else
    {
        Member* m = &g_members[g_count];
        ZeroMemory(m, sizeof(Member));
        wcscpy_s(m->id, id);
        member_HashPassword(pw, m->pwHash);
        wcscpy_s(m->name, name);
        wcscpy_s(m->phone, phone);
        m->age = age;
        m->grade = grade;
        GetLocalTime(&m->joinDate);
        g_count++;
    }
    LeaveCriticalSection(&g_cs);

    if (ret == MEMBER_OK)
        member_Save();
    return ret;
}

bool member_Exists(const WCHAR* id)
{
    EnterCriticalSection(&g_cs);
    bool b = FindIndex(id) != -1;
    LeaveCriticalSection(&g_cs);
    return b;
}

bool member_Find(const WCHAR* id, Member* out)
{
    EnterCriticalSection(&g_cs);
    int idx = FindIndex(id);
    if (idx != -1 && out != NULL)
        *out = g_members[idx];
    LeaveCriticalSection(&g_cs);
    return idx != -1;
}

bool member_Login(const WCHAR* id, const WCHAR* pw, Member* out)
{
    WCHAR hash[PW_HASH_LEN];
    member_HashPassword(pw, hash);

    EnterCriticalSection(&g_cs);
    int idx = FindIndex(id);
    bool ok = (idx != -1 && wcscmp(g_members[idx].pwHash, hash) == 0);
    if (ok)
    {
        GetLocalTime(&g_members[idx].lastLogin);
        g_members[idx].loginCount++;
        *out = g_members[idx];
    }
    LeaveCriticalSection(&g_cs);
    return ok;
}

bool member_Update(const WCHAR* id, const WCHAR* newPw, const WCHAR* name, const WCHAR* phone, int age)
{
    EnterCriticalSection(&g_cs);
    int idx = FindIndex(id);
    if (idx != -1)
    {
        Member* m = &g_members[idx];
        if (newPw != NULL && newPw[0] != 0)
            member_HashPassword(newPw, m->pwHash);
        wcscpy_s(m->name, name);
        wcscpy_s(m->phone, phone);
        m->age = age;
    }
    LeaveCriticalSection(&g_cs);

    if (idx != -1)
        member_Save();
    return idx != -1;
}

bool member_Delete(const WCHAR* id)
{
    EnterCriticalSection(&g_cs);
    int idx = FindIndex(id);
    if (idx != -1)
    {
        // 뒤의 데이터를 한 칸씩 앞으로 당긴다.
        for (int i = idx; i < g_count - 1; i++)
            g_members[i] = g_members[i + 1];
        g_count--;
    }
    LeaveCriticalSection(&g_cs);

    if (idx != -1)
        member_Save();
    return idx != -1;
}

int member_Count()
{
    EnterCriticalSection(&g_cs);
    int n = g_count;
    LeaveCriticalSection(&g_cs);
    return n;
}

int member_Search(const WCHAR* keyword, MemberInfo* out, int max, int* total)
{
    EnterCriticalSection(&g_cs);
    int n = 0, t = 0;
    for (int i = 0; i < g_count; i++)
    {
        if (keyword[0] != 0 && wcsstr(g_members[i].name, keyword) == NULL && wcsstr(g_members[i].id, keyword) == NULL)
            continue;
        if (n < max)
            member_ToInfo(&g_members[i], &out[n++]);
        t++;
    }
    LeaveCriticalSection(&g_cs);
    if (total) *total = t;
    return n;
}
