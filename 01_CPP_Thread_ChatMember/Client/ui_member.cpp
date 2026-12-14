// ui_member.cpp - 회원 정보 조회/수정 대화상자
#include "std.h"

static MemberInfo g_info;
static bool g_editable;

static void Warn(HWND hDlg, int ctrlId, const WCHAR* msg)
{
    MessageBox(hDlg, msg, TEXT("입력 오류"), MB_ICONWARNING);
    HWND h = GetDlgItem(hDlg, ctrlId);
    SetFocus(h);
    SendMessage(h, EM_SETSEL, 0, -1);
}

static void OnInit(HWND hDlg)
{
    ma_SetSubDialog(hDlg);

    SetDlgItemText(hDlg, IDC_SU_ID, g_info.id);
    SetDlgItemText(hDlg, IDC_SU_NAME, g_info.name);
    SetDlgItemText(hDlg, IDC_SU_PHONE, g_info.phone);
    SetDlgItemInt(hDlg, IDC_SU_AGE, g_info.age, FALSE);
    SetDlgItemText(hDlg, IDC_SU_GRADE, g_info.grade == GRADE_ADMIN ? TEXT("관리자") : TEXT("일반 회원"));
    SetDlgItemText(hDlg, IDC_SU_ONLINE, g_info.online ? TEXT("● 접속 중") : TEXT("○ 오프라인"));

    TCHAR buf[64];
    _stprintf_s(buf, TEXT("%04d-%02d-%02d %02d:%02d"), g_info.joinDate.wYear, g_info.joinDate.wMonth,
        g_info.joinDate.wDay, g_info.joinDate.wHour, g_info.joinDate.wMinute);
    SetDlgItemText(hDlg, IDC_SU_JOIN, buf);

    SendDlgItemMessage(hDlg, IDC_SU_NAME, EM_LIMITTEXT, 10, 0);
    SendDlgItemMessage(hDlg, IDC_SU_PHONE, EM_LIMITTEXT, 13, 0);
    SendDlgItemMessage(hDlg, IDC_SU_AGE, EM_LIMITTEXT, 3, 0);
    SendDlgItemMessage(hDlg, IDC_SU_PW, EM_LIMITTEXT, 20, 0);
    SendDlgItemMessage(hDlg, IDC_SU_PW2, EM_LIMITTEXT, 20, 0);

    // 수정 권한이 없으면 읽기 전용
    if (!g_editable)
    {
        int ids[] = { IDC_SU_NAME, IDC_SU_PHONE, IDC_SU_AGE };
        for (int id : ids)
            SendDlgItemMessage(hDlg, id, EM_SETREADONLY, TRUE, 0);
        EnableWindow(GetDlgItem(hDlg, IDC_SU_PW), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDC_SU_PW2), FALSE);
        ShowWindow(GetDlgItem(hDlg, IDOK), SW_HIDE);
        SetDlgItemText(hDlg, IDC_SU_HINT, TEXT("다른 회원의 정보는 조회만 가능합니다."));
        SetWindowText(hDlg, TEXT("회원 정보 조회"));
    }
    else
        SetWindowText(hDlg, wcscmp(g_info.id, ma_GetMyInfo()->id) == 0 ? TEXT("내 정보 수정") : TEXT("회원 정보 수정 (관리자)"));
}

static void OnUpdate(HWND hDlg)
{
    PACK_MEMBER_UPDATE pack = pack_Make<PACK_MEMBER_UPDATE>(PACK_MEMBER_UPDATE_REQ);
    WCHAR pw2[MAX_PW];
    BOOL ageOk = FALSE;

    wcscpy_s(pack.id, g_info.id);
    GetDlgItemText(hDlg, IDC_SU_NAME, pack.name, MAX_NAME);
    GetDlgItemText(hDlg, IDC_SU_PHONE, pack.phone, MAX_PHONE);
    GetDlgItemText(hDlg, IDC_SU_PW, pack.newPw, MAX_PW);
    GetDlgItemText(hDlg, IDC_SU_PW2, pw2, MAX_PW);
    pack.age = (int)GetDlgItemInt(hDlg, IDC_SU_AGE, &ageOk, FALSE);
    str_Trim(pack.name); str_Trim(pack.phone);

    const WCHAR* err = NULL;
    if (!valid_Name(pack.name, &err))           { Warn(hDlg, IDC_SU_NAME, err); return; }
    if (!valid_Phone(pack.phone, &err))         { Warn(hDlg, IDC_SU_PHONE, err); return; }
    if (!ageOk || !valid_Age(pack.age, &err))   { Warn(hDlg, IDC_SU_AGE, err ? err : L"나이를 숫자로 입력하세요."); return; }
    if (pack.newPw[0] != 0)
    {
        if (!valid_Pw(pack.newPw, &err))        { Warn(hDlg, IDC_SU_PW, err); return; }
        if (wcscmp(pack.newPw, pw2) != 0)       { Warn(hDlg, IDC_SU_PW2, L"새 비밀번호 확인이 일치하지 않습니다."); return; }
    }

    // 변경 사항이 없으면 전송하지 않는다.
    if (pack.newPw[0] == 0 && wcscmp(pack.name, g_info.name) == 0 && wcscmp(pack.phone, g_info.phone) == 0 && pack.age == g_info.age)
    {
        MessageBox(hDlg, TEXT("변경된 내용이 없습니다."), TEXT("알림"), MB_ICONINFORMATION);
        return;
    }

    if (ma_SendPacket(&pack, sizeof(pack)))
        EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
}

static INT_PTR CALLBACK MemberProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        OnInit(hDlg);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:     if (g_editable) OnUpdate(hDlg); return TRUE;
        case IDCANCEL: EndDialog(hDlg, IDCANCEL);      return TRUE;
        }
        break;

    case WM_APP_RESULT:
        if (wParam == PACK_MEMBER_UPDATE_RES)
        {
            PACK_RESULT* p = (PACK_RESULT*)lParam;
            EnableWindow(GetDlgItem(hDlg, IDOK), TRUE);
            MessageBox(hDlg, p->message, TEXT("회원 정보 수정"), p->result ? MB_ICONINFORMATION : MB_ICONWARNING);
            if (p->result == RESULT_SUCCESS)
                EndDialog(hDlg, IDOK);
        }
        return TRUE;

    case WM_DESTROY:
        ma_SetSubDialog(NULL);
        break;
    }
    return FALSE;
}

void ui_member_Show(HWND hParent, const MemberInfo* info, bool editable)
{
    g_info = *info;
    SAFE_TERM(g_info.id); SAFE_TERM(g_info.name); SAFE_TERM(g_info.phone);
    g_editable = editable;
    DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_MEMBER), hParent, MemberProc);
}
