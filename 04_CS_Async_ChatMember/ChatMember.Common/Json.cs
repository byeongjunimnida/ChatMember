//Json.cs - DataContractJsonSerializer 래퍼 (외부 라이브러리 없이 JSON 처리)
using System;
using System.Collections.Concurrent;
using System.IO;
using System.Runtime.Serialization.Json;
using System.Text;

namespace ChatMember.Common
{
    public static class Json
    {
        private static readonly ConcurrentDictionary<Type, DataContractJsonSerializer> cache =
            new ConcurrentDictionary<Type, DataContractJsonSerializer>();

        private static DataContractJsonSerializer Get(Type t)
        {
            return cache.GetOrAdd(t, x => new DataContractJsonSerializer(x));
        }

        public static string Serialize<T>(T obj)
        {
            using (MemoryStream ms = new MemoryStream())
            {
                Get(typeof(T)).WriteObject(ms, obj);
                return Encoding.UTF8.GetString(ms.ToArray());
            }
        }

        // 역직렬화. 형식이 잘못된 경우 FormatException 을 던진다.
        public static T Deserialize<T>(string json)
        {
            if (string.IsNullOrEmpty(json))
                throw new FormatException("빈 JSON 본문");
            try
            {
                using (MemoryStream ms = new MemoryStream(Encoding.UTF8.GetBytes(json)))
                    return (T)Get(typeof(T)).ReadObject(ms);
            }
            catch (Exception ex)
            {
                throw new FormatException("JSON 해석 실패 : " + ex.Message, ex);
            }
        }

        public static Envelope Wrap<T>(PacketType type, T body, int seq = 0)
        {
            return new Envelope { Type = type, Seq = seq, Body = body == null ? "" : Serialize(body) };
        }

        public static T Body<T>(this Envelope env)
        {
            return Deserialize<T>(env.Body);
        }
    }
}
