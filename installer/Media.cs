// 기능 설명 사진·영상 (사용자 2026-12-19). EXE 안의 자료 media.<기능 Id>.jpg / .mp4가 있는 기능만 「사진 보기」「영상 보기」와
// 오른쪽 칸이 생긴다(사용자 「안올리면 칸 띄우지마」). 자료는 tools/installer_media.py가 만든다.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Windows.Forms;

namespace AiTacticsInstaller {

static class Media {
    static readonly HashSet<string> names = new HashSet<string>(Assembly.GetExecutingAssembly().GetManifestResourceNames().Where(n => n.StartsWith("media.")));
    public static bool Video(string id) { return names.Contains("media." + id + ".mp4"); }
    public static bool Photo(string id) { return names.Contains("media." + id + ".jpg"); }
    // 한 기능에 여러 장: <Id>, <Id>.2 … <Id>.20 순서로 넘겨 본다.
    public static List<string> Pieces(string id) { return new[] { id }.Concat(Enumerable.Range(2, 19).Select(n => id + "." + n)).Where(n => Video(n) || Photo(n)).ToList(); }
    public static string LinkText(string id) {
        var all = Pieces(id); if (all.Count == 0) return "";
        return (all.Any(Video) ? "▶ 영상 보기" : "사진 보기") + (all.Count > 1 ? " (" + all.Count + ")" : "");
    }
}

// 설치기 위에 뜨는 테두리 없는 창. Esc로 닫고 ← →로 넘긴다.
sealed class MediaView : Form {
    public event Action Escape; public event Action<int> Turn;
    public MediaView() {
        FormBorderStyle = FormBorderStyle.None; StartPosition = FormStartPosition.Manual; ShowInTaskbar = false; AutoScaleMode = AutoScaleMode.None;
        AllowTransparency = true; DoubleBuffered = true; BackColor = Theme.Tile; Padding = new Padding(1);
    }
    protected override CreateParams CreateParams { get { var p = base.CreateParams; p.ClassStyle |= 0x20000; return p; } }   // CS_DROPSHADOW
    protected override bool ProcessCmdKey(ref Message m, Keys key) {
        if (key == Keys.Escape) { if (Escape != null) Escape(); return true; }
        if (key == Keys.Left || key == Keys.Right) { if (Turn != null) Turn(key == Keys.Left ? -1 : 1); return true; }
        return base.ProcessCmdKey(ref m, key);
    }
}

sealed partial class MainForm {
    readonly Panel mediaPanel = new Panel(), mediaStage = new Panel();
    readonly Label mediaTitle = new Label(), mediaCount = new Label();
    readonly Panel mediaTurn = new Panel();
    readonly MediaView mediaView = new MediaView();
    readonly Timer mediaClock = new Timer();
    readonly System.Diagnostics.Stopwatch mediaWatch = new System.Diagnostics.Stopwatch();
    bool mediaClosing, mediaMoving; double mediaFade, mediaFrom; int mediaFrames;
    string mediaId, mediaFile; int mediaIndex; List<string> mediaPieces = new List<string>();
    readonly ToolTip hint = new ToolTip();
    Action stopVideo;

    void BuildMedia() {
        mediaPanel.BackColor = Theme.Header; mediaPanel.Padding = new Padding(Skin.S(12), Skin.S(8), Skin.S(12), Skin.S(12));
        var top = new Panel { Dock = DockStyle.Top, Height = Skin.S(36), BackColor = Theme.Header };
        mediaTitle.Dock = DockStyle.Fill; mediaTitle.ForeColor = Theme.HeaderText; mediaTitle.Font = Theme.Ui(11f, FontStyle.Bold); mediaTitle.TextAlign = ContentAlignment.MiddleLeft; mediaTitle.AutoEllipsis = true;
        var close = new Button { Dock = DockStyle.Right, Width = Skin.S(64), Text = "닫기", FlatStyle = FlatStyle.Flat, ForeColor = Theme.HeaderText, BackColor = Theme.Header, Font = Theme.Ui(9.5f), Cursor = Cursors.Hand };
        close.FlatAppearance.BorderColor = Theme.Tile; close.FlatAppearance.MouseOverBackColor = Theme.HeaderHover;
        mediaTurn.Dock = DockStyle.Bottom; mediaTurn.Height = Skin.S(40); mediaTurn.BackColor = Theme.Header; mediaTurn.Padding = new Padding(0, Skin.S(8), 0, 0);
        mediaCount.Dock = DockStyle.Fill; mediaCount.ForeColor = Theme.HeaderText; mediaCount.Font = Theme.Ui(10f); mediaCount.TextAlign = ContentAlignment.MiddleCenter;
        mediaTurn.Controls.Add(mediaCount);
        foreach (var step in new[] { -1, 1 }) {
            var b = new Button { Dock = step < 0 ? DockStyle.Left : DockStyle.Right, Width = Skin.S(72), Text = step < 0 ? "◀ 이전" : "다음 ▶", FlatStyle = FlatStyle.Flat, ForeColor = Theme.HeaderText, BackColor = Theme.Header, Font = Theme.Ui(9.5f), Cursor = Cursors.Hand };
            b.FlatAppearance.BorderColor = Theme.Tile; b.FlatAppearance.MouseOverBackColor = Theme.HeaderHover;
            int move = step; b.Click += (s, e) => TurnMedia(move); mediaTurn.Controls.Add(b);
        }
        close.Click += (s, e) => CloseMedia();
        top.Controls.Add(mediaTitle); top.Controls.Add(close);
        mediaStage.Dock = DockStyle.Fill; mediaStage.BackColor = Theme.Header;
        mediaPanel.Controls.Add(mediaStage); mediaPanel.Controls.Add(mediaTurn); mediaPanel.Controls.Add(top);
        // 목록 위에 띄운다. 목록을 밀면 설명의 줄바꿈을 모두 다시 계산해서 끊긴다 (사용자 2026-12-19 「위에 띄워서 열고 닫는식」).
        mediaPanel.Dock = DockStyle.Fill; mediaPanel.Visible = true; mediaView.Controls.Add(mediaPanel);
        mediaView.Escape += CloseMedia; mediaView.Turn += TurnMedia;
        mediaView.FormClosing += (s, e) => { if (e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; CloseMedia(); } };
        mediaClock.Interval = 10; mediaClock.Tick += (s, e) => StepMedia();
        Activated += (s, e) => { if (mediaId != null) CloseMedia(); };   // 바깥(설치기 창)을 누르면 닫는다
        Move += (s, e) => PlaceMedia(0); Resize += (s, e) => PlaceMedia(0);
        FormClosed += (s, e) => { HideMedia(); mediaClock.Dispose(); mediaView.Dispose(); };
    }
    // 오른쪽 화면 가운데에, 16:9 그림이 꽉 차는 크기로 놓는다. 열릴 때 조금 아래에서 올라온다.
    void PlaceMedia(int drop) {
        if (mediaId == null || WindowState == FormWindowState.Minimized) return;
        var area = content.RectangleToScreen(content.ClientRectangle);
        int extra = mediaPanel.Padding.Vertical + Skin.S(36) + (mediaTurn.Visible || mediaPieces.Count > 1 ? Skin.S(40) : 0), side = mediaPanel.Padding.Horizontal;
        int w = Math.Min(Skin.S(1280), area.Width - Skin.S(40)), h = (w - side) * 9 / 16 + extra, most = area.Height - Skin.S(24);
        if (h > most) { h = most; w = Math.Max(Skin.S(360), Math.Min(w, (h - extra) * 16 / 9 + side)); }
        mediaView.Bounds = new Rectangle(area.X + (area.Width - w) / 2, area.Y + (area.Height - h) / 2 + drop, w, h);
    }
    void ShowMedia(Feature f) {
        if (Media.LinkText(f.Id) == "") return;
        if (mediaId == f.Id && !mediaClosing) return;
        bool open = mediaView.Visible;
        mediaId = f.Id; mediaTitle.Text = f.Label; mediaPieces = Media.Pieces(f.Id); mediaIndex = 0; mediaClosing = false;
        mediaTurn.Visible = mediaPieces.Count > 1;
        if (!open) { mediaView.Opacity = 0; mediaFade = 0; }
        PlaceMedia(open ? 0 : Skin.S(18));
        mediaMoving = true; ShowPiece();   // 여는 동안은 첫 장면 사진만. 영상 부품은 다 열린 뒤에 준비한다
        if (!open) { mediaView.Show(this); mediaView.Update(); }
        StartClock();
    }
    void CloseMedia() {
        if (mediaId == null || mediaClosing) return;
        mediaClosing = true; mediaMoving = true; StartClock();
    }
    void StartClock() {
        mediaFrom = mediaFade; mediaWatch.Restart();
        if (SystemInformation.UIEffectsEnabled) mediaClock.Start(); else { mediaFrom = mediaClosing ? 0 : 1; StepMedia(); }
    }
    // 시각으로 계산해서 느린 PC에서도 같은 시간에 끝난다. 창 하나의 투명도와 위치만 바꾸므로 목록은 다시 그려지지 않는다.
    void StepMedia() {
        double t = Math.Min(1, mediaWatch.Elapsed.TotalMilliseconds / (mediaClosing ? 130.0 : 190.0)), ease = 1 - Math.Pow(1 - t, 3), goal = mediaClosing ? 0 : 1;
        mediaFade = mediaFrom + (goal - mediaFrom) * ease; mediaFrames++;
        if (t >= 1 || mediaFade == goal) {
            mediaClock.Stop(); mediaFade = goal; mediaMoving = false;
            if (mediaClosing) { HideMedia(); return; }
            mediaView.Opacity = 1; PlaceMedia(0); StartVideo(); return;
        }
        mediaView.Opacity = mediaFade; PlaceMedia((int)Math.Round(Skin.S(18) * (1 - mediaFade)));
    }
    void TurnMedia(int step) {
        if (mediaPieces.Count == 0 || mediaClosing) return;
        mediaIndex = (mediaIndex + step + mediaPieces.Count) % mediaPieces.Count; ShowPiece();
        if (!mediaMoving) StartVideo();
    }
    void ShowPiece() { mediaCount.Text = (mediaIndex + 1) + " / " + mediaPieces.Count; ShowPhoto(mediaPieces[mediaIndex]); }
    void StartVideo() {
        if (mediaPieces.Count == 0) return;
        var id = mediaPieces[mediaIndex];
        if (Media.Video(id)) try { PlayVideo(id); } catch (Exception) { ShowPhoto(id); }
    }
    void ShowPhoto(string id) {
        ClearStage();
        using (var s = Skin.Resource("media." + id + ".jpg")) {
            if (s == null) {
                mediaStage.Controls.Add(new Label { Dock = DockStyle.Fill, Text = "이 PC에서는 영상을 재생할 수 없습니다.", ForeColor = Theme.HeaderMuted, Font = Theme.Ui(10f), TextAlign = ContentAlignment.MiddleCenter });
                return;
            }
            Image picture; using (var full = Image.FromStream(s)) picture = new Bitmap(full);
            var box = new PictureBox { Dock = DockStyle.Fill, SizeMode = PictureBoxSizeMode.Zoom, Image = picture };   // 눌러도 커지지 않는다 (사용자 2026-12-20 「그냥 처음 뜨는 창 그대로도 좋아」)
            box.Disposed += (o, e) => picture.Dispose();
            mediaStage.Controls.Add(box);
        }
    }
    // 소리 없이 되풀이한다. 재생 부품이 없는 PC에서는 사진으로 바꾼다.
    [MethodImpl(MethodImplOptions.NoInlining)]
    void PlayVideo(string id) {
        var dir = Path.Combine(Path.GetTempPath(), "AI_TacticsMod_" + Path.GetRandomFileName()); Directory.CreateDirectory(dir);
        mediaFile = Path.Combine(dir, "video.mp4");
        using (var s = Skin.Resource("media." + id + ".mp4")) using (var o = File.Create(mediaFile)) s.CopyTo(o);
        var player = new System.Windows.Controls.MediaElement {
            LoadedBehavior = System.Windows.Controls.MediaState.Manual, UnloadedBehavior = System.Windows.Controls.MediaState.Manual, IsMuted = true, Stretch = System.Windows.Media.Stretch.Uniform };
        player.MediaEnded += (s, e) => { player.Position = TimeSpan.Zero; player.Play(); };
        // 첫 장면이 준비될 때까지 사진을 앞에 둔다(검은 화면이 번쩍이지 않게).
        player.MediaOpened += (s, e) => { foreach (var c in mediaStage.Controls.OfType<PictureBox>().ToList()) { mediaStage.Controls.Remove(c); c.Dispose(); } };
        player.MediaFailed += (s, e) => BeginInvoke(new Action(() => { if (mediaPieces.Count > 0 && mediaPieces[mediaIndex] == id) ShowPhoto(id); }));
        var host = new System.Windows.Forms.Integration.ElementHost { Dock = DockStyle.Fill, BackColor = Theme.Header, Child = player };
        stopVideo = () => { player.Stop(); player.Close(); };
        mediaStage.Controls.Add(host); host.SendToBack();
        player.Source = new Uri(mediaFile); player.Play();
    }
    void ClearStage() {
        if (stopVideo != null) { try { stopVideo(); } catch { } stopVideo = null; }
        foreach (var c in mediaStage.Controls.Cast<Control>().ToList()) { mediaStage.Controls.Remove(c); c.Dispose(); }
        if (mediaFile != null) { try { Directory.Delete(Path.GetDirectoryName(mediaFile), true); } catch { } mediaFile = null; }
    }
    void HideMedia() { mediaClock.Stop(); mediaId = null; mediaClosing = mediaMoving = false; mediaFade = 0; mediaPieces = new List<string>(); if (mediaView.Visible) mediaView.Hide(); ClearStage(); }
}
}
