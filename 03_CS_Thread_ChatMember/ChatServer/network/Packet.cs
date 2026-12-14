//Packet.cs
/*
 [패킷 규칙] 문자열 기반
   타입\a필드1\b필드2\b필드3 ...
   - \a : 타입과 데이터 구분
   - \b : 필드 구분
   - @  : 여러 레코드(목록) 구분
 [응답 결과] 첫 필드가 S(성공) / F(실패)
*/
using System;
using System.Collections.Generic;
using wb44.data;

namespace wb44.network
{
    //1. 패킷 타입 정의
    enum PacketType
    {
        //[Request]  Signup\a아이디\b비밀번호\b이름\b전화번호\b나이
        //[Response] Signup\aS/F\b메시지
        Signup,

        //[Request]  IdCheck\a아이디
        //[Response] IdCheck\aS/F\b메시지
        IdCheck,

        //[Request]  Login\a아이디\b비밀번호
        //[Response] Login\aS/F\b메시지\b(성공시)회원정보
        Login,

        //[Request]  Logout\a
        Logout,

        //[Request]  ChatMessage\a메시지
        //[Response] ChatMessage\a아이디\b메시지\b시간
        ChatMessage,

        //[Request]  Whisper\a받는사람\b메시지
        //[Response] Whisper\a보낸사람\b받는사람\b메시지\b시간
        Whisper,

        //[Response] UserList\a아이디\b아이디\b...
        UserList,

        //[Response] Notice\a종류(Info/Warn/Admin)\b메시지
        Notice,

        //[Request]  MemberSelect\a아이디
        //[Response] MemberSelect\aS/F\b메시지\b회원정보
        MemberSelect,

        //[Request]  MemberSelectAll\a검색어
        //[Response] MemberSelectAll\a회원정보@회원정보@...
        MemberSelectAll,

        //[Request]  MemberUpdate\a아이디\b새비밀번호\b이름\b전화번호\b나이
        //[Response] MemberUpdate\aS/F\b메시지
        MemberUpdate,

        //[Request]  MemberDelete\a아이디
        //[Response] MemberDelete\aS/F\b메시지\b아이디
        MemberDelete,
    }

    //2. 응답 패킷 생성
    static class Packet
    {
        public const char TYPE_SEP = '\a';
        public const char FIELD_SEP = '\b';
        public const char RECORD_SEP = '@';

        public static string Make(PacketType type, params object[] fields)
        {
            return type.ToString() + TYPE_SEP + string.Join(FIELD_SEP.ToString(), fields);
        }

        public static string Result(PacketType type, bool success, string msg, params object[] extra)
        {
            List<object> list = new List<object> { success ? "S" : "F", msg };
            list.AddRange(extra);
            return Make(type, list.ToArray());
        }

        // 회원 1명 -> 아이디\b이름\b전화\b나이\b등급\b가입일\b접속여부 (\b 대신 \f 사용 : 목록 안에서도 안전)
        public static string MemberToString(Member m, bool online)
        {
            return string.Join("\f", m.Id, m.Name, m.Phone, m.Age, (int)m.Grade, m.JoinDate.ToString("yyyy-MM-dd HH:mm"), online ? "1" : "0");
        }

        public static string MemberList(List<Member> members, Func<string, bool> isOnline)
        {
            List<string> records = new List<string>();
            foreach (Member m in members)
                records.Add(MemberToString(m, isOnline(m.Id)));
            return PacketType.MemberSelectAll.ToString() + TYPE_SEP + string.Join(RECORD_SEP.ToString(), records);
        }

        //[Response] ChatMessage\a아이디\b메시지\b시간
        public static string ChatMessage(string id, string msg)
        {
            return Make(PacketType.ChatMessage, id, msg, DateTime.Now.ToString("HH:mm:ss"));
        }

        public static string Whisper(string from, string to, string msg)
        {
            return Make(PacketType.Whisper, from, to, msg, DateTime.Now.ToString("HH:mm:ss"));
        }

        public static string UserList(IEnumerable<string> ids)
        {
            return PacketType.UserList.ToString() + TYPE_SEP + string.Join(FIELD_SEP.ToString(), ids);
        }

        public static string Notice(string kind, string msg)
        {
            return Make(PacketType.Notice, kind, msg);
        }

        // 수신 문자열 분해 : 실패하면 false
        public static bool Parse(string msg, out PacketType type, out string[] fields)
        {
            type = default(PacketType);
            fields = new string[0];

            int idx = msg.IndexOf(TYPE_SEP);
            if (idx < 0) return false;
            if (!Enum.TryParse(msg.Substring(0, idx), out type)) return false;

            string body = msg.Substring(idx + 1);
            fields = body.Length == 0 ? new string[0] : body.Split(FIELD_SEP);
            return true;
        }
    }
}
