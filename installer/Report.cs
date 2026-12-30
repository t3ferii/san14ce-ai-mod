// 버그 제보 · 건의 (사용자 2026-12-19). 설치기 → 제보 서버(tools/report_server) → 비공개 저장소.
// 「제보 보내기」를 누르기 전에는 아무것도 보내지 않는다. 서버 비밀 값은 EXE에 없다.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace AiTacticsInstaller {

static class Reports {
    public static string Url = "https://san14-report.actics-od-wt-installer.workers.dev";
    public const int MaxPhotos = 4, MaxPhotoBytes = 490000, MaxText = 8000, MinText = 10;

    static readonly RotateFlipType[] Turns = { RotateFlipType.RotateNoneFlipNone, RotateFlipType.RotateNoneFlipNone, RotateFlipType.RotateNoneFlipX,
        RotateFlipType.Rotate180FlipNone, RotateFlipType.Rotate180FlipX, RotateFlipType.Rotate90FlipX, RotateFlipType.Rotate90FlipNone, RotateFlipType.Rotate270FlipX, RotateFlipType.Rotate270FlipNone };
    // 사진 한 장을 500 KB 미만 JPEG로 만든다. 새로 그리므로 촬영 위치 같은 사진 정보는 빠진다. 원본은 고치지 않는다.
    public static byte[] Shrink(Image source) {
        int turn = 1;
        try { if (source.PropertyIdList.Contains(0x0112)) turn = BitConverter.ToUInt16(source.GetPropertyItem(0x0112).Value, 0); } catch { }
        double side = Math.Min(1920, Math.Max(source.Width, source.Height));
        var codec = ImageCodecInfo.GetImageEncoders().First(c => c.MimeType == "image/jpeg");
        for (; ; side *= 0.8) {
            double k = side / Math.Max(source.Width, source.Height);
            using (var page = new Bitmap(Math.Max(1, (int)Math.Round(source.Width * k)), Math.Max(1, (int)Math.Round(source.Height * k)), PixelFormat.Format24bppRgb)) {
                using (var g = Graphics.FromImage(page)) using (var wrap = new ImageAttributes()) {
                    g.Clear(Color.White); g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                    wrap.SetWrapMode(WrapMode.TileFlipXY);
                    g.DrawImage(source, new Rectangle(0, 0, page.Width, page.Height), 0, 0, source.Width, source.Height, GraphicsUnit.Pixel, wrap);
                }
                if (turn > 1 && turn < Turns.Length) page.RotateFlip(Turns[turn]);
                foreach (long quality in new[] { 88L, 80L, 72L, 64L }) {
                    using (var p = new EncoderParameters(1)) using (var ms = new MemoryStream()) {
                        p.Param[0] = new EncoderParameter(System.Drawing.Imaging.Encoder.Quality, quality);
                        page.Save(ms, codec, p);
                        if (ms.Length <= MaxPhotoBytes) return ms.ToArray();
                    }
                }
            }
        }
    }
    public static byte[] ShrinkFile(string path) {
        var bytes = File.ReadAllBytes(path);
        try { using (var ms = new MemoryStream(bytes)) using (var image = Image.FromStream(ms)) return Shrink(image); }
        catch (ArgumentException) { }   // webp·heic: Windows에 읽는 부품이 있으면 그것으로 읽는다
        using (var png = Decode(bytes)) using (var image = Image.FromStream(png)) return Shrink(image);
    }
    static MemoryStream Decode(byte[] bytes) {
        using (var ms = new MemoryStream(bytes)) {
            var frame = System.Windows.Media.Imaging.BitmapFrame.Create(ms, System.Windows.Media.Imaging.BitmapCreateOptions.PreservePixelFormat, System.Windows.Media.Imaging.BitmapCacheOption.OnLoad);
            var encoder = new System.Windows.Media.Imaging.PngBitmapEncoder(); encoder.Frames.Add(frame);
            var result = new MemoryStream(); encoder.Save(result); result.Position = 0; return result;
        }
    }

    public static string Body(string kind, string title, string text, string info, int images) {
        return new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
            { "kind", kind }, { "title", title }, { "text", text }, { "info", info }, { "images", images } });
    }
    static string Post(string path, string body, string upload) {
        ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;   // TLS 1.2
        var request = (HttpWebRequest)WebRequest.Create(Url + path);
        request.Method = "POST"; request.UserAgent = "SAN14-AI-Installer"; request.Timeout = 60000; request.ContentType = "text/plain; charset=utf-8";
        if (upload != null) request.Headers["X-Upload"] = upload;
        var bytes = new UTF8Encoding(false).GetBytes(body);
        request.ContentLength = bytes.Length;
        using (var s = request.GetRequestStream()) s.Write(bytes, 0, bytes.Length);
        using (var r = request.GetResponse()) using (var reader = new StreamReader(r.GetResponseStream(), Encoding.UTF8)) return reader.ReadToEnd();
    }
    // 접수 번호를 돌려준다. lost = 끝내 보내지 못한 사진 수(글은 이미 접수됨).
    public static int Send(string body, List<byte[]> photos, out int lost) {
        var d = (Dictionary<string, object>)new JavaScriptSerializer().DeserializeObject(Post("/v1/report", body, null));
        int number = Convert.ToInt32(d["number"]); lost = 0;
        var uploads = (object[])d["uploads"];
        for (int i = 0; i < photos.Count; ++i) {
            bool ok = false;
            for (int attempt = 0; attempt < 3 && !ok; ++attempt) {
                if (attempt > 0) Thread.Sleep(2000);
                try { Post("/v1/image/" + d["id"] + "/" + (i + 1), Convert.ToBase64String(photos[i]), (string)uploads[i]); ok = true; } catch (WebException) { }
            }
            if (!ok) ++lost;
        }
        return number;
    }
    public static string Explain(Exception ex) {
        var web = ex as WebException; var r = web != null ? web.Response as HttpWebResponse : null;
        if (web != null && r == null) return "인터넷 연결을 확인하고 다시 보내 주세요.";
        if (r != null && (int)r.StatusCode == 429) return "잠시 뒤에 다시 보내 주세요. 짧은 시간에 여러 번 보낼 수 없습니다.";
        if (r != null && (int)r.StatusCode == 413) return "내용이 너무 깁니다. 글을 줄여 주세요.";
        return "지금은 제보를 받을 수 없습니다. 「파일로 저장」을 눌러 두었다가 나중에 보내 주세요.";
    }
}

// 함께 설치된 다른 모드 (사용자 2026-12-20). 읽기만 한다. 폴더 경로는 넣지 않고 게임 폴더 안의 파일 이름만 적는다.
static class OtherMods {
    const int MaxFiles = 80;
    // 통합패치 설치기의 기록(.san14ce_compat_r3\state.xml): 켠 번호와 판. 없으면 null.
    public static string Patch(string game) {
        var file = Path.Combine(game, @".san14ce_compat_r3\state.xml");
        if (!File.Exists(file)) return null;
        var xml = File.ReadAllText(file, Encoding.UTF8);
        var on = new SortedSet<int>(); int id;
        foreach (Match m in Regex.Matches(xml, "<Feature\\b[^>]*>"))
            if (Regex.IsMatch(m.Value, "\\benabled=\"true\"", RegexOptions.IgnoreCase) && int.TryParse(Regex.Match(m.Value, "\\bid=\"(\\d{1,3})\"").Groups[1].Value, out id)) on.Add(id);
        var version = Regex.Match(xml, "<SAN14Compat\\b[^>]*\\binstaller=\"([\\w.\\-]{1,20})\"").Groups[1].Value;
        return (version.Length > 0 ? version + ", " : "") + (on.Count > 0 ? "켠 번호 " + string.Join(", ", on) : "켠 번호 없음");
    }
    static string Hash(string path) {
        using (var sha = System.Security.Cryptography.SHA256.Create()) using (var s = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            return BitConverter.ToString(sha.ComputeHash(s), 0, 4).Replace("-", "").ToLowerInvariant();
    }
    // 게임 폴더와 SAN14Mods 안의 DLL 가운데 원작·AI 모드 것이 아닌 파일. 「이름 (해시 앞 8자리)」.
    public static List<string> Files(string game, string project, IEnumerable<string> ours) {
        var mine = new HashSet<string>(ours, StringComparer.OrdinalIgnoreCase) { "steam_api.dll", "steam_api64.dll" };
        var loader = Path.Combine(project, @"build\input_package\dinput8.dll");
        var found = new List<string>();
        var paths = Directory.GetFiles(game, "*.dll").Concat(Directory.GetFiles(game, "*.asi")).Where(p => !mine.Contains(Path.GetFileName(p)) && !Path.GetFileName(p).StartsWith("SAN14F_", StringComparison.OrdinalIgnoreCase)).ToList();
        var mods = Path.Combine(game, "SAN14Mods");
        if (Directory.Exists(mods)) paths.AddRange(Directory.GetFiles(mods, "*.dll", SearchOption.AllDirectories));
        foreach (var p in paths.OrderBy(p => p, StringComparer.OrdinalIgnoreCase)) {
            string hash;
            try { hash = Hash(p); } catch (Exception) { hash = "읽지 못함"; }
            bool proxy = string.Equals(p, Path.Combine(game, "dinput8.dll"), StringComparison.OrdinalIgnoreCase);
            try { if (proxy && File.Exists(loader) && hash == Hash(loader)) continue; } catch (Exception) { }
            found.Add(p.Substring(game.TrimEnd('\\').Length + 1) + " (" + hash + ")" + (proxy ? " ※ AI 모드의 파일이 아님" : ""));
        }
        return found;
    }
    public static void Append(StringBuilder text, string game, string project, IEnumerable<string> ours) {
        try { var patch = Patch(game); if (patch != null) text.Append("\n통합패치: ").Append(patch); } catch (Exception) { text.Append("\n통합패치: 기록을 읽지 못함"); }
        try {
            var files = Files(game, project, ours);
            text.Append("\n다른 모드 파일:").Append(files.Count == 0 ? " 없음" : "");
            foreach (var f in files.Take(MaxFiles)) text.Append("\n- ").Append(f);
            if (files.Count > MaxFiles) text.Append("\n- 그 밖 ").Append(files.Count - MaxFiles).Append("개");
        } catch (Exception) { text.Append("\n다른 모드 파일: 확인하지 못함"); }
    }
}

// 모드가 남긴 실패 기록 (src/fail_note.h, 사용자 2026-12-20 「2번은 준비해줘」): AI_TacticsMod\data\fail_notes.txt. 실패했을 때만 생긴다.
static class FailNotes {
    const int MaxLines = 20, MaxDays = 30;
    public static List<string> Lines(string project, DateTime now) {
        var file = Path.Combine(project, @"data\fail_notes.txt"); var found = new List<string>();
        if (!File.Exists(file)) return found;
        string all;
        using (var s = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) {
            if (s.Length > 65536) s.Seek(-65536, SeekOrigin.End);
            using (var r = new StreamReader(s, Encoding.ASCII)) all = r.ReadToEnd();
        }
        foreach (var raw in all.Split('\n')) {
            var line = raw.Trim(); DateTime at;
            // 우리 모양의 줄만: 날짜, 이름, 숫자와 파일 이름. 경로(: 뒤의 \, /)가 든 줄은 버린다.
            if (line.Length > 300 || !Regex.IsMatch(line, @"^\d{4}-\d\d-\d\d \d\d:\d\d:\d\d [a-z_.]+ [\x20-\x7E]+$") || line.IndexOfAny(new[] { '\\', '/', '<', '>', '`' }) >= 0) continue;
            if (!DateTime.TryParseExact(line.Substring(0, 19), "yyyy-MM-dd HH:mm:ss", System.Globalization.CultureInfo.InvariantCulture, System.Globalization.DateTimeStyles.None, out at) || (now - at).TotalDays > MaxDays) continue;
            found.Add(line);
        }
        return found.Skip(Math.Max(0, found.Count - MaxLines)).ToList();
    }
    public static void Append(StringBuilder text, string project) {
        try {
            var lines = Lines(project, DateTime.Now);
            text.Append("\n실패 기록:").Append(lines.Count == 0 ? " 없음" : "");
            foreach (var l in lines) text.Append("\n- ").Append(l);
        } catch (Exception) { text.Append("\n실패 기록: 읽지 못함"); }
    }
}

// 마지막 실행의 시작 상태 (src/start_state.h, 사용자 2026-12-22 「훅이 걸리는지 안걸리는지 그것도 로그에 넣어서 제보할때 첨부하게하면」): 게임을 켤 때마다 새로 쓴다.
static class StartState {
    const int MaxLines = 120;
    public static List<string> Lines(string project) {
        var file = Path.Combine(project, @"data\start_state.txt"); var found = new List<string>();
        if (!File.Exists(file)) return found;
        string all;
        using (var s = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) {
            if (s.Length > 65536) return found;
            using (var r = new StreamReader(s, Encoding.ASCII)) all = r.ReadToEnd();
        }
        foreach (var raw in all.Split('\n')) {
            var line = raw.Trim();
            // 우리 모양의 줄만: 첫 줄은 날짜와 start, 나머지는 소문자 낱말로 시작한다. 경로가 든 줄은 버린다.
            if (line.Length > 220 || !Regex.IsMatch(line, @"^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d start|[a-z]+ [\x20-\x7E]+)$") || line.IndexOfAny(new[] { '\\', '/', '<', '>', '`' }) >= 0) continue;
            found.Add(line); if (found.Count >= MaxLines) break;
        }
        return found;
    }
    public static void Append(StringBuilder text, string project) {
        try {
            var lines = Lines(project);
            text.Append("\n마지막 실행의 시작 상태:").Append(lines.Count == 0 ? " 기록 없음 (이 버전으로 게임을 켠 적이 없거나 모드가 시작하지 못함)" : "");
            foreach (var l in lines) text.Append("\n- ").Append(l);
        } catch (Exception) { text.Append("\n마지막 실행의 시작 상태: 읽지 못함"); }
    }
}

sealed partial class MainForm {
    const string ReportTab = "버그 제보 · 건의";
    readonly List<byte[]> photos = new List<byte[]>();
    RadioButton kindBug, kindIdea;
    readonly TextBox reportTitle = new TextBox(), reportText = new TextBox();
    readonly Label reportGuide = new Label(), reportMessage = new Label(), reportThanks = new Label();
    readonly FlowLayoutPanel photoStrip = new FlowLayoutPanel();
    readonly CheckBox reportInfo = new LacquerCheck();
    FlatButton sendButton, photoButton, saveButton;
    Action layoutReport;
    bool sending;

    void BuildReport() {
        var page = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Page, Visible = false, AllowDrop = true };
        var desk = new CoverPicture { Dock = DockStyle.Right, Width = Skin.S(300), Picture = Skin.Art("desk.jpg"), FocusX = 0.45f };
        var form = new Panel { Dock = DockStyle.Fill, AutoScroll = true, BackColor = Theme.Page };
        // 보내기 단추는 스크롤과 상관없이 늘 아래에 보인다.
        var bar = new Panel { Dock = DockStyle.Bottom, Height = Skin.S(54), BackColor = Theme.Page };
        var column = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Page };
        column.Controls.Add(form); column.Controls.Add(bar);
        page.Controls.Add(column); page.Controls.Add(desk);
        Func<string, Label> caption = text => new Label { Text = text, AutoSize = true, Font = Theme.Ui(10f, FontStyle.Bold), ForeColor = Theme.Text };
        Func<string, RadioButton> kind = text => {
            var b = new RadioButton { Text = text, Appearance = Appearance.Button, FlatStyle = FlatStyle.Flat, Size = new Size(Skin.S(84), Skin.S(34)), TextAlign = ContentAlignment.MiddleCenter, Font = Theme.Ui(10f, FontStyle.Bold), Cursor = Cursors.Hand, BackColor = Theme.Card, ForeColor = Theme.Text };
            b.FlatAppearance.BorderColor = Theme.Tile; b.FlatAppearance.CheckedBackColor = Theme.Header;
            b.CheckedChanged += (s, e) => { b.ForeColor = b.Checked ? Color.White : Theme.Text; ShowReportKind(); };
            return b;
        };
        var title = new Panel { Height = Skin.S(38), BackColor = Theme.Page };
        title.Paint += (s, e) => Skin.DrawTitle(e.Graphics, "title_report.png", ReportTab, 0, 0, Skin.S(34), Theme.Text);
        kindBug = kind("버그"); kindIdea = kind("건의");
        Label titleCaption = caption("제목"), textCaption = caption("내용"), photoCaption = caption("사진 (4장까지)");
        reportTitle.MaxLength = 80; reportText.MaxLength = Reports.MaxText;
        reportText.Multiline = true; reportText.AcceptsReturn = true; reportText.ScrollBars = ScrollBars.Vertical;
        foreach (var t in new[] { reportTitle, reportText }) {
            t.Font = Theme.Ui(10.5f); t.BorderStyle = BorderStyle.FixedSingle; t.BackColor = Theme.Card;
            t.TextChanged += (s, e) => { if (!sending) Say("", false); };
        }
        foreach (var l in new[] { reportGuide, reportMessage, reportThanks }) { l.AutoSize = false; l.Font = Theme.Ui(9.5f); l.ForeColor = Theme.Muted; }
        reportThanks.ForeColor = Theme.NewText; reportThanks.Font = Theme.Ui(10f, FontStyle.Bold);
        photoStrip.AutoSize = true; photoStrip.AutoSizeMode = AutoSizeMode.GrowAndShrink; photoStrip.WrapContents = true; photoStrip.BackColor = Theme.Page;
        photoButton = new FlatButton("사진 고르기…", false); saveButton = new FlatButton("파일로 저장", false); sendButton = new FlatButton("제보 보내기", true);
        var photoHint = new Label { AutoSize = true, Font = Theme.Ui(9f), ForeColor = Theme.Muted, Text = "사진을 첨부해 주세요. Ctrl+V로 붙일 수도 있습니다." };
        reportInfo.Text = "모드 버전, 켠 기능, 다른 모드 목록, 모드의 실패 기록을 보냅니다"; reportInfo.AutoSize = true; reportInfo.Checked = true; reportInfo.Font = Theme.Ui(9.5f); reportInfo.BackColor = Theme.Page;
        var look = new LinkLabel { Text = "내용 보기", AutoSize = true, Font = Theme.Ui(9.5f), LinkColor = Theme.Link, ActiveLinkColor = Theme.AccentDark };
        look.LinkClicked += (s, e) => ShowReportInfo();
        photoButton.Click += (s, e) => PickPhotos(); saveButton.Click += (s, e) => SaveReport(); sendButton.Click += (s, e) => SendReport();
        form.Controls.AddRange(new Control[] { title, reportThanks, kindBug, kindIdea, titleCaption, reportTitle, textCaption, reportGuide, reportText, photoCaption, photoButton, photoHint, photoStrip,
            reportInfo, look });
        bar.Controls.AddRange(new Control[] { reportMessage, saveButton, sendButton });
        reportMessage.TextAlign = ContentAlignment.MiddleLeft;
        bool inside = false;
        layoutReport = () => {
            if (inside || page.Width < 50) return;
            inside = true;
            desk.Visible = page.Width >= Skin.S(760); desk.Width = Math.Min(Skin.S(460), page.Width / 3);
            form.AutoScrollPosition = Point.Empty;
            int gap = Skin.S(10), x = 0, y = 0;
            int w = Math.Min(Skin.S(820), Math.Max(Skin.S(320), form.ClientSize.Width - SystemInformation.VerticalScrollBarWidth - Skin.S(12)));
            Action<Label> wrap = l => {
                int h = l.Text.Length == 0 ? 0 : TextRenderer.MeasureText(l.Text, l.Font, new Size(w - 8, 0), TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl).Height + 4;
                l.SetBounds(x, y, w, h); y += h;
            };
            title.SetBounds(x + 2, y, w, title.Height); y = title.Bottom + gap / 2;
            wrap(reportThanks); if (reportThanks.Text.Length > 0) y += gap / 2;
            kindBug.Location = new Point(x + 2, y); kindIdea.Location = new Point(kindBug.Right - 1, y); y = kindBug.Bottom + gap;
            titleCaption.Location = new Point(x, y); y = titleCaption.Bottom + 2;
            reportTitle.SetBounds(x + 2, y, w - 2, reportTitle.Height); y = reportTitle.Bottom + gap;
            textCaption.Location = new Point(x, y); y = textCaption.Bottom; wrap(reportGuide); y += 2;
            // 남는 높이는 내용 칸이 쓴다.
            int strip = photos.Count > 0 ? Skin.S(92) : 0;
            int rest = titleCaption.Height * 2 + photoButton.Height + reportInfo.Height + Skin.S(8) + gap * 3 + strip;
            reportText.SetBounds(x + 2, y, w - 2, Math.Max(Skin.S(96), Math.Min(Skin.S(340), form.ClientSize.Height - y - rest))); y = reportText.Bottom + gap;
            photoCaption.Location = new Point(x, y); y = photoCaption.Bottom + 4;
            photoButton.Location = new Point(x + 2, y); bool beside = photoButton.Right + gap + photoHint.Width <= x + w;   // 좁으면 안내 글을 단추 아래에 둔다
            photoHint.Location = beside ? new Point(photoButton.Right + gap, y + (photoButton.Height - photoHint.Height) / 2) : new Point(x, photoButton.Bottom + 4);
            y = (beside ? photoButton.Bottom : photoHint.Bottom) + 4;
            photoStrip.MaximumSize = new Size(w, 0); photoStrip.Location = new Point(x, y); y = (photos.Count > 0 ? photoStrip.Bottom : y) + gap;
            reportInfo.Location = new Point(x + 2, y); look.Location = new Point(reportInfo.Right + gap, y + (reportInfo.Height - look.Height) / 2); y = reportInfo.Bottom + gap;
            form.AutoScrollMinSize = new Size(0, y - gap + 4);
            sendButton.Location = new Point(x + w - sendButton.Width, Skin.S(10)); saveButton.Location = new Point(sendButton.Left - saveButton.Width - Skin.S(8), Skin.S(10));
            reportMessage.SetBounds(x, 0, Math.Max(10, saveButton.Left - Skin.S(8)), bar.Height);
            inside = false;
        };
        page.Resize += (s, e) => layoutReport();
        page.VisibleChanged += (s, e) => { if (!page.Visible) return; layoutReport(); };
        page.DragEnter += (s, e) => { if (e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy; };
        page.DragDrop += (s, e) => AddPhotoFiles((string[])e.Data.GetData(DataFormats.FileDrop));
        pages[ReportTab] = page; content.Controls.Add(page);
        kindBug.Checked = true;
    }

    void ShowReportKind() {
        if (kindBug == null || kindIdea == null) return;
        reportGuide.Text = kindIdea.Checked
            ? "무엇이 불편했는지, 어떻게 바뀌면 좋을지 자세히 적어 주세요."
            : "언제, 어느 화면에서, 무엇을 했더니 어떻게 됐는지 자세히 적어 주세요. 다시 해도 같은지도 적어 주시면 큰 도움이 됩니다. 다른 모드를 함께 쓰면 모드 이름과 통합패치 번호도 적어 주세요.";
        if (layoutReport != null) layoutReport();
    }
    void Say(string text, bool bad) {
        reportMessage.ForeColor = bad ? Theme.Accent : Theme.Muted;
        if (reportMessage.Text == text) return;
        reportMessage.Text = text; layoutReport();
    }

    // 게임 폴더 경로나 PC 사용자 이름은 넣지 않는다.
    string ReportInfo() {
        var installed = InstalledVersion();
        var text = new StringBuilder();
        text.Append("모드 버전: ").Append(installed ?? "설치 안 됨").Append(InstalledLocalDiagnostic(installed) ? " (로컬 개발판)" : "").Append("\n게임 실행 파일: ").Append(PeStamp());
        text.Append("\n켠 기능:");
        foreach (var f in Catalog.Items.Where(f => Catalog.Counted(f) && Effective(f)))
            text.Append("\n- ").Append(f.Label).Append(Catalog.Choices.ContainsKey(f.Id) ? " = " + values[f.Id] : "");
        OtherMods.Append(text, game, project, OurModules);
        FailNotes.Append(text, project);
        StartState.Append(text, project);
        return text.ToString();
    }
    void ShowReportInfo() {
        using (var dialog = new Form { Text = "함께 보낼 정보", Size = new Size(Skin.S(520), Skin.S(560)), StartPosition = FormStartPosition.CenterParent, ShowIcon = false, MinimizeBox = false, MaximizeBox = false, BackColor = Theme.Page })
        using (var box = new TextBox { Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, Dock = DockStyle.Fill, Font = Theme.Ui(10f), BackColor = Theme.Card, Text = ReportInfo().Replace("\n", "\r\n") }) {
            dialog.Controls.Add(box); box.Select(0, 0); dialog.ShowDialog(this);
        }
    }

    void PickPhotos() {
        using (var picker = new OpenFileDialog { Title = "제보에 붙일 사진을 골라 주세요", Filter = "사진|*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.webp;*.heic|모든 파일|*.*", Multiselect = true })
            if (picker.ShowDialog(this) == DialogResult.OK) AddPhotoFiles(picker.FileNames);
    }
    void AddPhotoFiles(string[] files) {
        if (sending || files == null) return;
        var failed = new List<string>(); int over = 0;
        Cursor = Cursors.WaitCursor;
        foreach (var file in files) {
            if (photos.Count >= Reports.MaxPhotos) { ++over; continue; }
            try { photos.Add(Reports.ShrinkFile(file)); } catch (Exception) { failed.Add(Path.GetFileName(file)); }
        }
        Cursor = Cursors.Default; ShowPhotos();
        Say(failed.Count > 0 ? "사진으로 열 수 없는 파일입니다: " + string.Join(", ", failed) : over > 0 ? "사진은 4장까지 붙일 수 있습니다." : "", true);
    }
    bool PastePhoto() {
        try {
            if (Clipboard.ContainsFileDropList()) { AddPhotoFiles(Clipboard.GetFileDropList().Cast<string>().ToArray()); return true; }
            if (!Clipboard.ContainsImage()) return false;
            if (sending) return true;
            if (photos.Count >= Reports.MaxPhotos) { Say("사진은 4장까지 붙일 수 있습니다.", true); return true; }
            using (var image = Clipboard.GetImage()) if (image != null) photos.Add(Reports.Shrink(image));
            ShowPhotos(); Say("", false); return true;
        } catch (Exception) { Say("클립보드의 사진을 읽지 못했습니다. 사진 파일로 저장한 뒤 「사진 고르기」를 눌러 주세요.", true); return true; }
    }
    protected override bool ProcessCmdKey(ref Message msg, Keys keyData) {
        if (keyData == (Keys.Control | Keys.V) && pages.ContainsKey(ReportTab) && pages[ReportTab].Visible && !Clipboard.ContainsText() && PastePhoto()) return true;
        return base.ProcessCmdKey(ref msg, keyData);
    }
    void ShowPhotos() {
        foreach (var old in photoStrip.Controls.Cast<Control>().ToList()) { photoStrip.Controls.Remove(old); old.Dispose(); }
        for (int i = 0; i < photos.Count; ++i) {
            var bytes = photos[i];
            var holder = new Panel { Size = new Size(Skin.S(140), Skin.S(84)), Margin = new Padding(2, 2, Skin.S(8), 2), BackColor = Theme.Header };
            Image picture;
            using (var ms = new MemoryStream(bytes)) using (var full = Image.FromStream(ms)) picture = new Bitmap(full, Math.Max(1, full.Width * Skin.S(84) / full.Height), Skin.S(84));
            var box = new PictureBox { Dock = DockStyle.Fill, SizeMode = PictureBoxSizeMode.Zoom, Image = picture };
            var remove = new Button { Text = "×", AccessibleName = "사진 " + (i + 1) + " 빼기", FlatStyle = FlatStyle.Flat, Dock = DockStyle.Right, Width = Skin.S(28),
                BackColor = Theme.Header, ForeColor = Theme.HeaderText, Font = Theme.Ui(11f), Cursor = Cursors.Hand };
            remove.FlatAppearance.BorderSize = 0;
            remove.Click += (s, e) => { if (sending) return; photos.Remove(bytes); BeginInvoke(new Action(ShowPhotos)); };
            holder.Disposed += (s, e) => picture.Dispose();
            holder.Controls.Add(box); holder.Controls.Add(remove);   // 오른쪽 빼기 단추가 먼저 자리를 잡는다
            photoStrip.Controls.Add(holder);
        }
        photoButton.Enabled = !sending && photos.Count < Reports.MaxPhotos;
        photoStrip.PerformLayout(); layoutReport();
    }

    string ReportProblem() {
        if (reportTitle.Text.Trim().Length == 0) return "제목을 적어 주세요.";
        if (reportText.Text.Trim().Length < Reports.MinText) return "내용을 조금 더 자세히 적어 주세요.";
        return null;
    }
    string ReportBody() {
        return Reports.Body(kindBug.Checked ? "bug" : "idea", reportTitle.Text.Trim(), reportText.Text.Trim(), reportInfo.Checked ? ReportInfo() : "", photos.Count);
    }
    void SetSending(bool value) {
        sending = value;
        foreach (var c in new Control[] { reportTitle, reportText, reportInfo, kindBug, kindIdea, sendButton, saveButton }) c.Enabled = !value;
        photoButton.Enabled = !value && photos.Count < Reports.MaxPhotos;
        sendButton.Text = value ? "보내는 중…" : "제보 보내기";
    }
    void SendReport() {
        if (sending) return;
        var problem = ReportProblem();
        if (problem != null) { Say(problem, true); (reportTitle.Text.Trim().Length == 0 ? reportTitle : reportText).Focus(); return; }
        var body = ReportBody(); var pictures = new List<byte[]>(photos);
        SetSending(true); Say("보내는 중입니다.", false);
        new Thread(() => {
            int number = 0, lost = 0; Exception error = null;
            try { number = Reports.Send(body, pictures, out lost); } catch (Exception ex) { error = ex; }
            try { BeginInvoke(new Action(() => ReportSent(number, lost, error))); } catch (InvalidOperationException) { }
        }) { IsBackground = true }.Start();
    }
    void ReportSent(int number, int lost, Exception error) {
        SetSending(false);
        if (error != null) { Say(Reports.Explain(error), true); return; }
        reportTitle.Clear(); reportText.Clear(); photos.Clear(); ShowPhotos();
        reportThanks.Text = "제보 " + number + "번으로 접수했습니다. 고맙습니다." + (lost > 0 ? " 사진 " + lost + "장은 보내지 못했습니다." : "");
        Say("", false); layoutReport();
    }
    void SaveReport() {
        var problem = ReportProblem();
        if (problem != null) { Say(problem, true); return; }
        using (var picker = new SaveFileDialog { Title = "제보를 파일로 저장", FileName = "AI모드_제보_" + DateTime.Now.ToString("yyyyMMdd_HHmm") + ".zip", Filter = "ZIP 파일|*.zip", InitialDirectory = Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory) }) {
            if (picker.ShowDialog(this) != DialogResult.OK) return;
            try { WriteReport(picker.FileName); Say("저장했습니다: " + picker.FileName, false); }
            catch (Exception ex) { Say("저장하지 못했습니다: " + ex.Message, true); }
        }
    }
    void WriteReport(string path) {
        using (var file = File.Create(path)) using (var zip = new ZipArchive(file, ZipArchiveMode.Create)) {
            using (var w = new StreamWriter(zip.CreateEntry("제보.txt").Open(), new UTF8Encoding(true)))
                w.Write("[" + (kindBug.Checked ? "버그" : "건의") + "] " + reportTitle.Text.Trim() + "\r\n\r\n" + reportText.Text.Trim() + "\r\n\r\n" + (reportInfo.Checked ? ReportInfo().Replace("\n", "\r\n") : ""));
            for (int i = 0; i < photos.Count; ++i) using (var s = zip.CreateEntry("사진" + (i + 1) + ".jpg", CompressionLevel.NoCompression).Open()) s.Write(photos[i], 0, photos[i].Length);
        }
    }
}
}
