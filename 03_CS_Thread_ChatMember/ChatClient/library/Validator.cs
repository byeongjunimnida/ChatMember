//Validator.cs - 입력값 검증 (서버와 같은 규칙)
using System.Text.RegularExpressions;

namespace wb44.library
{
    static class Validator
    {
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

        public static string Ip(string ip)
        {
            System.Net.IPAddress tmp;
            if (!Regex.IsMatch(ip ?? "", @"^\d{1,3}(\.\d{1,3}){3}$") || !System.Net.IPAddress.TryParse(ip, out tmp))
                return "IP 주소 형식이 올바르지 않습니다. (예: 127.0.0.1)";
            return null;
        }

        public static string Port(string port, out int value)
        {
            if (!int.TryParse(port, out value) || value < 1024 || value > 65535) return "포트 번호는 1024~65535 사이로 입력하세요.";
            return null;
        }

        // 프로토콜 구분 문자 제거
        public static string Clean(string s)
        {
            if (s == null) return "";
            return s.Replace("\a", "").Replace("\b", "").Replace("\f", "").Trim();
        }

        // 전화번호 자동 하이픈 : 01012345678 -> 010-1234-5678
        public static string FormatPhone(string s)
        {
            string digits = Regex.Replace(s ?? "", @"\D", "");
            if (digits.Length == 11) return digits.Substring(0, 3) + "-" + digits.Substring(3, 4) + "-" + digits.Substring(7);
            if (digits.Length == 10) return digits.Substring(0, 3) + "-" + digits.Substring(3, 3) + "-" + digits.Substring(6);
            return s;
        }
    }
}
