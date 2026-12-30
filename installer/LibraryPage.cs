// 「자료실」 쪽과, 설치할 때 켠 기능의 그림을 받는 단계 (사용자 2026-12-26). 받기·풀기·기록은 Library.cs.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Threading;
using System.Windows.Forms;

namespace AiTacticsInstaller {

// 자료 하나: 그림, 이름, 나오는 사람, 설명, 상태와 단추 하나.
sealed class LibraryCard : Panel {
    public readonly object Item; public readonly FlatButton Action;
    readonly Image picture; readonly string title, people, text;
    readonly Font titleFont = Theme.Ui(12f, FontStyle.Bold), smallFont = Theme.Ui(9f), textFont = Theme.Ui(9.5f), stateFont = Theme.Ui(9.5f, FontStyle.Bold);
    string state = ""; Color stateColor = Theme.Muted; int percent = -1;
    public LibraryCard(object item, string title, string people, string text, byte[] jpeg) {
        Item = item; this.title = title; this.people = people; this.text = text; DoubleBuffered = true; ResizeRedraw = true; BackColor = Theme.Card;
        try { if (jpeg != null && jpeg.Length > 0) picture = Image.FromStream(new MemoryStream(jpeg)); } catch (ArgumentException) { }
        Action = new FlatButton("받기", false) { AccessibleName = title + " 받기" };
        Controls.Add(Action); AccessibleName = title;
    }
    public string StateText { get { return state; } }
    public void Show(string stateText, Color color, string action, bool enabled) {
        state = stateText; stateColor = color; percent = -1; Action.Visible = action != null; if (action != null) Action.Text = action; Action.Enabled = enabled; PerformLayout(); Invalidate();
    }
    public void Progress(int now) { percent = now; state = "받는 중 " + now + "%"; stateColor = Theme.Link; Invalidate(); }
    int Side { get { return picture == null ? 0 : Skin.S(148); } }
    Rectangle Words { get { int x = Skin.S(12) + (Side > 0 ? Side + Skin.S(14) : Skin.S(4)); return new Rectangle(x, Skin.S(12), Math.Max(60, Width - x - Skin.S(14)), 0); } }
    const TextFormatFlags Wrap = TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl | TextFormatFlags.NoPrefix;
    int High(string s, Font f, int w) { return s.Length == 0 ? 0 : TextRenderer.MeasureText(s, f, new Size(w, 0), Wrap).Height; }
    public int Fit(int width) {   // 이 너비에서 필요한 높이
        int w = Math.Max(60, width - Words.X - Skin.S(14));
        return Math.Max(Side + Skin.S(24), Skin.S(12) + High(title, titleFont, w) + Skin.S(2) + High(people, smallFont, w) + Skin.S(6) + High(text, textFont, w) + Skin.S(10) + Action.Height + Skin.S(12));
    }
    protected override void OnLayout(LayoutEventArgs e) { base.OnLayout(e); if (Action != null) Action.Location = new Point(Width - Action.Width - Skin.S(14), Height - Action.Height - Skin.S(12)); }
    protected override void OnPaint(PaintEventArgs e) {
        var g = e.Graphics; var r = Words;
        using (var pen = new Pen(Theme.Border)) g.DrawRectangle(pen, 0, 0, Width - 1, Height - 1);
        if (picture != null) { g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.DrawImage(picture, new Rectangle(Skin.S(12), Skin.S(12), Side, Side)); }
        int y = r.Y;
        Action<string, Font, Color, int> put = (s, f, c, gap) => { int h = High(s, f, r.Width); TextRenderer.DrawText(g, s, f, new Rectangle(r.X, y, r.Width, h), c, Wrap); y += h + gap; };
        put(title, titleFont, Theme.Text, Skin.S(2)); put(people, smallFont, Theme.Tile, Skin.S(6)); put(text, textFont, Theme.Muted, 0);
        int bottom = Height - Skin.S(12) - Action.Height;
        TextRenderer.DrawText(g, state, stateFont, new Rectangle(r.X, bottom, Math.Max(10, (Action.Visible ? Action.Left : Width) - r.X - Skin.S(8)), Action.Height), stateColor, TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix);
        if (percent >= 0) using (var bar = new SolidBrush(Theme.Link)) g.FillRectangle(bar, 1, Height - Skin.S(4), (Width - 2) * percent / 100, Skin.S(4) - 1);
    }
    protected override void Dispose(bool disposing) { if (disposing) { if (picture != null) picture.Dispose(); titleFont.Dispose(); smallFont.Dispose(); textFont.Dispose(); stateFont.Dispose(); } base.Dispose(disposing); }
}

sealed partial class MainForm {
    const string LibraryTab = "자료실";
    Library.Shelf shelf, online, packed;   // 화면에 보이는 목록, 이번 실행에서 새로 받은 목록, 설치된 판(아직 없으면 배포 폴더)과 함께 온 목록
    DateTime askedAt = DateTime.MinValue;
    bool fetching;   // 내려받는 중: 반쪽 파일을 남기지 않으므로 창을 닫아도 된다
    string fillNote = "";
    readonly List<LibraryCard> cards = new List<LibraryCard>();
    readonly Panel libraryShelf = new Panel();
    readonly Label libraryGuide = new Label(), libraryMessage = new Label(), artCaption = new Label(), sceneCaption = new Label();
    readonly CheckBox firstAll = new LacquerCheck();
    FlatButton folderButton, allButton, importButton;
    Action layoutLibrary;

    static string Mega(long bytes) { return (bytes / 1048576.0).ToString("0.0", System.Globalization.CultureInfo.InvariantCulture) + " MB"; }
    string ModVersion() { return InstalledVersion() ?? PackageVersion(game); }
    bool ModReady { get { return InstalledVersion() != null; } }

    void BuildLibrary() {
        var page = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Page, Visible = false };
        var bar = new Panel { Dock = DockStyle.Bottom, Height = Skin.S(54), BackColor = Theme.Page };
        var top = new Panel { Dock = DockStyle.Top, BackColor = Theme.Page };
        var title = new Panel { Height = Skin.S(38), BackColor = Theme.Page };
        title.Paint += (s, e) => Skin.DrawTitle(e.Graphics, "title_library.png", LibraryTab, 0, 0, Skin.S(34), Theme.Text);
        libraryShelf.Dock = DockStyle.Fill; libraryShelf.AutoScroll = true; libraryShelf.BackColor = Theme.Page;
        libraryGuide.AutoSize = false; libraryGuide.Font = Theme.Ui(9.5f); libraryGuide.ForeColor = Theme.Muted;
        libraryGuide.Text = "새 시나리오를 골라 받는 곳입니다. 받은 시나리오는 게임을 켜면 시나리오 목록에 나옵니다. 시나리오 파일이 있는 폴더는 「시나리오 폴더 열기」로 엽니다.";
        libraryMessage.AutoSize = false; libraryMessage.AutoEllipsis = true; libraryMessage.TextAlign = ContentAlignment.MiddleLeft; libraryMessage.Font = Theme.Ui(9.5f); libraryMessage.ForeColor = Theme.Muted;
        firstAll.AutoSize = true; firstAll.Checked = true; firstAll.Font = Theme.Ui(10f, FontStyle.Bold); firstAll.ForeColor = Theme.Text;
        foreach (var c in new[] { sceneCaption, artCaption }) { c.AutoSize = true; c.Font = Theme.Ui(11f, FontStyle.Bold); c.ForeColor = Theme.Text; }
        sceneCaption.Text = "시나리오"; artCaption.Text = "기능에 쓰는 그림";
        folderButton = new FlatButton("시나리오 폴더 열기", false); allButton = new FlatButton("모두 받기", true); importButton = new FlatButton("받아 둔 파일 넣기…", false);
        folderButton.Click += (s, e) => OpenScenarioFolder();
        allButton.Click += (s, e) => { if (shelf != null) Receive(shelf.Scenes.Where(Wanted).Cast<object>().ToList()); };
        importButton.Click += (s, e) => PickLibraryFiles();
        hint.SetToolTip(importButton, "다른 PC나 브라우저로 받아 둔 자료실 파일(.zip, .pack)을 넣습니다.");
        top.Controls.AddRange(new Control[] { title, libraryGuide, firstAll, folderButton, allButton });
        bar.Controls.AddRange(new Control[] { libraryMessage, importButton });
        libraryShelf.Controls.Add(sceneCaption); libraryShelf.Controls.Add(artCaption);
        page.Controls.Add(libraryShelf); page.Controls.Add(top); page.Controls.Add(bar);
        bool inside = false;
        layoutLibrary = () => {
            if (inside || page.Width < 50) return;
            inside = true;
            int w = page.ClientSize.Width, gap = Skin.S(10), y = 0;
            title.SetBounds(2, 0, Math.Max(10, w - allButton.Width - folderButton.Width - Skin.S(24)), title.Height);
            allButton.Location = new Point(w - allButton.Width, 0); folderButton.Location = new Point(allButton.Left - folderButton.Width - Skin.S(8), 0);
            y = Math.Max(title.Bottom, allButton.Bottom) + Skin.S(4);
            libraryGuide.SetBounds(0, y, w, TextRenderer.MeasureText(libraryGuide.Text, libraryGuide.Font, new Size(w - 8, 0), TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl).Height + 4); y = libraryGuide.Bottom + Skin.S(4);
            if (firstShown) { firstAll.Location = new Point(2, y); y = firstAll.Bottom + Skin.S(4); }
            top.Height = y + Skin.S(4);
            // 카드: 넓은 화면은 두 줄로 나란히.
            libraryShelf.SuspendLayout(); libraryShelf.AutoScrollPosition = Point.Empty;
            int room = libraryShelf.ClientSize.Width - (libraryShelf.VerticalScroll.Visible ? 0 : SystemInformation.VerticalScrollBarWidth) - Skin.S(4), across = Math.Max(1, room / Skin.S(500)), each = (room - gap * (across - 1)) / across; y = 0;
            foreach (var group in new[] { cards.Where(c => c.Item is Library.Scene).ToList(), cards.Where(c => c.Item is Library.Art).ToList() }) {
                var caption = group.Count > 0 && group[0].Item is Library.Art ? artCaption : sceneCaption;
                if (group.Count == 0) continue;
                caption.Location = new Point(0, y); y = caption.Bottom + Skin.S(6);
                for (int i = 0; i < group.Count; i += across) {
                    var line = group.Skip(i).Take(across).ToList(); int high = line.Max(c => c.Fit(each));
                    for (int k = 0; k < line.Count; ++k) line[k].SetBounds(k * (each + gap), y, each, high);
                    y += high + gap;
                }
                y += Skin.S(8);
            }
            sceneCaption.Visible = cards.Any(c => c.Item is Library.Scene); artCaption.Visible = cards.Any(c => c.Item is Library.Art);
            libraryShelf.AutoScrollMinSize = new Size(0, y); libraryShelf.ResumeLayout();
            importButton.Location = new Point(w - importButton.Width, Skin.S(10)); libraryMessage.SetBounds(0, Skin.S(4), Math.Max(10, importButton.Left - Skin.S(8)), bar.Height - Skin.S(4));
            inside = false;
        };
        page.Resize += (s, e) => layoutLibrary();
        page.VisibleChanged += (s, e) => { if (!page.Visible) return; if (online == null && (DateTime.Now - askedAt).TotalSeconds > 30) FetchShelf(); RefreshLibrary(); };
        pages[LibraryTab] = page; content.Controls.Add(page);
    }

    void Tell(string text, bool bad) { libraryMessage.Text = text; libraryMessage.ForeColor = bad ? Theme.Accent : Theme.Muted; }

    // 목록은 열 때 한 번 새로 받는다. 못 받으면 설치된 판과 함께 온 목록을 보인다.
    void FetchShelf() {
        if (!AutoCheck && Library.Url == Library.Home) return;
        askedAt = DateTime.Now;
        new Thread(() => {
            Library.Shelf found = null; string error = null;
            try { found = Library.Fetch(); } catch (Exception ex) { error = Library.Explain(ex); }
            try { BeginInvoke(new Action(() => { if (found != null) online = found; Tell(error == null ? "" : "자료실의 새 목록을 불러오지 못했습니다. " + error, error != null); LoadShelf(); })); } catch (InvalidOperationException) { }
        }) { IsBackground = true }.Start();
    }
    void LoadShelf() {
        if (layoutLibrary == null) return;
        packed = Library.Local(project) ?? (package == null ? null : Library.Local(Path.Combine(package, "AI_TacticsMod"))); shelf = online ?? packed ?? new Library.Shelf();
        foreach (var c in cards) { libraryShelf.Controls.Remove(c); c.Dispose(); }
        cards.Clear();
        foreach (var s in shelf.Scenes) cards.Add(new LibraryCard(s, s.Title, s.People, s.Text, s.Picture));
        // 그림은 설치된 판의 목록만 따른다: 새 목록의 그림은 다음 판의 것일 수 있다.
        foreach (var a in (packed ?? shelf).Arts) {
            var users = Library.Needs.Where(n => n.Value.Contains(a.Id)).Select(n => "「" + Catalog.ById(n.Key).Label + "」").ToList();
            cards.Add(new LibraryCard(a, a.Name, "", string.Join(", ", users) + "에 쓰는 그림입니다. 그 기능을 켜고 「설치 / 적용」을 누르면 저절로 받습니다.", null));
        }
        foreach (var c in cards) { var card = c; card.Action.Click += (s, e) => Receive(new List<object> { card.Item }); libraryShelf.Controls.Add(card); }
        RefreshLibrary();
    }
    int freshScenes;   // 받은 시나리오 가운데 새 판이 나온 수: 업데이트 뒤에 저절로 받지 않으므로 아래 안내 줄에도 말한다(audit1226-2)
    bool firstShown;   // 확대전장을 한 번도 받지 않은 게임 폴더: 「설치 / 적용」할 때 함께 받을지 고르는 칸을 보인다
    bool EditorOn { get { return Effective(Catalog.ById("scenario_editor.enabled")); } }
    bool FirstTime() { return shelf != null && shelf.Scenes.Count > 0 && EditorOn && Library.First(project); }
    // A build of our own (v18.8.7-local761) keeps an old number and has everything the last release has.
    static bool ModAllows(string installed, Library.Scene s) { return s.Mod.Length == 0 || installed == null || installed.Contains("-local") || Updates.Compare(installed, s.Mod) >= 0; }
    bool Wanted(Library.Scene s) { int state = Library.State(project, s); return (state == Library.None || state == Library.Newer) && ModAllows(ModVersion(), s); }
    void RefreshLibrary() {
        if (shelf == null || layoutLibrary == null) return;
        bool ready = ModReady; var installed = ModVersion(); int fresh = 0, lacking = 0;
        foreach (var c in cards) {
            var s = c.Item as Library.Scene; var a = c.Item as Library.Art; bool can = ready && !busy;
            if (s != null) {
                int state = Library.State(project, s); string size = " (" + Mega(s.Bytes) + ")";
                if (!ModAllows(installed, s)) c.Show("모드 " + s.Mod + "부터 쓸 수 있습니다", Theme.Bad, null, false);
                else if (state == Library.Got) c.Show("✓ 받음", Theme.NewText, null, false);
                else if (state == Library.Newer) { ++fresh; c.Show("새 판이 나왔습니다", Theme.ChangedText, "새 판 받기" + size, can); }
                else if (state == Library.Gone) c.Show("폴더에서 지웠습니다", Theme.Muted, "다시 받기" + size, can);
                else c.Show("", Theme.Muted, "받기" + size, can);
            } else {
                bool there = Library.Exists(project, a.Id), used = Library.Needs.Any(n => n.Value.Contains(a.Id) && Effective(Catalog.ById(n.Key)));
                if (ready && used && !there) ++lacking;
                c.Show(there ? "✓ 받음" : ready && used ? "켠 기능에 필요합니다" : "", there ? Theme.NewText : Theme.ChangedText, there ? null : "받기 (" + Mega(a.Bytes) + ")", can);
            }
        }
        var wanted = shelf.Scenes.Where(Wanted).ToList();
        allButton.Text = wanted.Count == 0 ? "모두 받음" : (wanted.All(s => Library.State(project, s) == Library.Newer) ? "새 판 모두 받기" : "모두 받기") + " (" + wanted.Count + "개, " + Mega(wanted.Sum(s => s.Bytes)) + ")";
        allButton.Enabled = wanted.Count > 0 && ready && !busy; importButton.Enabled = ready && !busy;
        firstShown = FirstTime();
        firstAll.Visible = firstShown; firstAll.Enabled = !busy;
        firstAll.Text = "「설치 / 적용」을 누를 때 시나리오도 모두 받기 (" + shelf.Scenes.Count + "개, " + Mega(shelf.Scenes.Sum(s => s.Bytes)) + ")";
        if (!ready && !busy && libraryMessage.Text.Length == 0) Tell("모드를 설치한 뒤에 받을 수 있습니다.", false);
        if (fresh != freshScenes) { freshScenes = fresh; if (fresh > 0) Append("자료실: 받은 시나리오 가운데 " + fresh + "개의 새 판이 나왔습니다. 「자료실」에서 받을 수 있습니다."); UpdateSummary(); }
        int marks = fresh + lacking; tabButtons[LibraryTab].Text = LibraryTab + (marks > 0 ? "  ●" + marks : "");
        layoutLibrary();
    }

    void OpenScenarioFolder() {
        var folder = Library.Folder(project);
        if (!Directory.Exists(folder)) {
            if (!ModReady) { MessageBox.Show(this, "아직 시나리오 폴더가 없습니다. 먼저 「설치 / 적용」을 눌러 모드를 설치해 주세요.", Text, MessageBoxButtons.OK, MessageBoxIcon.Information); return; }
            try { Directory.CreateDirectory(folder); } catch (UnauthorizedAccessException) { OfferElevation(); return; }
        }
        try { Process.Start(new ProcessStartInfo("explorer.exe", "\"" + folder + "\"") { UseShellExecute = true }); }
        catch (Exception ex) { MessageBox.Show(this, "폴더를 열지 못했습니다: " + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning); }
    }

    LibraryCard CardOf(object item) { return cards.FirstOrDefault(c => c.Item == item); }
    static string NameOf(object item) { var s = item as Library.Scene; return s != null ? s.Title : ((Library.Art)item).Name; }
    void OnUi(Action action) { try { BeginInvoke(action); } catch (InvalidOperationException) { } }
    Action<int> Meter(object item) { return now => OnUi(() => { var c = CardOf(item); if (c != null) c.Progress(now); }); }

    // 고른 것을 차례로 받는다. files = 이미 받아 둔 내용(직접 넣기).
    void Receive(List<object> items, Dictionary<object, byte[]> files = null) {
        if (busy || items.Count == 0) return;
        if (!ModReady) { Tell("모드를 설치한 뒤에 받을 수 있습니다.", true); return; }
        bool running = GameRunning(); var where = project;
        SetBusy(true); fetching = true; Tell("받는 중입니다.", false);
        new Thread(() => {
            var done = new List<string>(); var results = new HashSet<int>(); string error = null; bool denied = false;
            foreach (var item in items) {
                var s = item as Library.Scene; var a = item as Library.Art;
                try {
                    byte[] data;
                    if (files == null || !files.TryGetValue(item, out data)) data = s != null ? Library.Download(s.Asset, s.Sha, s.Bytes, Meter(item)) : Library.Download(a.Asset, a.Sha, a.Bytes, Meter(item));
                    if (s != null) results.Add(Library.Install(where, s, data, running)); else Library.Install(where, a, data);
                    done.Add(NameOf(item)); Append("자료실: " + NameOf(item) + " 받음");
                } catch (Exception ex) { error = NameOf(item) + "을(를) 받지 못했습니다. " + Library.Explain(ex); denied = ex is UnauthorizedAccessException; Append("자료실: " + error); break; }
            }
            OnUi(() => {
                fetching = false; SetBusy(false);   // 카드의 상태도 새로 읽는다
                var text = error ?? (done.Count == 1 ? "「" + done[0] + "」을(를) 받았습니다." : done.Count + "개를 받았습니다.");
                if (error == null && results.Contains(Library.NextRun)) text += " 게임을 다시 켜면 나옵니다.";
                if (results.Contains(Library.Beside)) text += " 직접 고치거나 지운 시나리오는 그대로 두었습니다. 새 판은 게임을 켤 때 「새 …」라는 이름으로 들어갑니다.";
                if (results.Contains(Library.Kept)) text += " 같은 이름의 시나리오 파일이 이미 있어 그대로 두었습니다. 자료실 것을 쓰려면 그 파일의 이름을 바꾼 뒤 「다시 받기」를 누르세요.";
                Tell(text, error != null);
                if (denied) OfferElevation();
            });
        }) { IsBackground = true }.Start();
    }
    void PickLibraryFiles() {
        using (var picker = new OpenFileDialog { Title = "받아 둔 자료실 파일을 골라 주세요", Filter = "자료실 파일|*.zip;*.pack", Multiselect = true })
            if (picker.ShowDialog(this) == DialogResult.OK) ImportLibraryFiles(picker.FileNames);
    }
    // 이름이 아니라 내용(SHA-256)으로 무엇인지 안다.
    void ImportLibraryFiles(string[] names) {
        var files = new Dictionary<object, byte[]>(); var unknown = new List<string>();
        foreach (var name in names) {
            byte[] data = null; object item = null;
            try { if (new FileInfo(name).Length < Library.SceneMost) data = File.ReadAllBytes(name); } catch (IOException) { } catch (UnauthorizedAccessException) { }
            if (data != null) { var sha = Library.Sha(data); item = cards.Select(c => c.Item).FirstOrDefault(i => (i is Library.Scene ? ((Library.Scene)i).Sha : ((Library.Art)i).Sha) == sha); }
            if (item == null) unknown.Add(Path.GetFileName(name)); else files[item] = data;
        }
        if (unknown.Count > 0) { Tell("자료실의 파일이 아니거나 지난 판의 파일입니다: " + string.Join(", ", unknown), true); return; }
        Receive(files.Keys.ToList(), files);
    }

    // ---- 설치할 때 받는 것 ----
    long FillBytes() {   // 「설치 / 적용」을 누르면 함께 받을 크기(아래 안내 줄). 파일의 내용까지 견주는 일은 받을 때 한다.
        if (packed == null) return 0;
        var ids = new HashSet<string>(ArtFeatures().SelectMany(f => Library.Needs[f]));
        return packed.Arts.Where(a => ids.Contains(a.Id) && !Library.Exists(project, a.Id)).Sum(a => a.Bytes) + (SceneFill() ? shelf.Scenes.Sum(s => s.Bytes) : 0);
    }
    List<string> ArtFeatures() { return Library.Needs.Keys.Where(id => Effective(Catalog.ById(id))).ToList(); }
    bool SceneFill() { return firstShown && firstAll.Checked; }
    // 켠 기능에 없는 그림과 첫 설치의 시나리오를 받는다(화면이 아닌 스레드). 설치하는 길마다 배포 파일을 복사한 뒤, 적용하기 전에 부른다.
    // 돌려주는 값 = 그림을 받지 못해 쓸 수 없는 기능. 쓸 권한이 없으면 예외를 그대로 보낸다.
    List<string> Fill(List<string> features, bool scenes) {
        var lost = new List<string>(); bool dead = false; fillNote = "";   // dead: 인터넷이 없으면 나머지를 하나씩 기다리지 않는다
        Func<long, Action<int>> log = bytes => { int step = 0; return now => { if (bytes > 1 << 20 && now / 25 > step) { step = now / 25; Append("  내려받는 중 " + step * 25 + "%"); } }; };
        Func<Exception, bool> offline = ex => { var web = ex as System.Net.WebException; return web != null && web.Response == null; };
        foreach (var art in Library.Missing(project, features)) {
            try {
                if (dead) throw new System.Net.WebException();
                Append("자료실: " + art.Name + " 받는 중 (" + Mega(art.Bytes) + ")");
                Library.Install(project, art, Library.Download(art.Asset, art.Sha, art.Bytes, log(art.Bytes)));
            } catch (UnauthorizedAccessException) { throw; }
            catch (Exception ex) {
                dead |= offline(ex); Append("자료실: " + art.Name + "을(를) 받지 못했습니다. " + Library.Explain(ex));
                foreach (var f in features) if (Library.Needs[f].Contains(art.Id) && !lost.Contains(f)) lost.Add(f);
            }
        }
        if (!scenes) return lost;
        Library.Shelf list = online;
        if (list == null && !dead) try { list = Library.Fetch(); } catch (Exception ex) { dead |= offline(ex); }
        if (list == null) list = Library.Local(project);
        var version = PackageVersion(game); var wanted = list == null ? new List<Library.Scene>() : list.Scenes.Where(s => ModAllows(version, s)).ToList(); int got = 0; bool running = GameRunning();
        if (wanted.Count > 0 && !dead) Append("자료실: 시나리오 " + wanted.Count + "개 받는 중 (" + Mega(wanted.Sum(s => s.Bytes)) + ")");
        foreach (var s in wanted) {
            if (dead) break;
            try { Library.Install(project, s, Library.Download(s.Asset, s.Sha, s.Bytes, null), running); ++got; }
            catch (UnauthorizedAccessException) { throw; }
            catch (Exception ex) { dead |= offline(ex); Append("자료실: " + s.Title + "을(를) 받지 못했습니다. " + Library.Explain(ex)); }
        }
        if (got > 0) Append("자료실: 시나리오 " + got + "개 받음");
        if (got < wanted.Count) { fillNote = "시나리오 " + (wanted.Count - got) + "개를 받지 못했습니다. 「자료실」에서 다시 받을 수 있습니다."; Append("자료실: " + fillNote); }
        return lost;
    }
    void TurnOff(List<string> features) {   // 그림이 없는 기능은 끈 채 설치한다
        if (features.Count == 0) return;
        foreach (var f in features) values[f] = 0;
        FeatureIni.Load(settings).Save(settings, values); SyncRows(); UpdateSummary();
        Append("그림이 없어 끈 기능: " + string.Join(", ", features.Select(f => Catalog.ById(f).Label)));
        fillNote = string.Join(", ", features.Select(f => "「" + Catalog.ById(f).Label + "」")) + "에 쓰는 그림을 받지 못해 이 기능을 껐습니다. 인터넷 연결을 확인하고 다시 켠 뒤 「설치 / 적용」을 눌러 주세요." + (fillNote.Length > 0 ? "\n" + fillNote : "");
    }
    // 다른 스레드에서 받은 뒤 화면 스레드에서 next를 잇는다. 받을 것이 없으면 바로 잇는다.
    void FillThen(bool scenes, Action next) {
        var features = ArtFeatures();
        if (!scenes && (features.Count == 0 || Library.Local(project) == null)) { next(); return; }
        ShowTab("작업 기록");
        SetBusy(true); fetching = true;
        new Thread(() => {
            var lost = new List<string>(); Exception error = null;
            try { lost = Fill(features, scenes); } catch (Exception ex) { error = ex; }
            OnUi(() => {
                fetching = false; SetBusy(false);
                if (error is UnauthorizedAccessException) { OfferElevation(); return; }
                if (error != null) Append("자료실: " + Library.Explain(error));
                try { TurnOff(lost); } catch (UnauthorizedAccessException) { OfferElevation(); return; }
                next();
            });
        }) { IsBackground = true }.Start();
    }
    // 옛 설치 관리자가 업데이트하고 이 설치 관리자를 열었다: 그 판에 없던 그림과, v19보다 옛 판이면 시나리오도 받는다. 켠 기능은 끄지 않는다(그림이 없으면 원작 모습이다).
    void FillAfterUpdate() {
        var features = ArtFeatures(); bool scenes = SceneFill();
        if (Library.Local(project) == null || (!scenes && Library.Missing(project, features).Count == 0)) return;
        SetBusy(true); fetching = true;
        new Thread(() => {
            try { Fill(features, scenes); } catch (Exception ex) { Append("자료실: " + Library.Explain(ex)); }
            OnUi(() => { fetching = false; SetBusy(false); });
        }) { IsBackground = true }.Start();
    }
}
}
