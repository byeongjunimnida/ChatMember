//MyFile.cs - 파일 입출력
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using wb44.data;

namespace wb44.library
{
    static class MyFile
    {
        private const string MEMBER_FILE = "members.txt";
        private const string LOG_DIR = "logs";
        private static readonly object fileLock = new object();

        // 회원 목록 저장 (임시 파일에 쓰고 교체 : 저장 중 오류가 나도 기존 파일 보존)
        public static void SaveMembers(Dictionary<string, Member> members)
        {
            lock (fileLock)
            {
                string tmp = MEMBER_FILE + ".tmp";
                using (StreamWriter sw = new StreamWriter(tmp, false, Encoding.UTF8))
                {
                    foreach (Member m in members.Values)
                        sw.WriteLine(m.ToFileString());
                }
                if (File.Exists(MEMBER_FILE)) File.Delete(MEMBER_FILE);
                File.Move(tmp, MEMBER_FILE);
            }
        }

        public static Dictionary<string, Member> LoadMembers(out int broken)
        {
            Dictionary<string, Member> members = new Dictionary<string, Member>();
            broken = 0;
            if (!File.Exists(MEMBER_FILE)) return members;

            lock (fileLock)
            {
                foreach (string line in File.ReadAllLines(MEMBER_FILE, Encoding.UTF8))
                {
                    if (string.IsNullOrWhiteSpace(line)) continue;
                    Member m = Member.FromFileString(line);
                    if (m == null || members.ContainsKey(m.Id)) { broken++; continue; }
                    members.Add(m.Id, m);
                }
            }
            return members;
        }

        // 로그 파일 : logs\log_yyyyMMdd.txt 에 이어쓰기
        public static void AppendLog(LogData log)
        {
            try
            {
                lock (fileLock)
                {
                    Directory.CreateDirectory(LOG_DIR);
                    string path = Path.Combine(LOG_DIR, "log_" + DateTime.Now.ToString("yyyyMMdd") + ".txt");
                    File.AppendAllText(path, log.ToString() + Environment.NewLine, Encoding.UTF8);
                }
            }
            catch (IOException)
            {
                // 로그 기록 실패는 서버 동작에 영향을 주지 않도록 무시
            }
        }
    }
}
