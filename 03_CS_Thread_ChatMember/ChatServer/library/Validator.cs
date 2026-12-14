//Validator.cs - 입력값 검증 (서버측 2차 검증, 클라이언트와 같은 규칙)
using System.Text.RegularExpressions;

namespace wb44.library
{
    static class Validator
    {
        // 성공 : null, 실패 : 오류 메시지
        public static string Id(string id)
        {
            if (string.IsNullOrEmpty(id)) return "아이디를 입력하세요.";
            if (!Regex.IsMatch(id, @"^[a-z][a-z0-9]{3,11}$")) return "아이디는 영문 소문자로 시작하는 4~12자(소문자, 숫자)입니다.";
            return null;
        }

        public static string Password(string pw)
        {
            if (string.IsNullOrEmpty(pw) || pw.Length < 6 || pw.Length > 20) return "비밀번호는 6~20자로 입력하세요.";
            if (!Regex.IsMatch(pw, "[A-Za-z]") || !Regex.IsMatch(pw, "[0-9]")) return "비밀번호는 영문과 숫자를 모두 포함해야 합니다.";
            if (pw.Contains(" ")) return "비밀번호에 공백을 사용할 수 없습니다.";
            return null;
        }

        public static string Name(string name)
        {
            if (!Regex.IsMatch(name ?? "", @"^[가-힣a-zA-Z]{2,10}$")) return "이름은 한글 또는 영문 2~10자로 입력하세요.";
            return null;
        }

        public static string Phone(string phone)
        {
            if (!Regex.IsMatch(phone ?? "", @"^01[016789]-\d{3,4}-\d{4}$")) return "전화번호는 010-1234-5678 형식으로 입력하세요.";
            return null;
        }

        public static string Age(string age, out int value)
        {
            if (!int.TryParse(age, out value) || value < 1 || value > 120) return "나이는 1~120 사이의 숫자로 입력하세요.";
            return null;
        }

        public static string Message(string msg)
        {
            if (string.IsNullOrWhiteSpace(msg)) return "메시지를 입력하세요.";
            if (msg.Length > 500) return "메시지는 500자 이하로 입력하세요.";
            return null;
        }

        // 프로토콜 구분 문자가 데이터에 섞이면 패킷이 깨지므로 제거
        public static string Clean(string s)
        {
            if (s == null) return "";
            return s.Replace("\a", "").Replace("\b", "").Replace("\f", "").Trim();
        }
    }
}
