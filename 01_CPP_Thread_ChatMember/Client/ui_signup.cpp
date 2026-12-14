// ui_signup.cpp - 회원가입 대화상자
//  1) [중복 확인] -> PACK_IDCHECK_REQ 전송 -> 응답은 메인 창이 받아 WM_APP_RESULT 로 전달
//  2) [가입하기]  -> 모든 입력값 검증 -> PACK_SIGNUP_REQ 전송 -> 성공 응답 시 대화상자 종료
#include "std.h"

static WCHAR g_checkedId[MAX_ID] = L"";     // 중복 확인을 통과한 아이디

static void Warn(HWND hDlg, int ctrlId, const WCHAR* msg)
{
    MessageBox(hDlg, msg, TEXT("입력 오류"), MB_ICONWARNING);
    HWND h = GetDlgItem(hDlg, ctrlId);
    SetFocus(h);
    SendMessage(h, EM_SETSEL, 0, -1);
}

static void OnIdCheck(HWND hDlg)
{
    PACK_IDCHECK pack = pack_Make<PACK_IDCHECK>(PACK_IDCHECK_REQ);
    GetDlgItemText(hDlg, IDC_SU_ID, pack.id, MAX_ID);
    str_Trim(pack.id);

    const WCHAR* err = NULL;
    if (!valid_Id(pack.id, &err)) { Warn(hDlg, IDC_SU_ID, err); return; }

    ma_SendPacket(&pack, sizeof(pack));
}

static void OnSignup(HWND hDlg)
{
    PACK_SIGNUP pack = pack_Make<PACK_SIGNUP>(PACK_SIGNUP_REQ);
    WCHAR pw2[MAX_PW];
    BOOL ageOk = FALSE;

    GetDlgItemText(hDlg, IDC_SU_ID, pack.id, MAX_ID);
    GetDlgItemText(hDlg, IDC_SU_PW, pack.pw, MAX_PW);
    GetDlgItemText(hDlg, IDC_SU_PW2, pw2, MAX_PW);
    GetDlgItemText(hDlg, IDC_SU_NAME, pack.name, MAX_NAME);
    GetDlgItemText(hDlg, IDC_SU_PHONE, pack.phone, MAX_PHONE);
    pack.age = (int)GetDlgItemInt(hDlg, IDC_SU_AGE, &ageOk, FALSE);
    str_Trim(pack.id); str_Trim(pack.name); str_Trim(pack.phone);

    const WCHAR* err = NULL;
    if (!valid_Id(pack.id, &err))               { Warn(hDlg, IDC_SU_ID, err); return; }
    if (wcscmp(g_checkedId, pack.id) != 0)      { Warn(hDlg, IDC_SU_ID, L"아이디 중복 확인을 해주세요."); return; }
    if (!valid_Pw(pack.pw, &err))               { Warn(hDlg, IDC_SU_PW, err); return; }
    if (wcscmp(pack.pw, pw2) != 0)              { Warn(hDlg, IDC_SU_PW2, L"비밀번호 확인이 일치하지 않습니다."); return; }
    if (!valid_Name(pack.name, &err))           { Warn(hDlg, IDC_SU_NAME, err); return; }
    if (!valid_Phone(pack.phone, &err))         { Warn(hDlg, IDC_SU_PHONE, err); return; }
    if (!ageOk || !valid_Age(pack.age, &err))   { Warn(hDlg, IDC_SU_AGE, err ? err : L"나이를 숫자로 입력하세요."); return; }

    if (ma_SendPacket(&pack, sizeof(pack)))
        EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);   // 응답 올 때까지 중복 클릭 방지
}

static void OnResult(HWND hDlg, int type, PACK_RESULT* p)
{
    SAFE_TERM(p->message);
    if (type == PACK_IDCHECK_RES)
    {
        if (p->result == RESULT_SUCCESS)
        {
            GetDlgItemText(hDlg, IDC_SU_ID, g_checkedId, MAX_ID);
            str_Trim(g_checkedId);
            SetDlgItemText(hDlg, IDC_SU_HINT, TEXT("✔ 사용 가능한 아이디입니다."));
            SetFocus(GetDlgItem(hDlg, IDC_SU_PW));
        }
        else
        {
            g_checkedId[0] = 0;
            Warn(hDlg, IDC_SU_ID, p->message);
        }
    }
    else if (type == PACK_SIGNUP_RES)
    {
        EnableWindow(GetDlgItem(hDlg, IDOK), TRUE);
        MessageBox(hDlg, p->message, TEXT("회원가입"), p->result ? MB_ICONINFORMATION : MB_ICONWARNING);
        if (p->result == RESULT_SUCCESS)
        {
            // 가입한 아이디를 메인 화면 로그인 칸에 채워준다.
            WCHAR id[MAX_ID];
            GetDlgItemText(hDlg, IDC_SU_ID, id, MAX_ID);
            SetDlgItemText(GetParent(hDlg), IDC_EDIT_ID, id);
            EndDialog(hDlg, IDOK);
        }
    }
}

static INT_PTR CALLBACK SignupProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        g_checkedId[0] = 0;
        ma_SetSubDialog(hDlg);
        SendDlgItemMessage(hDlg, IDC_SU_ID, EM_LIMITTEXT, 12, 0);
        SendDlgItemMessage(hDlg, IDC_SU_PW, EM_LIMITTEXT, 20, 0);
        SendDlgItemMessage(hDlg, IDC_SU_PW2, EM_LIMITTEXT, 20, 0);
        SendDlgItemMessage(hDlg, IDC_SU_NAME, EM_LIMITTEXT, 10, 0);
        SendDlgItemMessage(hDlg, IDC_SU_PHONE, EM_LIMITTEXT, 13, 0);
        SendDlgItemMessage(hDlg, IDC_SU_AGE, EM_LIMITTEXT, 3, 0);
        SendDlgItemMessage(hDlg, IDC_SU_PHONE, EM_SETCUEBANNER, TRUE, (LPARAM)L"010-1234-5678");
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDC_SU_IDCHECK: OnIdCheck(hDlg); return TRUE;
        case IDOK:           OnSignup(hDlg);  return TRUE;
        case IDCANCEL:       EndDialog(hDlg, IDCANCEL); return TRUE;
        case IDC_SU_ID:
            // 아이디를 바꾸면 중복 확인을 다시 해야 한다.
            if (HIWORD(wParam) == EN_CHANGE && g_checkedId[0])
            {
                g_checkedId[0] = 0;
                SetDlgItemText(hDlg, IDC_SU_HINT, TEXT("아이디가 변경되었습니다. 중복 확인을 다시 해주세요."));
            }
            return TRUE;
        }
        break;

    case WM_APP_RESULT:
        OnResult(hDlg, (int)wParam, (PACK_RESULT*)lParam);
        return TRUE;

    case WM_DESTROY:
        ma_SetSubDialog(NULL);
        break;
    }
    return FALSE;
}

void ui_signup_Show(HWND hParent)
{
    DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_SIGNUP), hParent, SignupProc);
}
