// MainDlg.h - 메인 화면 (채팅방 + 회원 관리 + 관리자 기능 + 자동 재접속)
#pragma once

// DoModal 반환값 : IDCANCEL = 프로그램 종료, IDRETRY = 로그인 화면으로
class CMainDlg : public CDialogBase, public INetListener
{
public:
    CMainDlg() : CDialogBase(IDD_MAIN) {}

    void OnConnected(bool ok, const std::wstring& error) override;
    void OnPacket(CPacket& pk) override;
    void OnDisconnected(const std::wstring& reason) override;

protected:
    INT_PTR OnMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

private:
    void OnInit();
    void OnCommand(int id, int code);
    void OnNotify(NMHDR* nm);
    void OnTimer(UINT_PTR id);

    // 채팅
    void EnterRoom();
    void SendChat();
    bool RunCommand(const std::wstring& text);
    void AddChat(const std::wstring& line);

    // 회원 관리
    void Search();
    void ShowDetail(const std::wstring& id);
    void AdminGrade();
    void AdminBan();
    void AdminKick();
    std::wstring SelectedMember(int col = 0);

    // 수신 처리
    void OnLoginResult(CPacket& pk);
    void OnRoomList(CPacket& pk);
    void OnRoomUsers(CPacket& pk);
    void OnMemberList(CPacket& pk);
    void OnMemberInfo(CPacket& pk);
    void OnResult(CPacket& pk);

    // 상태
    void UpdateMe();
    void SetOnline(bool online);
    void Logout(bool exitProgram);
    void StartReconnect();

    HWND m_hView = NULL, m_hUsers = NULL, m_hMembers = NULL;
    CDialogBase* m_sub = nullptr;       // 응답을 기다리는 하위 대화상자

    int m_room = -1;                    // 현재 방
    int m_lastRoom = 0;                 // 재접속 시 다시 들어갈 방
    bool m_reconnecting = false;
    int m_retry = 0;
    std::wstring m_pendingDetail;       // 상세 조회 요청한 아이디
};
