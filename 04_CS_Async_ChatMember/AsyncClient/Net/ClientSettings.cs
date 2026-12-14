//ClientSettings.cs - 클라이언트 설정 (XML 파일 저장)
using System;
using System.IO;
using System.Xml.Serialization;
using ChatMember.Common;

namespace ChatMember.Client.Net
{
    public class ClientSettings
    {
        public string Host { get; set; }
        public int Port { get; set; }
        public bool SaveId { get; set; }
        public string SavedId { get; set; }
        public bool ShowTime { get; set; }
        public bool Sound { get; set; }
        public bool AutoReconnect { get; set; }

        public ClientSettings()
        {
            Host = "127.0.0.1";
            Port = Protocol.DefaultPort;
            ShowTime = true;
            Sound = true;
            AutoReconnect = true;
        }

        private static string FilePath
        {
            get { return Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "client_settings.xml"); }
        }

        public static ClientSettings Load()
        {
            try
            {
                if (File.Exists(FilePath))
                    using (FileStream fs = File.OpenRead(FilePath))
                        return (ClientSettings)new XmlSerializer(typeof(ClientSettings)).Deserialize(fs);
            }
            catch (Exception) { }       // 설정 파일이 깨졌으면 기본값 사용
            return new ClientSettings();
        }

        public void Save()
        {
            try
            {
                using (FileStream fs = File.Create(FilePath))
                    new XmlSerializer(typeof(ClientSettings)).Serialize(fs, this);
            }
            catch (Exception) { }
        }
    }
}
