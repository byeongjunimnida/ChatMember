// ui_member.h - 회원 정보 조회/수정 대화상자 (모달)
#pragma once

// editable : 본인 또는 관리자이면 true (수정 가능)
void ui_member_Show(HWND hParent, const MemberInfo* info, bool editable);
