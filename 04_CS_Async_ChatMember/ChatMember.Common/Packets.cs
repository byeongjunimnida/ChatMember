//Packets.cs - JSON 으로 직렬화되는 패킷 본문(DTO) 정의
//  전송 형식 : [4byte 길이][UTF-8 JSON Envelope]
//  Envelope.Body 에 아래 DTO 중 하나를 JSON 문자열로 담는다.
using System;
using System.Collections.Generic;
using System.Runtime.Serialization;

namespace ChatMember.Common
{
    [DataContract]
    public class Envelope
    {
        [DataMember(Order = 1)] public PacketType Type { get; set; }
        [DataMember(Order = 2)] public int Seq { get; set; }          // 요청-응답 매칭용 번호
        [DataMember(Order = 3)] public string Body { get; set; }
    }

    [DataContract]
    public class ResultDto
    {
        [DataMember] public PacketType ReqType { get; set; }
        [DataMember] public bool Ok { get; set; }
        [DataMember] public string Message { get; set; }

        public static ResultDto Success(PacketType t, string msg) { return new ResultDto { ReqType = t, Ok = true, Message = msg }; }
        public static ResultDto Fail(PacketType t, string msg)    { return new ResultDto { ReqType = t, Ok = false, Message = msg }; }
    }

    #region 회원
    [DataContract]
    public class MemberDto
    {
        [DataMember] public string Id { get; set; }
        [DataMember] public string Name { get; set; }
        [DataMember] public string Email { get; set; }
        [DataMember] public string Phone { get; set; }
        [DataMember] public int BirthYear { get; set; }
        [DataMember] public Grade Grade { get; set; }
        [DataMember] public string JoinDate { get; set; }
        [DataMember] public string LastLogin { get; set; }
        [DataMember] public bool Online { get; set; }

        public int Age { get { return BirthYear <= 0 ? 0 : DateTime.Now.Year - BirthYear + 1; } }
        public override string ToString() { return string.Format("{0}({1})", Name, Id); }
    }

    [DataContract]
    public class SignupReq
    {
        [DataMember] public string Id { get; set; }
        [DataMember] public string Password { get; set; }
        [DataMember] public string Name { get; set; }
        [DataMember] public string Email { get; set; }
        [DataMember] public string Phone { get; set; }
        [DataMember] public int BirthYear { get; set; }
    }

    [DataContract]
    public class IdCheckReq
    {
        [DataMember] public string Id { get; set; }
    }

    [DataContract]
    public class LoginReq
    {
        [DataMember] public string Id { get; set; }
        [DataMember] public string Password { get; set; }
        [DataMember] public bool Reconnect { get; set; }   // 자동 재접속에 의한 로그인 (입장 메시지 생략)
    }

    [DataContract]
    public class LoginAck
    {
        [DataMember] public bool Ok { get; set; }
        [DataMember] public string Message { get; set; }
        [DataMember] public MemberDto Me { get; set; }
        [DataMember] public int UnreadMemo { get; set; }
        [DataMember] public string ServerTime { get; set; }
    }

    [DataContract]
    public class MemberSearchReq
    {
        [DataMember] public SearchField Field { get; set; }
        [DataMember] public string Keyword { get; set; }
        [DataMember] public bool OnlineOnly { get; set; }
    }

    [DataContract]
    public class MemberListAck
    {
        [DataMember] public List<MemberDto> Members { get; set; }
        [DataMember] public int Total { get; set; }        // 전체 회원 수
    }

    [DataContract]
    public class MemberInfoReq
    {
        [DataMember] public string Id { get; set; }
    }

    [DataContract]
    public class MemberUpdateReq
    {
        [DataMember] public string Id { get; set; }
        [DataMember] public string Name { get; set; }
        [DataMember] public string Email { get; set; }
        [DataMember] public string Phone { get; set; }
        [DataMember] public int BirthYear { get; set; }
    }

    [DataContract]
    public class PasswordChangeReq
    {
        [DataMember] public string Current { get; set; }
        [DataMember] public string NewPassword { get; set; }
    }

    [DataContract]
    public class WithdrawReq
    {
        [DataMember] public string Password { get; set; }
    }
    #endregion

    #region 채팅
    [DataContract]
    public class ChatDto
    {
        [DataMember] public string From { get; set; }
        [DataMember] public string FromName { get; set; }
        [DataMember] public string To { get; set; }        // 귓속말 대상 (전체 채팅이면 null)
        [DataMember] public string Text { get; set; }
        [DataMember] public string Time { get; set; }
    }

    [DataContract]
    public class UserListDto
    {
        [DataMember] public List<MemberDto> Users { get; set; }
    }
    #endregion

    #region 쪽지
    [DataContract]
    public class MemoDto
    {
        [DataMember] public int No { get; set; }
        [DataMember] public string From { get; set; }
        [DataMember] public string To { get; set; }
        [DataMember] public string Title { get; set; }
        [DataMember] public string Text { get; set; }
        [DataMember] public string Time { get; set; }
        [DataMember] public bool Read { get; set; }
    }

    [DataContract]
    public class MemoListReq
    {
        [DataMember] public bool Sent { get; set; }        // false: 받은 쪽지함, true: 보낸 쪽지함
    }

    [DataContract]
    public class MemoListAck
    {
        [DataMember] public bool Sent { get; set; }
        [DataMember] public List<MemoDto> Memos { get; set; }
    }

    [DataContract]
    public class MemoNoReq
    {
        [DataMember] public int No { get; set; }
    }
    #endregion
}
