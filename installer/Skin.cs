// 설치기 화면 그림과 그리기 (사용자 2026-12-19 「낙양 느낌이 나는 스킨」, docs/INSTALLER_SKIN.md).
// 그림은 EXE 안의 자료(art.*)이고, 자료가 없는 빌드에서도 단색으로 그대로 동작한다.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

namespace AiTacticsInstaller {

static class Skin {
    static readonly float scale = ReadScale();
    static float ReadScale() { try { using (var g = Graphics.FromHwnd(IntPtr.Zero)) return Math.Max(1f, g.DpiX / 96f); } catch { return 1f; } }
    public static int S(int px) { return (int)Math.Round(px * scale); }
    // 왼쪽 선: 제목·상태·단추·왼쪽 목록의 글자가 모두 여기서 시작한다 (사용자 2026-12-19 「이거 줄맞춤 해주고」).
    public static int Edge { get { return S(24); } }
    // TextRenderer와 Label이 글자 앞에 두는 빈틈과 한글 글자 옆 여백. 그만큼 왼쪽에서 그려야 글자가 선에 맞는다(픽셀로 잰 값).
    public static int Lead(Font f) { return (int)Math.Round(f.SizeInPoints / 72f * 96f * scale * 0.33f); }
    public static Stream Resource(string name) { return Assembly.GetExecutingAssembly().GetManifestResourceStream(name); }
    static readonly Dictionary<string, Image> art = new Dictionary<string, Image>();
    public static Image Art(string name) {
        Image image;
        if (art.TryGetValue(name, out image)) return image;
        try { var s = Resource("art." + name); if (s != null) image = Image.FromStream(s); } catch { image = null; }   // 스트림은 그림과 함께 계속 열어 둔다
        return art[name] = image;
    }
    public static Icon AppIcon() { try { using (var s = Resource("art.app.ico")) return s == null ? null : new Icon(s); } catch { return null; } }
    // 흰 글자 그림을 원하는 색으로 칠한다. 그림이 없으면 글자로 쓴다.
    public static void DrawTitle(Graphics g, string name, string text, int x, int y, int height, Color color) {
        var image = Art(name);
        if (image == null) { using (var f = Theme.Ui(17f, FontStyle.Bold)) TextRenderer.DrawText(g, text, f, new Point(x, y), color); return; }
        var m = new ColorMatrix { Matrix00 = 0, Matrix11 = 0, Matrix22 = 0, Matrix40 = color.R / 255f, Matrix41 = color.G / 255f, Matrix42 = color.B / 255f };
        using (var a = new ImageAttributes()) {
            a.SetColorMatrix(m);
            var old = g.InterpolationMode; g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            g.DrawImage(image, new Rectangle(x, y, image.Width * height / image.Height, height), 0, 0, image.Width, image.Height, GraphicsUnit.Pixel, a);
            g.InterpolationMode = old;
        }
    }
}

// 머리 그림: 설치 전 = 불 꺼진 낙양, 설치됨 = 등불 켜진 낙양. 상태가 바뀌면 서서히 바뀐다.
sealed class CityHeader : Panel {
    float lit, target;
    Bitmap cache; float cacheLit = -1;
    readonly Timer timer = new Timer { Interval = 40 };
    public CityHeader() {
        DoubleBuffered = true; ResizeRedraw = true; BackColor = Theme.Header;
        timer.Tick += (s, e) => {
            lit = target > lit ? Math.Min(target, lit + 0.05f) : Math.Max(target, lit - 0.05f);
            if (lit == target) timer.Stop();
            Invalidate(true);
        };
    }
    public int TextTop { get { return Math.Max(0, (ClientSize.Height - Skin.S(164)) / 2); } }   // 머리가 높으면 글 묶음을 세로 가운데에 둔다
    public bool Lit { get { return target > 0.5f; } }
    public void SetInstalled(bool installed, bool animate) {
        float to = installed ? 1 : 0;
        if (to == target) return;
        target = to;
        if (animate && Visible) timer.Start(); else { timer.Stop(); lit = to; Invalidate(true); }
    }
    void Compose() {
        int w = Math.Max(1, ClientSize.Width), h = Math.Max(1, ClientSize.Height);
        bool sized = cache != null && cache.Width == w && cache.Height == h;
        if (sized && cacheLit == lit) return;
        if (!sized) { if (cache != null) cache.Dispose(); cache = new Bitmap(w, h, PixelFormat.Format32bppPArgb); }
        cacheLit = lit;
        using (var g = Graphics.FromImage(cache)) {
            g.Clear(Theme.Header);
            Image off = Skin.Art("city_off.jpg"), on = Skin.Art("city_on.jpg");
            if (off == null || on == null) return;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            float k = Math.Max((float)h / on.Height, w * 0.66f / on.Width);
            int dw = (int)Math.Ceiling(on.Width * k), dh = (int)Math.Ceiling(on.Height * k);
            var dst = new Rectangle(w - dw, (int)((h - dh) * 0.4f), dw, dh);
            if (lit < 1) g.DrawImage(off, dst);
            if (lit > 0) using (var a = new ImageAttributes()) {
                a.SetColorMatrix(new ColorMatrix { Matrix33 = lit });
                g.DrawImage(on, dst, 0, 0, on.Width, on.Height, GraphicsUnit.Pixel, a);
            }
            // 글자가 놓이는 왼쪽은 어둡게 이어 붙인다.
            int x0 = Math.Max(0, dst.X), x1 = Math.Max(x0 + 2, (int)(w * 0.66f));
            using (var brush = new LinearGradientBrush(new Rectangle(x0 - 1, 0, x1 - x0 + 2, h), Color.Black, Color.Black, 0f)) {
                brush.InterpolationColors = new ColorBlend {
                    Colors = new[] { Theme.Header, Color.FromArgb(225, Theme.Header), Color.FromArgb(120, Theme.Header), Color.FromArgb(0, Theme.Header) },
                    Positions = new[] { 0f, 0.35f, 0.7f, 1f }
                };
                g.FillRectangle(brush, x0, 0, x1 - x0, h);
            }
        }
    }
    protected override void OnPaintBackground(PaintEventArgs e) {
        Compose();
        e.Graphics.DrawImageUnscaled(cache, 0, 0);
        Skin.DrawTitle(e.Graphics, "title.png", "AI 모드 설치 관리자", Skin.Edge - Skin.S(1), Skin.S(14) + TextTop, Skin.S(38), Theme.HeaderText);
    }
    protected override void Dispose(bool disposing) { if (disposing) { timer.Dispose(); if (cache != null) cache.Dispose(); } base.Dispose(disposing); }
}

// 왼쪽 세로 목록의 한 줄. Text는 「이름  켠 수/전체  ●바뀐 수」(두 칸 띄움)이고 개수는 오른쪽에 그린다.
sealed class NavButton : RadioButton {
    bool hover;
    public NavButton() {
        Appearance = Appearance.Button; AutoSize = false; Cursor = Cursors.Hand; Margin = new Padding(0);
        SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
        Font = Theme.Ui(10f);
    }
    protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
    protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }
    protected override void OnPaint(PaintEventArgs e) {
        var g = e.Graphics; var r = ClientRectangle;
        using (var b = new SolidBrush(Checked ? Theme.Page : hover ? Theme.HeaderHover : Theme.Header)) g.FillRectangle(b, r);
        if (Checked) using (var b = new SolidBrush(Theme.Accent)) g.FillRectangle(b, 0, 0, Skin.S(4), r.Height);
        var parts = Text.Split(new[] { "  " }, StringSplitOptions.RemoveEmptyEntries);
        var flags = TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix;
        int right = r.Width - Skin.S(8), textLeft = Skin.Edge - Skin.Lead(Font);
        for (int i = parts.Length - 1; i > 0; --i) {
            bool change = parts[i].StartsWith("●");
            int w = TextRenderer.MeasureText(g, parts[i], Font, Size.Empty, flags).Width;
            TextRenderer.DrawText(g, parts[i], Font, new Rectangle(right - w, 0, w, r.Height), change ? (Checked ? Theme.ChangedText : Theme.Lantern) : Checked ? Theme.Muted : Theme.HeaderMuted, flags);
            right -= w;
        }
        TextRenderer.DrawText(g, parts.Length > 0 ? parts[0] : "", Font, new Rectangle(textLeft, 0, Math.Max(10, right - textLeft), r.Height),
            Checked ? Theme.Text : Theme.HeaderText, flags | TextFormatFlags.EndEllipsis);
        if (Focused && ShowFocusCues) ControlPaint.DrawFocusRectangle(g, Rectangle.Inflate(r, -3, -3));
    }
}

// 주칠 네모에 흰 표시.
sealed class LacquerCheck : CheckBox {
    static int Side { get { return Skin.S(17); } }
    public LacquerCheck() { SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.SupportsTransparentBackColor, true); }
    public override Size GetPreferredSize(Size proposed) {
        var t = TextRenderer.MeasureText(Text, Font, Size.Empty, TextFormatFlags.SingleLine | TextFormatFlags.NoPrefix);
        return new Size(Side + Skin.S(7) + t.Width, Math.Max(Side + 4, t.Height + 2));
    }
    protected override void OnPaint(PaintEventArgs e) {
        OnPaintBackground(e);
        var g = e.Graphics; int s = Side, y = (Height - s) / 2;
        Color fill = !Enabled ? Theme.Border : Checked ? Theme.Accent : Theme.Card;
        using (var b = new SolidBrush(fill)) g.FillRectangle(b, 0, y, s, s);
        using (var p = new Pen(Checked && Enabled ? Theme.AccentDark : Theme.Tile)) g.DrawRectangle(p, 0, y, s - 1, s - 1);
        if (Checked) {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var p = new Pen(Color.White, Math.Max(2f, s / 8f)) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round })
                g.DrawLines(p, new[] { new PointF(s * 0.23f, y + s * 0.52f), new PointF(s * 0.43f, y + s * 0.72f), new PointF(s * 0.78f, y + s * 0.28f) });
            g.SmoothingMode = SmoothingMode.Default;
        }
        var area = new Rectangle(s + Skin.S(5), 0, Width - s - Skin.S(5), Height);
        TextRenderer.DrawText(g, Text, Font, area, ForeColor, TextFormatFlags.SingleLine | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix);
        if (Focused && ShowFocusCues) ControlPaint.DrawFocusRectangle(g, area);
    }
}

// 그림을 칸에 꽉 차게(넘치는 쪽은 자름, 아래쪽을 남김) 보인다.
sealed class CoverPicture : Control {
    public Image Picture; public float FocusX = 0.5f;
    public CoverPicture() { SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true); BackColor = Theme.Header; }
    protected override void OnPaint(PaintEventArgs e) {
        e.Graphics.Clear(BackColor);
        if (Picture == null || Width < 2 || Height < 2) return;
        float k = Math.Max((float)Width / Picture.Width, (float)Height / Picture.Height);
        float w = Picture.Width * k, h = Picture.Height * k;
        e.Graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
        e.Graphics.DrawImage(Picture, (Width - w) * FocusX, Height - h, w, h);
    }
}
}
