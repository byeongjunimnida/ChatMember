//Packet.cs - 클라이언트 요청 패킷 생성 / 응답 분해
// 서버와 동일한 규칙 : 타입\a필드\b필드 ...  (목록은 @, 회원 정보 내부 필드는 \f)
using System;
using System.Collections.Generic;
using wb44.data;

namespace wb44.network
{
    enum PacketType
    {
        Signup, IdCheck, Login, Logout, ChatMessage, Whisper, UserList, Notice,
        MemberSelect, MemberSelectAll, MemberUpdate, MemberDelete,
    }

    static class Packet
    {
        private const char TYPE_SEP = '\a';
        private const char FIELD_SEP = '\b';

        private static string Make(PacketType type, params object[] fields)
        {
            return type.ToString() + TYPE_SEP + string.Join(FIELD_SEP.ToString(), fields);
        }

        #region Request
        public static string Signup(string id, string pw, string name, string phone, int age) { return Make(PacketType.Signup, id, pw, name, phone, age); }
        public static string IdCheck(string id)                     { return Make(PacketType.IdCheck, id); }
        public static string Login(string id, string pw)            { return Make(PacketType.Login, id, pw); }
        public static string Logout()                               { return Make(PacketType.Logout); }
        public static string Chat(string msg)                       { return Make(PacketType.ChatMessage, msg); }
        public static string Whisper(string to, string msg)         { return Make(PacketType.Whisper, to, msg); }
        public static string MemberSelect(string id)                { return Make(PacketType.MemberSelect, id); }
        public static string MemberSelectAll(string keyword)        { return Make(PacketType.MemberSelectAll, keyword); }
        public static string MemberDelete(string id)                { return Make(PacketType.MemberDelete, id); }
        public static string MemberUpdate(string id, string newPw, string name, string phone, int age)
        {
            return Make(PacketType.MemberUpdate, id, newPw, name, phone, age);
        }
        #endregion

        #region Response
        public static bool Parse(string msg, out PacketType type, out string[] fields)
        {
            type = default(PacketType);
            fields = new string[0];
            int idx = msg.IndexOf(TYPE_SEP);
            if (idx < 0 || !Enum.TryParse(msg.Substring(0, idx), out type)) return false;
            string body = msg.Substring(idx + 1);
            fields = body.Length == 0 ? new string[0] : body.Split(FIELD_SEP);
            return true;
        }

        // MemberSelectAll 응답 : 필드 구분자(\b)로 나누지 않고 @ 로 레코드 분리
        public static List<MemberInfo> ParseMemberList(string msg)
        {
            List<MemberInfo> list = new List<MemberInfo>();
            int idx = msg.IndexOf(TYPE_SEP);
            string body = idx < 0 ? "" : msg.Substring(idx + 1);
            if (body.Length == 0) return list;

            foreach (string rec in body.Split('@'))
            {
                MemberInfo m = MemberInfo.Parse(rec);
                if (m != null) list.Add(m);
            }
            return list;
        }
        #endregion
    }
}
