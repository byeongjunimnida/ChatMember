//Validator.cs - 입력값 검증 (클라이언트와 서버가 같은 규칙을 사용)
//  모든 함수는 정상이면 null, 오류면 사용자에게 보여줄 메시지를 반환한다.
using System;
using System.Linq;
using System.Net;
using System.Text.RegularExpressions;

namespace ChatMember.Common
{
    public static class Validator
    {
        private static readonly Regex reId    = new Regex(@"^[a-z][a-z0-9_]{3,11}$");
        private static readonly Regex reName  = new Regex(@"^[가-힣a-zA-Z ]{2,20}$");
        private static readonly Regex reEmail = new Regex(@"^[\w.+-]+@[\w-]+(\.[\w-]+)+$");
        private static readonly Regex rePhone = new Regex(@"^01[016789]-\d{3,4}-\d{4}$");

        private static readonly string[] reservedIds = { "admin", "root", "system", "server", "guest" };
        private static readonly string[] badWords    = { "바보", "멍청이", "fuck", "shit" };

        public static string Id(string id, bool signup = false)
        {
            if (string.IsNullOrWhiteSpace(id)) return "아이디를 입력하세요.";
            if (!reId.IsMatch(id)) return "아이디는 영문 소문자로 시작하는 4~12자(소문자, 숫자, _)여야 합니다.";
            if (signup && reservedIds.Contains(id)) return "사용할 수 없는 아이디입니다.";
            return null;
        }

        public static string Password(string pw, string id = null)
        {
            if (string.IsNullOrEmpty(pw)) return "비밀번호를 입력하세요.";
            if (pw.Length < 8 || pw.Length > 20) return "비밀번호는 8~20자여야 합니다.";
            if (pw.Any(char.IsWhiteSpace)) return "비밀번호에 공백을 사용할 수 없습니다.";
            bool letter  = pw.Any(char.IsLetter);
            bool digit   = pw.Any(char.IsDigit);
            bool special = pw.Any(c => !char.IsLetterOrDigit(c));
            if (!letter || !digit || !special) return "비밀번호는 영문, 숫자, 특수문자를 모두 포함해야 합니다.";
            if (id != null && pw.IndexOf(id, StringComparison.OrdinalIgnoreCase) >= 0) return "비밀번호에 아이디를 포함할 수 없습니다.";
            return null;
        }

        // 비밀번호 강도 0~4 (UI 표시용)
        public static int PasswordStrength(string pw)
        {
            if (string.IsNullOrEmpty(pw)) return 0;
            int score = 0;
            if (pw.Length >= 8)  score++;
            if (pw.Length >= 12) score++;
            if (pw.Any(char.IsUpper) && pw.Any(char.IsLower)) score++;
            if (pw.Any(char.IsDigit) && pw.Any(c => !char.IsLetterOrDigit(c))) score++;
            return score;
        }

        public static string Name(string name)
        {
            if (string.IsNullOrWhiteSpace(name)) return "이름을 입력하세요.";
            if (!reName.IsMatch(name.Trim())) return "이름은 한글/영문 2~20자여야 합니다.";
            return null;
        }

        public static string Email(string email)
        {
            if (string.IsNullOrWhiteSpace(email)) return "이메일을 입력하세요.";
            if (email.Length > 50 || !reEmail.IsMatch(email)) return "이메일 형식이 올바르지 않습니다. (예: user@mail.com)";
            return null;
        }

        public static string Phone(string phone)
        {
            if (string.IsNullOrWhiteSpace(phone)) return "전화번호를 입력하세요.";
            if (!rePhone.IsMatch(phone)) return "전화번호 형식이 올바르지 않습니다. (예: 010-1234-5678)";
            return null;
        }

        public static string BirthYear(int year)
        {
            int now = DateTime.Now.Year;
            if (year < now - 120 || year > now) return string.Format("출생연도는 {0}~{1} 사이여야 합니다.", now - 120, now);
            return null;
        }

        public static string Chat(string text, int max)
        {
            if (string.IsNullOrWhiteSpace(text)) return "내용을 입력하세요.";
            if (text.Length > max) return string.Format("{0}자 이하로 입력하세요. (현재 {1}자)", max, text.Length);
            return null;
        }

        public static string Ip(string ip)
        {
            IPAddress addr;
            if (string.IsNullOrWhiteSpace(ip)) return "서버 주소를 입력하세요.";
            if (ip == "localhost" || IPAddress.TryParse(ip, out addr)) return null;
            return "IP 주소 형식이 올바르지 않습니다.";
        }

        public static string Port(string text, out int port)
        {
            if (!int.TryParse(text, out port) || port < 1024 || port > 65535)
                return "포트는 1024~65535 사이의 숫자여야 합니다.";
            return null;
        }

        // 숫자만 입력한 전화번호를 010-1234-5678 형태로 변환
        public static string FormatPhone(string text)
        {
            if (text == null) return "";
            string d = new string(text.Where(char.IsDigit).ToArray());
            if (d.Length == 11) return d.Substring(0, 3) + "-" + d.Substring(3, 4) + "-" + d.Substring(7);
            if (d.Length == 10) return d.Substring(0, 3) + "-" + d.Substring(3, 3) + "-" + d.Substring(6);
            return text.Trim();
        }

        // 비속어를 *로 가림
        public static string Filter(string text)
        {
            foreach (string w in badWords)
                text = Regex.Replace(text, Regex.Escape(w), new string('*', w.Length), RegexOptions.IgnoreCase);
            return text;
        }

        // 제어문자 제거 + 앞뒤 공백 제거
        public static string Clean(string text)
        {
            if (text == null) return "";
            return new string(text.Where(c => !char.IsControl(c) || c == '\n').ToArray()).Trim();
        }

        public static string MaskPhone(string phone)
        {
            if (string.IsNullOrEmpty(phone) || phone.Length < 9) return phone;
            string[] p = phone.Split('-');
            return p.Length == 3 ? p[0] + "-" + new string('*', p[1].Length) + "-" + p[2] : phone;
        }

        public static string MaskEmail(string email)
        {
            int at = email == null ? -1 : email.IndexOf('@');
            if (at <= 1) return email;
            return email.Substring(0, Math.Min(2, at)) + new string('*', Math.Max(1, at - 2)) + email.Substring(at);
        }
    }
}
