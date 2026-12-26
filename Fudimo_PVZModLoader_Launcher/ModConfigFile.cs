#nullable enable
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher;

// 只修改框架配置中的值。保留用户的注释、其他段、空白和换行符。
internal sealed class ModConfigFile
{
    private const int MaxSize = 65536;
    private static readonly UTF8Encoding Utf8 = new(false, true);
    private static readonly Encoding GameEncoding = CodePagesEncodingProvider.Instance.GetEncoding(0,
        EncoderFallback.ExceptionFallback, DecoderFallback.ExceptionFallback) ?? Utf8;
    private readonly byte[] source;
    private readonly string content;
    private readonly string path;
    public List<Field> Fields { get; } = [];
    public bool Changed => Fields.Any(f => f.Value != f.Original);

    internal sealed class Field
    {
        internal required int Start;
        internal required string Name;
        internal required string Original;
        internal required string Value;
        internal string Label = "";
        internal string Kind = "text";
        internal string? Default;
        internal string Min = "";
        internal string Max = "";

        internal string Hint => Kind switch
        {
            "int" => $"整数   {Min} ～ {Max}",
            "float" => $"小数   {Min} ～ {Max}",
            "string" => $"最多 {Max} 字节",
            "key" => "点击改键，退格解绑",
            "bool" => "开关",
            _ => "文本"
        };

        private static bool Integer(string value, out int number) =>
            int.TryParse(value, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out number)
            && !value.StartsWith('+');

        private static bool Number(string value, out float number) =>
            float.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out number)
            && float.IsFinite(number) && !value.StartsWith('+');

        internal bool Valid(string value)
        {
            if (value.IndexOfAny(['\0', '\r', '\n']) >= 0 || value.Trim(' ', '\t') != value) return false;
            int bytes;
            try { bytes = GameEncoding.GetByteCount(value); }
            catch (EncoderFallbackException) { return false; }
            return Kind switch
            {
                "bool" => value == "0" || value == "1" || value.Equals("true", StringComparison.OrdinalIgnoreCase)
                    || value.Equals("false", StringComparison.OrdinalIgnoreCase),
                "int" => Integer(value, out int n) && Integer(Min, out int lo) && Integer(Max, out int hi) && lo <= n && n <= hi,
                "key" => Integer(value, out int key) && key is >= 0 and <= 255,
                "float" => Number(value, out float f) && Number(Min, out float low) && Number(Max, out float high) &&
                    low <= f && f <= high,
                "string" => Integer(Max, out int capacity) && bytes <= capacity,
                _ => true
            };
        }

        internal void ReadHint(string section, string label, string hint)
        {
            bool isKey = section == "Keys";
            if (isKey) Kind = "key";
            else if (Original.Equals("true", StringComparison.OrdinalIgnoreCase) ||
                Original.Equals("false", StringComparison.OrdinalIgnoreCase)) Kind = "bool";

            // 旧配置没有类型注释。注释与键名不符时不套用其他字段的约束。
            var parts = hint.Split(' ', 5, StringSplitOptions.None);
            if (parts.Length != 5 || parts[0] != Name || isKey != (parts[1] == "key") ||
                parts[1] is not ("bool" or "int" or "float" or "string" or "key")) return;
            var previous = Kind;
            Kind = parts[1];
            Min = parts[2];
            Max = parts[3];
            if (!Valid(parts[4]))
            {
                Kind = previous;
                return;
            }
            Default = parts[4];
            Label = label;
        }
    }

    public static string FileName(string modFile) =>
        Path.Combine(Path.GetDirectoryName(Path.GetFullPath(modFile))!, "FudimoConfig.ini");

    private byte[] Read()
    {
        var mod = new DirectoryInfo(Path.GetDirectoryName(path)!);
        if (mod.Parent == null || !mod.Parent.Name.Equals("mods", StringComparison.OrdinalIgnoreCase) ||
            ((mod.Attributes | mod.Parent.Attributes | File.GetAttributes(path)) & FileAttributes.ReparsePoint) != 0)
            throw new IOException("只能编辑 mods 子目录中的普通配置文件。");
        using var stream = File.Open(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        if (stream.Length > MaxSize) throw new InvalidDataException("配置文件不能超过 64 KiB。");
        var data = new byte[(int)stream.Length];
        stream.ReadExactly(data);
        return data;
    }

    public ModConfigFile(string modFile)
    {
        path = FileName(modFile);
        source = Read();
        content = Utf8.GetString(source);
        if (content.Contains('\0')) throw new InvalidDataException("配置含有无效字符。");
        string section = "", label = "", hint = "";
        HashSet<(string, string)> seen = [];
        int line = 0;
        for (int pos = content.StartsWith('\uFEFF') ? 1 : 0; pos < content.Length;)
        {
            line++;
            int from = pos;
            int end = content.IndexOfAny(['\r', '\n'], from);
            if (end < 0) end = content.Length;
            pos = end + 1;
            if (pos < content.Length && content[end] == '\r' && content[pos] == '\n') pos++;
            var text = content[from..end].Trim(' ', '\t');
            if (text.StartsWith("; @Label ", StringComparison.Ordinal))
            {
                label = text[9..];
                hint = "";
                continue;
            }
            if (text.StartsWith("; @Fudimo ", StringComparison.Ordinal))
            {
                // 空字符串默认值的末尾有一个分隔空格。
                hint = content[from..end].TrimStart(' ', '\t')[10..];
                continue;
            }
            if (text.StartsWith('[') && text.EndsWith(']')) section = text[1..^1].Trim(' ', '\t');
            else if ((section is "Config" or "Keys") && text.Length > 0 && !text.StartsWith(';') && !text.StartsWith('#'))
            {
                int equals = text.IndexOf('=');
                if (equals <= 0) throw new InvalidDataException($"第 {line} 行缺少配置名或等号。");
                var name = text[..equals].Trim(' ', '\t');
                if (!seen.Add((section, name))) throw new InvalidDataException($"第 {line} 行重复设置了 {name}。");
                int start = content.IndexOf('=', from) + 1;
                while (start < end && content[start] is ' ' or '\t') ++start;
                var value = content[start..end].TrimEnd(' ', '\t');
                var field = new Field { Name = name, Start = start, Original = value, Value = value };
                field.ReadHint(section, label, hint);
                Fields.Add(field);
            }
            label = hint = "";
        }
    }

    internal void Reset()
    {
        foreach (var field in Fields) if (field.Default != null) field.Value = field.Default;
    }

    internal bool Save()
    {
        if (!Changed) return false;
        var result = new StringBuilder(content.Length);
        int offset = 0;
        foreach (var field in Fields)
        {
            if (!field.Valid(field.Value)) throw new InvalidDataException($"{field.Name} 无效，请检查类型、范围和字符编码。");
            if (field.Value == field.Original) continue;
            result.Append(content, offset, field.Start - offset);
            result.Append(field.Value);
            offset = field.Start + field.Original.Length;
            if (result.Length > MaxSize) throw new InvalidDataException("配置文件不能超过 64 KiB。");
        }
        result.Append(content, offset, content.Length - offset);
        var bytes = Utf8.GetBytes(result.ToString());
        if (bytes.Length > MaxSize) throw new InvalidDataException("配置文件不能超过 64 KiB。");
        void CheckUnchanged()
        {
            if (!Read().AsSpan().SequenceEqual(source))
                throw new IOException("文件已被其他程序修改。请关闭配置窗口并重新打开。");
        }

        CheckUnchanged();
        var temp = path + "." + Guid.NewGuid().ToString("N") + ".tmp";
        bool created = false;
        try
        {
            using (var file = new FileStream(temp, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                created = true;
                file.Write(bytes);
                file.Flush(true);
            }
            CheckUnchanged();
            File.Move(temp, path, true);
            created = false;
            return true;
        }
        finally
        {
            if (created) File.Delete(temp);
        }
    }
}
