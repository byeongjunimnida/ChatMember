//Protocol.cs - 서버/클라이언트 공통 상수와 패킷 종류
namespace ChatMember.Common
{
    public static class Protocol
    {
        public const int DefaultPort      = 9500;
        public const int MaxPacketSize    = 1024 * 1024;   // 1MB (회원 목록 응답 대비)
        public const int HeartbeatSec     = 10;            // 클라이언트 PING 주기
        public const int SessionTimeoutSec = 35;           // 이 시간동안 수신이 없으면 서버가 연결 종료
        public const int MaxChatLength    = 300;
        public const int MaxMemoLength    = 1000;
        public const int MaxLoginFail     = 5;             // 연속 실패시 계정 잠금
        public const int LockMinutes      = 3;
    }

    public enum PacketType
    {
        // 연결 유지
        Ping = 1, Pong,

        // 회원 (인증 전 허용)
        Signup = 100, IdCheck, Login, Logout,

        // 채팅
        Chat = 200,             // 전체 채팅
        Whisper,                // 귓속말
        Notice,                 // 서버 공지
        System,                 // 입장/퇴장 등 시스템 메시지
        UserList,               // 접속자 목록 갱신
        Kicked,                 // 강제 퇴장 알림

        // 회원 관리
        MemberSearch = 300,
        MemberInfo,
        MemberUpdate,
        PasswordChange,
        Withdraw,

        // 쪽지 (오프라인 사용자에게도 전달)
        MemoSend = 400,
        MemoList,
        MemoRead,
        MemoDelete,
        MemoArrived,            // 새 쪽지 도착 알림

        Result = 900            // 범용 처리 결과
    }

    public enum Grade { Normal = 0, Vip = 1, Admin = 9 }

    public enum SearchField { All = 0, Id, Name, Email, Phone }

    public static class GradeText
    {
        public static string Of(Grade g)
        {
            switch (g)
            {
                case Grade.Admin: return "관리자";
                case Grade.Vip:   return "우수회원";
                default:          return "일반회원";
            }
        }
    }
}
