// 자료실 (사용자 2026-12-26 「깃헙에 자료실형태로 올리고 설치기에서 체크했을때만 다운받게」, docs/CCZ_SPLIT_DOWNLOAD.md).
// 자료실 = 배포 저장소의 고정 릴리스 SAN14_LIBRARY. 목록 library.json과 파일을 다운로드 주소로 바로 받는다(API 횟수 제한 없음).
// 그림 묶음은 풀어서 지금과 같은 파일로 만들어 둔다: 게임 쪽 DLL은 자료실을 모른다. 받은 목록은 믿지 않는다: 이름은 규칙에 맞는
// 것만 쓰고, 쓰는 자리는 여기에 적힌 곳뿐이며, 내용은 해시로 확인한다. 묶는 쪽은 tools/library_pack.py.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

namespace AiTacticsInstaller {

static class Library {
    public const string Home = "https://github.com/" + Updates.Repository + "/releases/download/SAN14_LIBRARY/";
    public static string Url = Home;
    public const string ListFile = "library.json", Pack = "battles";
    const int Most = 64 << 20;   // 목록과 그림 묶음
    public const int SceneMost = 512 << 20;   // 시나리오: 새 얼굴이 한 명에 약 0.56 MB라 500명이면 275 MB다(사용자 2026-12-28, cast1228-7)

    // 기능에 쓰는 그림 묶음. Makes = 만들어지는 파일의 SHA-256(ArtFiles 순서), Raw = 푼 그림의 SHA-256(초상화).
    public sealed class Art { public string Id, Name, Asset, Sha, Raw; public long Bytes; public string[] Makes; }
    // 시나리오 하나. Check = 편집기의 sedit::file_check(16자리), Older = 지난 공개판의 값, Mod = 이 판부터 쓸 수 있다.
    public sealed class Scene {
        public string Id, Title, Text, People, Asset, Sha, Check, Mod; public long Bytes; public string[] Older; public byte[] Picture;
        public string Name { get { return Title + ".s14scn"; } }
        public string Pictures { get { return Title + ".s14art"; } }   // 새 얼굴·전법 그림이 든 시나리오에만 함께 온다(audit1226-2)
    }
    public sealed class Shelf { public readonly List<Art> Arts = new List<Art>(); public readonly List<Scene> Scenes = new List<Scene>(); }

    // 어디에 무엇을 만들고(받은 목록이 정하지 못한다), 어느 기능이 무엇을 쓰는가. 의용병 무리의 대기 깃발도 부대 그림을 읽는다(ccz_sprites::install_idle_only).
    static readonly Dictionary<string, string[]> ArtFiles = new Dictionary<string, string[]> {
        { "ccz_sprites", new[] { @"assets\ccz\ccz_units.bin", @"assets\ccz\ccz_catalog.bin" } }, { "band_portraits", new[] { @"assets\ccz\band_portraits.bin" } } };
    public static readonly Dictionary<string, string[]> Needs = new Dictionary<string, string[]> {
        { "ccz.ccz_sprites", new[] { "ccz_sprites" } }, { "ccz.bands", new[] { "ccz_sprites", "band_portraits" } } };

    // ---- 목록 ----
    static string Str(Dictionary<string, object> d, string key) { object v; return d.TryGetValue(key, out v) && v != null ? v.ToString() : ""; }
    static string[] Strings(Dictionary<string, object> d, string key) { object v; return d.TryGetValue(key, out v) && v is object[] ? ((object[])v).Select(x => (x ?? "").ToString()).ToArray() : new string[0]; }
    static IEnumerable<Dictionary<string, object>> Rows(Dictionary<string, object> d, string key) { object v; return d.TryGetValue(key, out v) && v is object[] ? ((object[])v).OfType<Dictionary<string, object>>() : Enumerable.Empty<Dictionary<string, object>>(); }
    static bool Hex(string s, int n) { return Regex.IsMatch(s, "^[0-9a-f]{" + n + "}$"); }
    static bool Served(string asset, string sha, long bytes, int most) { return Regex.IsMatch(asset, @"^[A-Za-z0-9_\-]{1,60}\.(zip|pack)$") && Hex(sha, 64) && bytes > 0 && bytes < most; }
    // 편집기의 pack_file_ok와 같은 규칙에 더해, Windows가 다른 파일로 여기는 이름을 막는다.
    public static bool NameOk(string title) { return title.Length > 0 && title.Length <= 40 && title == title.Trim() && !title.EndsWith(".") && title.IndexOfAny(Path.GetInvalidFileNameChars()) < 0; }
    public static Shelf Parse(string json) {
        var shelf = new Shelf();
        var root = new JavaScriptSerializer { MaxJsonLength = Most }.DeserializeObject(json) as Dictionary<string, object>;
        if (root == null || Str(root, "schema") != "1") throw new InvalidDataException("자료실 목록의 형식이 다릅니다.");
        foreach (var d in Rows(root, "assets")) {
            long bytes; long.TryParse(Str(d, "bytes"), out bytes);
            var a = new Art { Id = Str(d, "id"), Name = Str(d, "name"), Asset = Str(d, "file"), Sha = Str(d, "sha256"), Raw = Str(d, "raw_sha256"), Bytes = bytes, Makes = Strings(d, "makes") };
            string[] files;
            if (ArtFiles.TryGetValue(a.Id, out files) && a.Makes.Length == files.Length && a.Makes.All(m => Hex(m, 64)) && Served(a.Asset, a.Sha, a.Bytes, Most)) shelf.Arts.Add(a);
        }
        foreach (var d in Rows(root, "scenarios")) {
            long bytes; long.TryParse(Str(d, "bytes"), out bytes);
            var s = new Scene { Id = Str(d, "id"), Title = Str(d, "title"), Text = Str(d, "text"), People = Str(d, "people"), Asset = Str(d, "file"), Sha = Str(d, "sha256"), Check = Str(d, "check"), Mod = Str(d, "mod"), Bytes = bytes, Older = Strings(d, "older") };
            try { s.Picture = Convert.FromBase64String(Str(d, "picture")); } catch (FormatException) { s.Picture = new byte[0]; }
            if (NameOk(s.Title) && Hex(s.Check, 16) && Served(s.Asset, s.Sha, s.Bytes, SceneMost) && !shelf.Scenes.Any(x => x.Title == s.Title)) shelf.Scenes.Add(s);
        }
        return shelf;
    }
    // 설치된 판과 함께 온 목록. 그림 자료는 언제나 이 목록을 따른다(그 판의 DLL이 읽는 형식). 없으면 null.
    public static Shelf Local(string project) {
        try { var file = Path.Combine(project, ListFile); return File.Exists(file) ? Parse(File.ReadAllText(file, Encoding.UTF8)) : null; } catch { return null; }
    }
    // 되돌린 판이 자료실보다 오래된 판이면 새 판의 목록을 남기지 않는다.
    public static void Forget(string project) { try { File.Delete(Path.Combine(project, ListFile)); } catch { } }
    public static Shelf Fetch() { return Parse(new UTF8Encoding(false).GetString(Once(ListFile, 0, null))); }

    // ---- 내려받기 ----
    static byte[] Once(string name, long bytes, Action<int> progress) {
        if (!MainForm.AutoCheck && Url == Home) throw new WebException("검사용 창은 자료실에 접속하지 않습니다.");
        ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;   // TLS 1.2
        var request = (HttpWebRequest)WebRequest.Create(Url + name);
        request.UserAgent = "SAN14-AI-Installer"; request.Timeout = 15000; request.ReadWriteTimeout = 15000;
        using (var response = request.GetResponse()) using (var input = response.GetResponseStream()) using (var output = new MemoryStream((int)bytes)) {   // 크기를 아는 파일은 자리를 한 번만 잡는다
            var buffer = new byte[1 << 16]; int n, step = -1;
            try {
                while ((n = input.Read(buffer, 0, buffer.Length)) > 0) {
                    if (output.Length + n > (bytes > 0 ? bytes : Most)) throw new InvalidDataException("받은 파일이 목록보다 큽니다.");
                    output.Write(buffer, 0, n);
                    int now = bytes > 0 ? (int)(output.Length * 100 / bytes) : 0;
                    if (progress != null && now != step) progress(step = now);
                }
            } catch (IOException ex) { throw new WebException("내려받다가 연결이 끊겼습니다.", ex); }
            if (response.ContentLength > 0 && output.Length < response.ContentLength) throw new WebException("내려받다가 연결이 끊겼습니다.");
            return Whole(output);
        }
    }
    static byte[] Whole(MemoryStream s) { return s.Length > 0 && s.Capacity == s.Length ? s.GetBuffer() : s.ToArray(); }   // 자리가 꼭 맞으면 한 벌 더 만들지 않는다
    public static string Sha(byte[] data) { using (var sha = SHA256.Create()) return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "").ToLowerInvariant(); }
    public static byte[] Download(string asset, string sha, long bytes, Action<int> progress) {
        for (int attempt = 1; ; ++attempt) {
            try {
                var data = Once(asset, bytes, progress);
                if (data.Length != bytes || Sha(data) != sha) throw new InvalidDataException("받은 파일이 목록의 파일과 다릅니다.");
                return data;
            } catch (Exception ex) {
                var web = ex as WebException; var reply = web == null ? null : web.Response as HttpWebResponse;
                if (attempt == 3 || (web == null && !(ex is InvalidDataException)) || (reply != null && (int)reply.StatusCode < 500)) throw;
                Thread.Sleep(700 * attempt);
            }
        }
    }
    public static string Explain(Exception ex) {
        var web = ex as WebException; var reply = web == null ? null : web.Response as HttpWebResponse;
        if (reply != null) return reply.StatusCode == HttpStatusCode.NotFound ? "자료실에서 파일을 찾지 못했습니다. 잠시 뒤에 다시 받아 주세요." : "자료실이 응답하지 않습니다. 잠시 뒤에 다시 받아 주세요.";
        if (web != null) return "인터넷 연결을 확인하고 다시 받아 주세요.";
        if (ex is InvalidDataException) return "받은 파일이 온전하지 않습니다. 다시 받아 주세요.";
        if (ex is UnauthorizedAccessException) return "게임 폴더에 쓸 권한이 없습니다.";
        if (ex is IOException && (ex.HResult & 0xFFFF) == 112) return "디스크에 빈 공간이 모자랍니다. 공간을 비우고 다시 받아 주세요.";
        if (ex is IOException) return "파일을 쓰지 못했습니다. 게임을 끄고 다시 받아 주세요.";
        return ex.Message;
    }

    // ---- 파일 ----
    static void Put(string path, byte[] data) {   // 다 쓴 뒤에 이름을 바꾼다: 도중에 꺼져도 반쪽 파일이 남지 않는다
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        var part = path + ".part";
        try { File.WriteAllBytes(part, data); } catch { try { File.Delete(part); } catch { } throw; }   // 디스크가 차면 큰 반쪽 파일을 남기지 않는다
        if (File.Exists(path)) {
            File.SetAttributes(path, FileAttributes.Normal);
            try { File.Replace(part, path, null, true); return; } catch (PlatformNotSupportedException) { } catch (IOException) { }
            File.Delete(path);
        }
        File.Move(part, path);
    }
    static readonly Dictionary<string, KeyValuePair<string, string>> hashes = new Dictionary<string, KeyValuePair<string, string>>(StringComparer.OrdinalIgnoreCase);
    static string FileSha(string path) {   // 크기와 시각이 같으면 다시 읽지 않는다(그림 파일은 70 MB가 넘는다)
        var info = new FileInfo(path); var key = info.Length + "/" + info.LastWriteTimeUtc.Ticks; KeyValuePair<string, string> known;
        lock (hashes) if (hashes.TryGetValue(path, out known) && known.Key == key) return known.Value;
        var sha = Updates.Sha256(path);
        lock (hashes) hashes[path] = new KeyValuePair<string, string>(key, sha);
        return sha;
    }

    // ---- 그림 묶음 ----
    static string Record(string project) { return Path.Combine(project, @"updates\received.json"); }
    static Dictionary<string, object> Records(string project) {
        try { var file = Record(project); if (File.Exists(file)) return (Dictionary<string, object>)new JavaScriptSerializer().DeserializeObject(File.ReadAllText(file, Encoding.UTF8)); } catch { }
        return new Dictionary<string, object>();
    }
    public static bool Exists(string project, string id) { return ArtFiles[id].All(f => File.Exists(Path.Combine(project, f))); }
    // 이 판에 맞는 그림이 있는가: 배포 파일과 같거나, 이 묶음으로 이 PC에서 만든 파일 그대로인가(다시 누른 결과는 PC마다 다를 수 있다).
    public static bool Have(string project, Art art) {
        var files = ArtFiles[art.Id];
        if (!Exists(project, art.Id)) return false;
        object row; string[] made = null;
        if (Records(project).TryGetValue(art.Id, out row) && row is Dictionary<string, object> && Str((Dictionary<string, object>)row, "pack") == art.Sha) made = Strings((Dictionary<string, object>)row, "files");
        try {
            for (int i = 0; i < files.Length; ++i) {
                var sha = FileSha(Path.Combine(project, files[i]));
                if (sha != art.Makes[i] && (made == null || made.Length != files.Length || made[i] != sha)) return false;
            }
        } catch (IOException) { return false; }
        return true;
    }
    public static List<Art> Missing(string project, IEnumerable<string> features) {
        var shelf = Local(project);
        if (shelf == null) return new List<Art>();   // 자료실보다 오래된 판: 그림이 배포 파일에 들어 있다
        var ids = new HashSet<string>(features.Where(Needs.ContainsKey).SelectMany(f => Needs[f]));
        return shelf.Arts.Where(a => ids.Contains(a.Id) && !Have(project, a)).ToList();
    }
    public static void Install(string project, Art art, byte[] pack) {
        var made = Unpack(art, pack); var files = ArtFiles[art.Id];
        for (int i = 0; i < files.Length; ++i) Put(Path.Combine(project, files[i]), made[i]);
        var records = Records(project);
        records[art.Id] = new Dictionary<string, object> { { "pack", art.Sha }, { "files", made.Select(Sha).ToArray() } };
        Put(Record(project), new UTF8Encoding(false).GetBytes(new JavaScriptSerializer().Serialize(records)));
    }

    // ---- 묶음 풀기 (tools/library_pack.py의 머리글에 형식을 적었다) ----
    [DllImport("cabinet.dll", SetLastError = true)] static extern bool CreateDecompressor(uint algorithm, IntPtr allocation, out IntPtr handle);
    [DllImport("cabinet.dll", SetLastError = true)] static extern bool Decompress(IntPtr handle, byte[] data, UIntPtr size, byte[] output, UIntPtr room, out UIntPtr made);
    [DllImport("cabinet.dll")] static extern bool CloseDecompressor(IntPtr handle);
    static uint U32(byte[] b, int at) { return BitConverter.ToUInt32(b, at); }
    static void Put32(byte[] b, int at, uint v) { b[at] = (byte)v; b[at + 1] = (byte)(v >> 8); b[at + 2] = (byte)(v >> 16); b[at + 3] = (byte)(v >> 24); }
    static byte[] Open(byte[] pack, uint kind) {
        if (pack.Length < 20 || Encoding.ASCII.GetString(pack, 0, 4) != "S14L" || U32(pack, 4) != 1 || U32(pack, 8) != kind || U32(pack, 12) > 128u << 20) throw new InvalidDataException("그림 묶음의 형식이 다릅니다.");
        var raw = new byte[U32(pack, 12)]; var body = new byte[pack.Length - 16]; Buffer.BlockCopy(pack, 16, body, 0, body.Length);
        IntPtr handle; UIntPtr made;
        if (!CreateDecompressor(5, IntPtr.Zero, out handle)) throw new System.ComponentModel.Win32Exception();   // 5 = LZMS, Windows 8부터
        try { if (!Decompress(handle, body, (UIntPtr)body.Length, raw, (UIntPtr)raw.Length, out made) || (long)made != raw.Length) throw new InvalidDataException("그림 묶음을 풀지 못했습니다."); }
        finally { CloseDecompressor(handle); }
        return raw;
    }
    public static byte[][] Unpack(Art art, byte[] pack) {
        byte[][] made;
        try {
            if (art.Id == "band_portraits") {
                string raw; made = new[] { Portraits(Open(pack, 2), out raw) };
                if (raw != art.Raw) throw new InvalidDataException("푼 그림이 목록과 다릅니다.");
            } else {
                made = Sprites(Open(pack, 1));
                for (int i = 0; i < made.Length; ++i) if (Sha(made[i]) != art.Makes[i]) throw new InvalidDataException("푼 그림이 목록과 다릅니다.");
            }
        } catch (IndexOutOfRangeException) { throw new InvalidDataException("그림 묶음이 깨졌습니다."); } catch (ArgumentException) { throw new InvalidDataException("그림 묶음이 깨졌습니다."); }
        return made;
    }
    const int Frames = 28, FrameBytes = 11 * 2304 + 12 * 4096 + 5 * 2304;
    static byte[][] Sprites(byte[] raw) {
        int pool = (int)U32(raw, 0), a = (int)U32(raw, 4), b = (int)U32(raw, 8);
        int unitHead = 12, unitRows = unitHead + 1040, listHead = unitRows + 4 * a, listRows = listHead + 2064, numbers = listRows + 4 * b, looks = numbers + 2 * Frames * (a + b), sizes = looks + 2 * b, at = sizes + pool;
        var where = new int[pool]; var length = new int[pool];
        for (int i = 0; i < pool; ++i) { where[i] = at; length[i] = raw[sizes + i] == 1 ? 4096 : 2304; at += length[i]; }
        if (at != raw.Length) throw new InvalidDataException("그림 묶음이 깨졌습니다.");
        Func<int, int, int, int, bool, byte[]> build = (head, headBytes, rows, first, look) => {   // look: 목록에는 항목마다 미리보기 2304바이트가 따라온다
            int count = look ? b : a, row = look ? 24 : 16, start = headBytes + row * count;
            var table = new byte[start]; Buffer.BlockCopy(raw, head, table, 0, headBytes);
            var body = new MemoryStream(); var entry = new byte[FrameBytes];
            for (int k = 0; k < count; ++k) {
                int p = 0;
                for (int f = 0; f < Frames; ++f) {
                    int n = BitConverter.ToUInt16(raw, numbers + 2 * (Frames * (first + k) + f));
                    Buffer.BlockCopy(raw, where[n], entry, p, length[n]); p += length[n];
                }
                if (p != FrameBytes) throw new InvalidDataException("그림 묶음이 깨졌습니다.");
                int from = (int)body.Length; Squeeze(entry, body); int packed = (int)body.Length - from, t = headBytes + row * k;
                Buffer.BlockCopy(raw, rows + 4 * k, table, t, 4);
                Put32(table, t + 4, (uint)(start + from)); Put32(table, t + 8, (uint)packed); Put32(table, t + 12, FrameBytes);
                if (!look) continue;
                Put32(table, t + 16, (uint)(start + from + packed)); Put32(table, t + 20, 2304);
                int small = BitConverter.ToUInt16(raw, looks + 2 * k); body.Write(raw, where[small], 2304);
            }
            var file = new byte[start + body.Length]; table.CopyTo(file, 0); Buffer.BlockCopy(body.GetBuffer(), 0, file, start, (int)body.Length);
            return file;
        };
        return new[] { build(unitHead, 1040, unitRows, 0, false), build(listHead, 2064, listRows, a, true) };
    }
    static void Squeeze(byte[] data, Stream to) {   // 부대 그림의 RLE(tools/ccz_extract_units.py): 0 아닌 줄기 len-1 + 바이트, 0 줄기 0x7F + len, 128씩
        for (int p = 0; p < data.Length;) {
            bool zero = data[p] == 0; int q = p + 1;
            while (q < data.Length && q - p < 128 && (data[q] == 0) == zero) ++q;
            if (zero) to.WriteByte((byte)(0x7F + q - p)); else { to.WriteByte((byte)(q - p - 1)); to.Write(data, p, q - p); }
            p = q;
        }
    }
    // 초상화: 종류 28 × (1024×1024, 512×512) BC3 → 원작 얼굴 항목과 같은 텍스처 84장. 텍스처 머리와 zp1은 tools/band_portraits_build.ps1과 같다.
    static byte[] Portraits(byte[] raw, out string check) {
        const int big = 1024 * 1024, small = 512 * 512, kinds = 28;
        int blocks = kinds * (big + small) / 16;
        if (raw.Length != blocks * 16) throw new InvalidDataException("그림 묶음이 깨졌습니다.");
        var textures = new byte[kinds * 3][];
        int[] part = { 2, 6, 4, 4 }; var begin = new int[4]; for (int i = 1; i < 4; ++i) begin[i] = begin[i - 1] + blocks * part[i - 1];
        Action<byte[], int, int, int> pour = (texture, first, count, wide) => {   // wide: 크기 9는 가운데 절반만 그림이고 양옆은 빈 칸이다
            for (int k = 0; k < count; ++k) {
                int to = 56 + 16 * (wide == 0 ? k : k / 256 * 512 + 128 + k % 256);
                for (int i = 0; i < 4; ++i) { Buffer.BlockCopy(raw, begin[i] + (first + k) * part[i], texture, to, part[i]); to += part[i]; }
            }
        };
        for (int kind = 0; kind < kinds; ++kind) {
            int first = kind * (big + small) / 16;
            pour(textures[kind * 3] = Texture(2048, 1024), first, big / 16, 1);
            pour(textures[kind * 3 + 1] = Texture(512, 512), first + big / 16, small / 16, 0);
            pour(textures[kind * 3 + 2] = Texture(1024, 1024), first, big / 16, 0);
        }
        using (var sha = SHA256.Create()) {
            foreach (var t in textures) sha.TransformBlock(t, 0, t.Length, null, 0);
            sha.TransformFinalBlock(new byte[0], 0, 0); check = BitConverter.ToString(sha.Hash).Replace("-", "").ToLowerInvariant();
        }
        var entries = new byte[textures.Length][];
        Parallel.For(0, textures.Length, i => { entries[i] = Zp1(textures[i]); });
        int at = 16 + 16 * entries.Length; var head = new byte[at]; Encoding.ASCII.GetBytes("BPOR").CopyTo(head, 0);
        Put32(head, 4, 1); Put32(head, 8, (uint)entries.Length); Put32(head, 12, 16);
        for (int i = 0; i < entries.Length; ++i) { int t = 16 + 16 * i; Put32(head, t, (uint)(i / 3 + 1)); Put32(head, t + 4, (uint)(9 + i % 3)); Put32(head, t + 8, (uint)at); Put32(head, t + 12, (uint)entries[i].Length); at += entries[i].Length; }
        var file = new byte[at]; head.CopyTo(file, 0); at = head.Length;
        foreach (var e in entries) { e.CopyTo(file, at); at += e.Length; }
        return file;
    }
    static byte[] Texture(int w, int h) {
        var t = new byte[56 + w * h]; Encoding.ASCII.GetBytes("GT1G0600").CopyTo(t, 0);
        Put32(t, 8, (uint)t.Length); Put32(t, 12, 32); Put32(t, 16, 1); Put32(t, 20, 10); Put32(t, 32, 4);
        new byte[] { 16, 91, 0, 0, 0, 16, 33, 16, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 }.CopyTo(t, 36);
        t[38] = (byte)((int)Math.Round(Math.Log(w, 2)) | (int)Math.Round(Math.Log(h, 2)) << 4);
        return t;
    }
    static byte[] Zlib(byte[] d, int off, int len) {
        var ms = new MemoryStream(); ms.WriteByte(0x78); ms.WriteByte(0xDA);
        using (var z = new DeflateStream(ms, CompressionLevel.Optimal, true)) z.Write(d, off, len);
        uint a = 1, b = 0;
        for (int i = off, end = off + len; i < end;) { for (int stop = Math.Min(end, i + 3800); i < stop; ++i) { a += d[i]; b += a; } a %= 65521; b %= 65521; }
        ms.WriteByte((byte)(b >> 8)); ms.WriteByte((byte)b); ms.WriteByte((byte)(a >> 8)); ms.WriteByte((byte)a); return ms.ToArray();
    }
    static byte[] Zp1(byte[] raw) {   // 원작 30AB30: 마지막이 아닌 조각은 크기가 조각만큼이면 누르지 않은 것으로 읽는다
        const int chunk = 262144; int n = (raw.Length + chunk - 1) / chunk; var body = new MemoryStream(); var sizes = new uint[n];
        body.Write(new byte[2048], 0, 2048);
        for (int i = 0; i < n; ++i) {
            int off = i * chunk, len = Math.Min(chunk, raw.Length - off); var z = Zlib(raw, off, len);
            if (i + 1 < n && z.Length + 4 >= chunk) { body.Write(raw, off, len); sizes[i] = (uint)len; }
            else { var l = new byte[4]; Put32(l, 0, (uint)z.Length); body.Write(l, 0, 4); body.Write(z, 0, z.Length); sizes[i] = (uint)(z.Length + 4); }
            while (body.Length % 128 != 0) body.WriteByte(0);
        }
        var o = body.ToArray(); Encoding.ASCII.GetBytes("zp1").CopyTo(o, 0);
        Put32(o, 4, (uint)raw.Length); Put32(o, 8, chunk); Put32(o, 12, (uint)n); for (int i = 0; i < n; ++i) Put32(o, 16 + 4 * i, sizes[i]);
        return o;
    }

    // ---- 시나리오 (src/scenario_editor_packs.inl과 같은 파일, 같은 규칙) ----
    public sealed class Row { public string Pack = "", File, Check; }
    const string ListHead = "san14-scenario-pack 1", GivenHead = "san14-scenario-packs-given 1";
    static string BattleList(string project) { return Path.Combine(project, @"assets\scenarios\" + Pack + @"\list.txt"); }
    static string GivenList(string project) { return Path.Combine(project, @"data\scenario_editor\packs.txt"); }
    public static string Folder(string project) { return Path.Combine(project, "시나리오"); }
    public static bool First(string project) { return !File.Exists(BattleList(project)); }   // 확대전장을 한 번도 받지 않은 게임 폴더
    static List<Row> Read(string file, bool given) {   // sedit::parse_pack
        var rows = new List<Row>();
        if (!File.Exists(file)) return rows;
        var lines = File.ReadAllText(file, new UTF8Encoding(false)).Split('\n').Select(l => l.TrimEnd('\r')).ToArray();
        if (lines[0] != (given ? GivenHead : ListHead)) return rows;
        foreach (var raw in lines.Skip(1)) {
            var line = raw; var r = new Row();
            if (given) { int s = line.IndexOf(' '); if (s < 0) continue; r.Pack = line.Substring(0, s); line = line.Substring(s + 1); }
            if (line.Length < 18 || line[16] != ' ' || !Hex(line.Substring(0, 16), 16)) continue;
            r.Check = line.Substring(0, 16); r.File = line.Substring(17); rows.Add(r);
        }
        return rows;
    }
    static void Write(string file, bool given, List<Row> rows) {   // BOM이 붙으면 편집기가 첫 줄을 알아보지 못한다
        var text = new StringBuilder(given ? GivenHead : ListHead).Append('\n');
        foreach (var r in rows) text.Append(given ? r.Pack + " " : "").Append(r.Check).Append(' ').Append(r.File).Append('\n');
        Put(file, new UTF8Encoding(false).GetBytes(text.ToString()));
    }
    public static string FileCheck(byte[] data) {   // sedit::file_check (교과서의 FNV와 처음 값이 다르다: "san14" = bc49d5d9436a67f2)
        ulong h = 1469598103934665603; foreach (var b in data) h = unchecked((h ^ b) * 1099511628211); return h.ToString("x16");
    }
    static string Place(string file, int k) { return k <= 1 ? file : (k == 2 ? "새 " : "새" + (k - 1) + " ") + file; }   // sedit::pack_place_name
    static List<Row> Given(List<Row> all, Scene s) { return all.Where(r => r.Pack == Pack && Enumerable.Range(1, 9).Any(k => r.File == Place(s.Name, k))).ToList(); }
    public const int None = 0, Got = 1, Newer = 2, Gone = 3;   // 안 받음 · 받음 · 새 판이 있음 · 받았지만 시나리오 폴더에서 지움
    public static int State(string project, Scene s) {
        try {
            var row = Read(BattleList(project), false).FirstOrDefault(r => r.File == s.Name);
            if (row == null || !File.Exists(Path.Combine(Path.GetDirectoryName(BattleList(project)), s.Name))) return None;
            var given = Given(Read(GivenList(project), true), s);
            if (given.Count > 0 && given.All(r => !File.Exists(Path.Combine(Folder(project), r.File)))) return Gone;
            return row.Check != s.Check && s.Older.Contains(row.Check) ? Newer : Got;   // 목록에 없는 값은 목록보다 새것이거나 개발판이다
        } catch (IOException) { return Got; } catch (UnauthorizedAccessException) { return Got; }
    }
    static byte[] Unzip(ZipArchiveEntry e) { using (var from = e.Open()) using (var to = new MemoryStream((int)e.Length)) { from.CopyTo(to); return Whole(to); } }
    // {시나리오, 그림 파일 또는 null}. 그림 파일의 내용은 ZIP의 SHA-256이 지키고, 그림 하나하나는 편집기가 다시 확인한다.
    public static byte[][] Open(Scene s, byte[] zip) {
        try {
            using (var archive = new ZipArchive(new MemoryStream(zip), ZipArchiveMode.Read)) {
                var e = archive.Entries;
                if (e.Count < 1 || e.Count > 2 || e[0].FullName != s.Name || (e.Count == 2 && e[1].FullName != s.Pictures) || e.Any(x => x.Length > SceneMost)) throw new InvalidDataException("시나리오 파일의 내용이 목록과 다릅니다.");
                var data = Unzip(e[0]);
                if (FileCheck(data) != s.Check) throw new InvalidDataException("시나리오 파일의 내용이 목록과 다릅니다.");
                return new[] { data, e.Count == 2 ? Unzip(e[1]) : null };
            }
        } catch (IOException ex) { throw new InvalidDataException("시나리오 파일을 풀지 못했습니다.", ex); }
    }
    // 시나리오 옆에 그림 파일을 둔다. 편집기는 그림을 파일 이름이 아니라 내용으로 찾는다. 우리가 주지 않은 같은 이름의 파일은 그대로 두고 옆에 놓는다(packs.inl의 give_art와 같은 규칙).
    static void PutPictures(string folder, Scene s, byte[] art, bool ours) {
        if (art == null) return;
        var to = Path.Combine(folder, s.Pictures);
        if (File.Exists(to) && !ours && !(new FileInfo(to).Length == art.Length && File.ReadAllBytes(to).SequenceEqual(art))) to = Path.Combine(folder, s.Title + " (그림).s14art");
        Put(to, art);
    }
    // 시나리오 폴더에 넣음 · 게임을 다시 켜면 들어감 · 고친 것이 있어 게임을 켤 때 「새 …」로 들어감 · 준 적 없는 같은 이름의 파일이 있어 그대로 둠
    public const int Placed = 0, NextRun = 1, Beside = 2, Kept = 3;
    public static int Install(string project, Scene s, byte[] zip, bool running) {
        var opened = Open(s, zip); byte[] data = opened[0], art = opened[1]; var list = BattleList(project); var shelf = Path.GetDirectoryName(list);
        bool again = State(project, s) == Gone;
        Put(Path.Combine(shelf, s.Name), data);
        if (art != null) Put(Path.Combine(shelf, s.Pictures), art); else File.Delete(Path.Combine(shelf, s.Pictures));
        var rows = Read(list, false); var row = rows.FirstOrDefault(r => r.File == s.Name);
        if (row == null) rows.Add(row = new Row { File = s.Name });
        row.Check = s.Check; Write(list, false, rows);
        var to = Path.Combine(Folder(project), s.Name);
        // packs.txt는 켜져 있는 게임의 것이다: 쓰지 않는다(audit1226-2). 지운 것을 다시 받으면 파일만 돌려놓는다. 다음에 켤 때 편집기가 그 파일을 보고 기록을 맞춘다(pack_target의 here == now.check).
        if (running) { if (again && !File.Exists(to)) { PutPictures(Folder(project), s, art, true); Put(to, data); } return NextRun; }
        var given = Read(GivenList(project), true);
        if (again) { foreach (var r in Given(given, s)) given.Remove(r); Write(GivenList(project), true, given); }
        // 편집기는 게임을 켤 때 넣는다. 그전에도 「시나리오 폴더 열기」에서 보이게, 이름 그대로 둘 수 있는 것은 지금 넣고 같은 기록을 남긴다(sedit::pack_target의 k = 1).
        var was = given.FirstOrDefault(r => r.Pack == Pack && r.File == s.Name);
        if (was != null && was.Check == s.Check) return Placed;
        if (was != null && !File.Exists(to)) return Beside;   // 지운 것은 되살리지 않는다. 옆에 남긴 「새 …」는 게임을 켤 때 편집기가 갈아 준다(audit1226-5)
        if (File.Exists(to)) {
            var here = FileCheck(File.ReadAllBytes(to));
            if (here != s.Check && (was == null || here != was.Check)) return was == null ? Kept : Beside;
        }
        PutPictures(Folder(project), s, art, was != null || again);
        Put(to, data);
        if (was == null) given.Add(was = new Row { Pack = Pack, File = s.Name });
        was.Check = s.Check; Write(GivenList(project), true, given);
        return Placed;
    }
    public static void Decline(string project) { if (First(project)) Write(BattleList(project), false, new List<Row>()); }   // 첫 설치에서 「모두 받기」를 끔: 다시 묻지 않는다
}
}
