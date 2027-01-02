using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace Fudimo_PVZModLoader_Launcher
{
    // 启动器只读取文件。即使元信息不完整，也不能调用 Mod 的导出函数。
    internal sealed class ModMetadata
    {
        internal const string ManifestName = "FudimoMod.ini";
        internal const string PackName = "FudimoPack.ini";
        internal string Id = string.Empty;
        internal string Name = string.Empty;
        internal string Author = string.Empty;
        internal string Version = string.Empty;
        internal string Description = string.Empty;
        // null 表示清单未提供该字段，空字符串表示显式清除 DLL 的图片。
        internal string UpdateUrl = "";
        internal string PackType = "Both";
        internal int DataPriority, ResourcePriority;
        internal string Icon;
        internal string Cover;
        internal readonly List<string> Dependencies = new List<string>();

        internal static ModMetadata Read(string dllPath, Encoding encoding)
        {
            string manifest = Path.Combine(Path.GetDirectoryName(dllPath), ManifestName);
            using (var stream = new FileStream(dllPath, FileMode.Open, FileAccess.Read, FileShare.Read))
            using (var reader = new BinaryReader(stream))
            {
                var exports = new ModFile(reader, encoding);
                ModMetadata info = File.Exists(manifest) ? ReadManifest(manifest, exports) : exports.ReadConstants();
                info.Icon ??= exports.ReadOptionalString("ModIcon");
                info.Cover ??= exports.ReadOptionalString("ModCover");
                info.Id = info.Id.Trim();
                info.Version = info.Version.Trim();
                if (info.Id.Length == 0)
                    throw new InvalidDataException("ModId 不能为空。");
                return info;
            }
        }

        internal static byte[] ReadResource(string dllPath, ushort id, int maxBytes)
        {
            using var reader = new BinaryReader(File.OpenRead(dllPath));
            return new ModFile(reader, Encoding.ASCII, readExports: false).ReadResource(id, maxBytes);
        }

        private static string Unescape(string text, bool allowNewLine)
        {
            var result = new StringBuilder();
            for (int i = 0; i < text.Length; i++)
            {
                if (text[i] == '\\' && i + 1 < text.Length)
                {
                    if (text[i + 1] == '\\' || (allowNewLine && text[i + 1] == 'n'))
                    {
                        result.Append(text[++i] == 'n' ? Environment.NewLine : "\\");
                        continue;
                    }
                }
                result.Append(text[i]);
            }
            return result.ToString();
        }

        internal static ModMetadata ReadPack(string path, Encoding encoding)
        {
            var info = ReadManifest(path);
            if (info.Id.Length is 0 or > 128 || info.Id == "pvz" ||
                info.Id.Any(c => !char.IsAsciiLetterOrDigit(c) && c is not ('.' or '_' or '-')))
                throw new InvalidDataException("数据包的 ModId 无效。");
            if (info.Name.Length == 0) info.Name = info.Id;

            // 1051 的 Mod 接口使用系统 ANSI 字符串，禁止静默替换导致依赖错配。
            foreach (string field in new[] { info.Name, info.Description, info.Author, info.Version }.Concat(info.Dependencies))
                if (encoding.GetString(encoding.GetBytes(field)) != field)
                    throw new InvalidDataException("清单含有当前游戏编码无法表示的字符。");
            if (info.Dependencies.Any(d => d.Contains('\r') || d.Contains('\n')))
                throw new InvalidDataException("依赖项不能换行。");
            return info;
        }

        private static ModMetadata ReadManifest(string path, ModFile dll = null)
        {
            var fileName = Path.GetFileName(path);
            const int limit = 65536;
            byte[] bytes;
            using (var reader = new BinaryReader(File.OpenRead(path)))
                bytes = reader.ReadBytes(limit + 1);
            if (bytes.Length > limit)
                throw new InvalidDataException(fileName + " 超过 64 KiB。");

            string text = new UTF8Encoding(false, true).GetString(bytes).TrimStart('\uFEFF');
            if (text.Contains("\0"))
                throw new InvalidDataException(fileName + " 含有无效字符。");

            var info = new ModMetadata();
            int expected = -1;
            var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            using (var lines = new StringReader(text))
            {
                string line;
                while ((line = lines.ReadLine()) != null)
                {
                    line = line.Trim();
                    if (line.Length == 0 || line[0] == ';' || line[0] == '#')
                        continue;

                    int separator = line.IndexOf('=');
                    if (separator <= 0)
                        throw new InvalidDataException(fileName + " 需要使用 键=值 格式。");
                    string key = line.Substring(0, separator).Trim().ToLowerInvariant();
                    string value = Unescape(line.Substring(separator + 1).Trim(), key is not ("modicon" or "modcover"));
                    if (key != "dependmodid" && !seen.Add(key))
                        throw new InvalidDataException(fileName + " 中存在重复字段。");
                    switch (key)
                    {
                        case "modid": info.Id = value; break;
                        case "modname": info.Name = value; break;
                        case "modversion": info.Version = value; break;
                        case "updateurl":
                        if (value.Length > 2048 || value.Contains('\n') || value.Contains('\r'))
                            throw new InvalidDataException("UpdateUrl 无效。");
                        info.UpdateUrl = value;
                        break;
                    case "datapriority":
                    case "resourcepriority":
                        if (value.StartsWith('+') || !int.TryParse(value, System.Globalization.NumberStyles.AllowLeadingSign,
                            System.Globalization.CultureInfo.InvariantCulture, out int priority))
                            throw new InvalidDataException("优先级必须是 32 位整数。");
                        if (key == "datapriority") info.DataPriority = priority;
                        else info.ResourcePriority = priority;
                        break;
                    case "packtype" when dll == null:
                        info.PackType = value.ToLowerInvariant() switch
                        {
                            "resources" => "Resources",
                            "data" => "Data",
                            "both" => "Both",
                            _ => throw new InvalidDataException("PackType 应为 Data、Resources 或 Both。")
                        };
                        break;
                        case "modauthor": info.Author = value; break;
                        case "moddescription": info.Description = value; break;
                        case "modicon": info.Icon = value; break;
                        case "modcover": info.Cover = value; break;
                        case "dependmodcount":
                            if (value.StartsWith('+') || !int.TryParse(value, System.Globalization.NumberStyles.None,
                            System.Globalization.CultureInfo.InvariantCulture, out expected) || expected < 0 || expected > 4096)
                                throw new InvalidDataException("DependModCount 无效。");
                            break;
                        case "dependmodid":
                            if (info.Dependencies.Count >= 4096 || value.Length == 0 || value.Contains('\n') || value.Contains('\r'))
                                throw new InvalidDataException("依赖项为空、包含换行或数量过多。");
                            info.Dependencies.Add(value);
                            break;
                        default: throw new InvalidDataException(fileName + " 中存在未知字段。");
                    }
                }
            }
            if (expected >= 0 && expected != info.Dependencies.Count)
                throw new InvalidDataException("声明的依赖数量与清单不符。");
            // 老 DLL 可单独补一份只指定图片的清单。含其他字段时仍严格校验原有信息。
            if (dll != null)
            {
                // A sidecar may supplement dependencies without rebuilding the DLL.
                // Static constants are the only fallback. Never load executable code here.
                if (!seen.Contains("modid"))
                {
                    var original = dll.ReadConstants();
                    if (seen.Contains("modname")) original.Name = info.Name;
                    if (seen.Contains("modauthor")) original.Author = info.Author;
                    if (seen.Contains("moddescription")) original.Description = info.Description;
                    if (seen.Contains("modversion")) original.Version = info.Version;
                    original.UpdateUrl = info.UpdateUrl;
                    original.DataPriority = info.DataPriority;
                    original.ResourcePriority = info.ResourcePriority;
                    original.Icon = info.Icon;
                    original.Cover = info.Cover;
                    MergeDependencies(original, info);
                    return original;
                }
                var constants = dll.TryReadDependencies();
                if (constants != null) MergeDependencies(info, constants);
            }
            return info;
        }

        private static void MergeDependencies(ModMetadata output, ModMetadata extra)
        {
            var known = new HashSet<string>(output.Dependencies, StringComparer.Ordinal);
            foreach (var dependency in extra.Dependencies)
            {
                if (!known.Add(dependency)) continue;
                if (output.Dependencies.Count >= 4096) throw new InvalidDataException("合并 DLL 和清单后依赖项过多。");
                output.Dependencies.Add(dependency);
            }
        }

        // 兼容未附清单的 1051 版 Win32 Mod。所有地址均换算为文件偏移，绝不作为进程指针。
        private sealed class ModFile
        {
            private static readonly string[] Fields = {
                "ModId", "ModName", "ModDescription", "ModAuthor", "ModVersion", "DependModIds"
            };

            private readonly BinaryReader reader;
            private readonly Encoding encoding;
            private readonly long imageBase;
            private readonly long resourceStart;
            private readonly long resourceSize;
            private readonly byte[] sections;
            private readonly Dictionary<string, long> exports = new Dictionary<string, long>();

            private static uint UInt(byte[] bytes, int offset)
            {
                return BitConverter.ToUInt32(bytes, offset);
            }

            private byte[] ReadAt(long offset, int length)
            {
                if (offset < 0 || length < 0 || offset > reader.BaseStream.Length - length)
                    throw new InvalidDataException("DLL 文件偏移超出范围。");
                reader.BaseStream.Position = offset;
                byte[] result = reader.ReadBytes(length);
                if (result.Length != length)
                    throw new EndOfStreamException();
                return result;
            }

            private byte[] ReadRva(long rva, int length, bool allowShort = false)
            {
                for (int i = 0; i < sections.Length; i += 40)
                {
                    long delta = rva - UInt(sections, i + 12);
                    long size = UInt(sections, i + 16);
                    if (delta < 0 || delta >= size)
                        continue;
                    if (allowShort)
                        length = (int)Math.Min(length, size - delta);
                    if (length > size - delta)
                        break;
                    return ReadAt(UInt(sections, i + 20) + delta, length);
                }
                throw new InvalidDataException("DLL 中的地址没有对应的文件数据。");
            }

            private string ReadText(long rva, int limit, Encoding charset)
            {
                byte[] data = ReadRva(rva, limit, true);
                int length = Array.IndexOf(data, (byte)0);
                if (length < 0)
                    throw new InvalidDataException("DLL 中的字符串过长或未结束。");
                return charset.GetString(data, 0, length);
            }

            internal ModFile(BinaryReader file, Encoding textEncoding, bool readExports = true)
            {
                reader = file;
                encoding = textEncoding;
                byte[] dos = ReadAt(0, 64);
                if (BitConverter.ToUInt16(dos, 0) != 0x5A4D)
                    throw new InvalidDataException("文件缺少 MZ 标记。");
                long pe = UInt(dos, 60);
                byte[] header = ReadAt(pe, 24);
                int count = BitConverter.ToUInt16(header, 6);
                int optionalSize = BitConverter.ToUInt16(header, 20);
                if (UInt(header, 0) != 0x4550 || BitConverter.ToUInt16(header, 4) != 0x14C ||
                    (BitConverter.ToUInt16(header, 22) & 0x2000) == 0 || count < 1 || count > 96 || optionalSize < 104)
                    throw new InvalidDataException("需要有效的 x86 DLL。");

                byte[] optional = ReadAt(pe + 24, 104);
                if (BitConverter.ToUInt16(optional, 0) != 0x10B || UInt(optional, 92) == 0 ||
                    UInt(optional, 96) == 0 || UInt(optional, 100) < 40)
                    throw new InvalidDataException("缺少有效的 PE32 导出目录。");
                imageBase = UInt(optional, 28);
                sections = ReadAt(pe + 24 + optionalSize, count * 40);
                if (!readExports)
                {
                    if (optionalSize < 120 || UInt(optional, 92) < 3)
                        throw new InvalidDataException("缺少 DLL 资源目录。");
                    byte[] resource = ReadAt(pe + 24 + 112, 8);
                    resourceStart = UInt(resource, 0);
                    resourceSize = UInt(resource, 4);
                    return;
                }
                long start = UInt(optional, 96);
                long end = start + UInt(optional, 100);
                byte[] directory = ReadRva(start, 40);
                uint functions = UInt(directory, 20);
                uint names = UInt(directory, 24);
                if (functions == 0 || functions > 65536 || names == 0 || names > 16384)
                    throw new InvalidDataException("DLL 导出表大小无效。");

                byte[] addresses = ReadRva(UInt(directory, 28), (int)functions * 4);
                byte[] pointers = ReadRva(UInt(directory, 32), (int)names * 4);
                byte[] ordinals = ReadRva(UInt(directory, 36), (int)names * 2);
                for (int i = 0; i < names && exports.Count < Fields.Length + 2; i++)
                {
                    // 只匹配短的元信息导出名，忽略其他 C++ 修饰名。
                    byte[] name = ReadRva(UInt(pointers, i * 4), 32, true);
                    int size = Array.IndexOf(name, (byte)0);
                    if (size <= 0)
                        continue;
                    string key = Encoding.ASCII.GetString(name, 0, size);
                    bool optionalField = key is "ModIcon" or "ModCover";
                    if (!optionalField && Array.IndexOf(Fields, key) < 0)
                        continue;
                    int ordinal = BitConverter.ToUInt16(ordinals, i * 2);
                    long address = ordinal < functions ? UInt(addresses, ordinal * 4) : 0;
                    if (address == 0 || (address >= start && address < end))
                    {
                        if (optionalField) continue;
                        throw new InvalidDataException("元信息导出无效或被转发：" + key);
                    }
                    exports.Add(key, address);
                }
                foreach (string field in Fields)
                    if (!exports.ContainsKey(field))
                        throw new InvalidDataException("缺少导出函数：" + field);
            }

            internal string ReadOptionalString(string field)
            {
                if (!exports.ContainsKey(field)) return string.Empty;
                try { return ReadString(field); }
                catch (Exception e) when (e is InvalidDataException or IOException or ArgumentException)
                {
                    // 动态返回值需要作者另附清单。图片读取失败不影响 Mod 加载。
                    return string.Empty;
                }
            }

            // 仅从文件的资源目录读 RT_RCDATA，依次查找类型、编号、第一种语言。
            internal byte[] ReadResource(ushort id, int maxBytes)
            {
                byte[] Read(long offset, int count)
                {
                    if (resourceStart == 0 || offset < 0 || offset > resourceSize - count)
                        throw new InvalidDataException("图片资源超出目录范围。");
                    return ReadRva(resourceStart + offset, count);
                }

                long Find(long directory, int key)
                {
                    byte[] header = Read(directory, 16);
                    int named = BitConverter.ToUInt16(header, 12);
                    int count = BitConverter.ToUInt16(header, 14);
                    byte[] entries = Read(directory + 16 + named * 8, count * 8);
                    for (int i = 0; i < entries.Length; i += 8)
                    {
                        if (key >= 0 && UInt(entries, i) != key) continue;
                        uint target = UInt(entries, i + 4);
                        if ((target >= 0x80000000u) != (key >= 0)) break;
                        return target & 0x7FFFFFFFu;
                    }
                    throw new InvalidDataException("找不到指定的 DLL 图片资源。");
                }

                long type = Find(0, 10); // RT_RCDATA
                long language = Find(type, id);
                byte[] entry = Read(Find(language, -1), 16);
                uint size = UInt(entry, 4);
                if (size < 8 || size > maxBytes)
                    throw new InvalidDataException("图片资源大小无效。");
                return Read(UInt(entry, 0) - resourceStart, (int)size);
            }

            private static InvalidDataException NeedsManifest(string field)
            {
                return new InvalidDataException("无法静态读取 " + field + "。请在 Mod 目录提供 UTF-8 的 " +
                    ManifestName + "。启动器不会执行 DLL 来获取信息。");
            }

            // 仅匹配模板中已知的常量返回格式，不解释任意指令，不跟随调用或外部模块。
            private static bool Match(byte[] bytes, int offset, params byte[] pattern)
            {
                if (offset < 0 || offset > bytes.Length - pattern.Length)
                    return false;
                for (int i = 0; i < pattern.Length; i++)
                    if (bytes[offset + i] != pattern[i])
                        return false;
                return true;
            }

            private byte[] ConstantBody(string field, params int[] lengths)
            {
                long rva = exports[field];
                byte[] bytes = ReadRva(rva, 96, true);
                if (bytes.Length >= 5 && bytes[0] == 0xE9)
                    bytes = ReadRva(rva + 5 + BitConverter.ToInt32(bytes, 1), 96, true);

                int begin = 0;
                if (Match(bytes, 0, 0x55, 0x8B, 0xEC))
                    begin = 3;
                // MSVC Debug 的固定栈帧及调试检查，忽略其中的地址。
                if (begin == 3 && Match(bytes, 3, 0x81, 0xEC, 0xC0, 0, 0, 0, 0x53, 0x56, 0x57,
                    0x8B, 0xFD, 0x33, 0xC9, 0xB8, 0xCC, 0xCC, 0xCC, 0xCC, 0xF3, 0xAB, 0xB9) &&
                    Match(bytes, 28, 0xE8) && Match(bytes, 33, 0x90))
                    begin = 34;

                foreach (int length in lengths)
                {
                    int i = begin + length;
                    bool end = begin == 0 ? Match(bytes, i, 0xC3) :
                        begin == 3 ? Match(bytes, i, 0x5D, 0xC3) :
                        Match(bytes, i, 0x5F, 0x5E, 0x5B, 0x81, 0xC4, 0xC0, 0, 0, 0, 0x3B, 0xEC, 0xE8) &&
                        Match(bytes, i + 16, 0x8B, 0xE5, 0x5D, 0xC3);
                    if (!end)
                        continue;
                    byte[] body = new byte[i - begin];
                    Array.Copy(bytes, begin, body, 0, body.Length);
                    return body;
                }
                throw NeedsManifest(field);
            }

            private string ReadString(string field)
            {
                byte[] body = ConstantBody(field, 2, 5);
                if (body.Length == 2 && Match(body, 0, 0x33, 0xC0))
                    return string.Empty;
                if (body.Length != 5 || body[0] != 0xB8)
                    throw NeedsManifest(field);
                long address = UInt(body, 1);
                return address == 0 ? string.Empty : ReadText(address - imageBase, 16384, encoding);
            }

            private void ReadDependencies(ModMetadata result)
            {
                const string field = "DependModIds";
                byte[] body = ConstantBody(field, 9, 10, 18, 20);
                long array = 0;
                long count = -1;
                int offset = 0;
                while (offset < body.Length)
                {
                    // MSVC 将 *outIds 或 *outCount 直接赋为常量。
                    bool frame = Match(body, offset, 0x8B, 0x45) || Match(body, offset, 0x8B, 0x4D);
                    bool stack = Match(body, offset, 0x8B, 0x44, 0x24) || Match(body, offset, 0x8B, 0x4C, 0x24);
                    if (!frame && !stack)
                        throw NeedsManifest(field);
                    byte register = (byte)((body[offset + 1] >> 3) & 7);
                    offset += frame ? 3 : 4;
                    if (offset + 6 > body.Length || !Match(body, offset, 0xC7, register))
                        throw NeedsManifest(field);
                    int argument = body[offset - 1] - (frame ? 8 : 4);
                    if (argument == 0)
                        array = UInt(body, offset + 2);
                    else if (argument == 4)
                        count = UInt(body, offset + 2);
                    else
                        throw NeedsManifest(field);
                    offset += 6;
                }

                if (count == 0)
                    return;
                if (array == 0 || count < 0 || count > 4096)
                    throw NeedsManifest(field);
                byte[] ids = ReadRva(array - imageBase, (int)count * 4);
                int total = 0;
                for (int i = 0; i < count; i++)
                {
                    long address = UInt(ids, 4 * i);
                    if (address == 0)
                        continue;
                    string id = ReadText(address - imageBase, 1024, encoding);
                    total += id.Length;
                    if (total > 65536)
                        throw NeedsManifest(field);
                    result.Dependencies.Add(id);
                }
            }

            internal ModMetadata TryReadDependencies()
            {
                var info = new ModMetadata();
                try { ReadDependencies(info); return info; }
                catch (Exception e) when (e is InvalidDataException or IOException or ArgumentException or OverflowException)
                {
                    // The author may compute dependencies dynamically. Use their explicit manifest.
                    return null;
                }
            }

            internal ModMetadata ReadConstants()
            {
                var info = new ModMetadata();
                info.Id = ReadString("ModId");
                info.Name = ReadString("ModName");
                info.Description = ReadString("ModDescription");
                info.Author = ReadString("ModAuthor");
                info.Version = ReadString("ModVersion");
                ReadDependencies(info);
                return info;
            }
        }
    }
}
