// Koop-Launcher im Stil des Hauptmenues. CoopLauncher.ps1 uebersetzt diese Datei beim Start (C# 5, .NET 4).
// Hintergruende, Abe, Tuer und Anzeigeschrift kommen zur Laufzeit aus s1.lvl im Spielordner; mitgeliefert wird davon nichts.
// Alle Masse gelten fuer ein Bild von 1280 x 960 und werden auf die Fenstergroesse umgerechnet.
using System;

using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Drawing.Text;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace CoopLauncher
{
    // ---------------------------------------------------------------- Spieldateien
    public class Sprite
    {
        public Bitmap Image;
        public int X, Y; // Versatz zum Ankerpunkt, schon in 1280 x 960
    }

    public class GameArt
    {
        readonly string mFile;
        readonly Dictionary<string, long[]> mEntries = new Dictionary<string, long[]>();

        public GameArt(string lvl)
        {
            mFile = lvl;
            using (var f = File.OpenRead(lvl))
            using (var r = new BinaryReader(f))
            {
                f.Position = 16;
                int count = r.ReadInt32();
                if (count < 1 || count > 4096) { throw new InvalidDataException("s1.lvl"); }
                f.Position = 32;
                for (int i = 0; i < count; i++)
                {
                    string name = Encoding.ASCII.GetString(r.ReadBytes(12)).TrimEnd('\0');
                    long start = r.ReadUInt32();
                    r.ReadUInt32();
                    mEntries[name] = new long[] { start * 2048, r.ReadUInt32() };
                }
            }
        }

        byte[] Read(string name)
        {
            long[] e = mEntries[name];
            using (var f = File.OpenRead(mFile))
            {
                f.Position = e[0];
                var data = new byte[e[1]];
                int got = 0;
                while (got < data.Length)
                {
                    int n = f.Read(data, got, data.Length - got);
                    if (n <= 0) { throw new EndOfStreamException(name); }
                    got += n;
                }
                return data;
            }
        }

        static IEnumerable<byte[]> Chunks(byte[] file, string type)
        {
            int pos = 0;
            while (pos + 16 <= file.Length)
            {
                int size = BitConverter.ToInt32(file, pos);
                if (size < 16 || pos + size > file.Length) { yield break; }
                if (Encoding.ASCII.GetString(file, pos + 8, 4) == type)
                {
                    var b = new byte[size - 16];
                    Buffer.BlockCopy(file, pos + 16, b, 0, b.Length);
                    yield return b;
                }
                pos += size;
            }
        }

        // Kamerabild: 40 Streifen zu 16 x 240 Punkten, RGB565. Ergebnis: [y * 640 + x] * 3
        float[] Camera(string name)
        {
            foreach (var b in Chunks(Read(name), "Bits"))
            {
                var p = new float[640 * 240 * 3];
                int pos = 0;
                for (int x = 0; x < 640; x += 16)
                {
                    int size = BitConverter.ToUInt16(b, pos);
                    pos += 2;
                    for (int i = 0; i < 16 * 240; i++)
                    {
                        int c = BitConverter.ToUInt16(b, pos + i * 2);
                        int o = ((i / 16) * 640 + x + i % 16) * 3;
                        p[o] = (c >> 11) << 3;
                        p[o + 1] = ((c >> 5) & 63) << 2;
                        p[o + 2] = (c & 31) << 3;
                    }
                    pos += size;
                }
                return p;
            }
            throw new InvalidDataException(name);
        }

        // Entfernt die eingemalten Beschriftungen. texts: darin nur die dunklen Buchstaben, areas: die ganze Flaeche.
        static void Clean(float[] p, Rectangle[] texts, Rectangle[] areas)
        {
            const int W = 640, H = 240;
            var hole = new bool[W * H];
            foreach (var t in texts)
            {
                int x0 = t.Left / 2, x1 = t.Right / 2, y0 = t.Top / 4, y1 = t.Bottom / 4;
                var lum = new List<float>();
                for (int y = y0; y < y1; y++) { for (int x = x0; x < x1; x++) { lum.Add(Luma(p, y * W + x)); } }
                lum.Sort();
                float limit = lum[lum.Count * 6 / 10] * 0.72f;
                for (int y = y0; y < y1; y++)
                {
                    for (int x = x0; x < x1; x++)
                    {
                        if (Luma(p, y * W + x) >= limit) { continue; }
                        for (int dy = -1; dy <= 1; dy++) { for (int dx = -3; dx <= 3; dx++) { hole[(y + dy) * W + x + dx] = true; } }
                    }
                }
            }
            foreach (var a in areas)
            {
                for (int y = a.Top / 4; y < a.Bottom / 4; y++) { for (int x = a.Left / 2; x < a.Right / 2; x++) { hole[y * W + x] = true; } }
            }

            // von aussen nach innen fuellen, danach glaetten
            var list = new List<int>();
            for (int i = 0; i < hole.Length; i++) { if (hole[i]) { list.Add(i); } }
            var open = (bool[])hole.Clone();
            int[] next = { -1, 1, -W, W };
            var rest = new List<int>(list);
            while (rest.Count > 0)
            {
                var done = new List<int>();
                var later = new List<int>();
                foreach (int i in rest)
                {
                    float r = 0, g = 0, b = 0;
                    int n = 0;
                    foreach (int d in next)
                    {
                        int j = i + d;
                        if (j < 0 || j >= hole.Length || open[j]) { continue; }
                        r += p[j * 3]; g += p[j * 3 + 1]; b += p[j * 3 + 2]; n++;
                    }
                    if (n == 0) { later.Add(i); continue; }
                    p[i * 3] = r / n; p[i * 3 + 1] = g / n; p[i * 3 + 2] = b / n;
                    done.Add(i);
                }
                if (done.Count == 0) { break; }
                foreach (int i in done) { open[i] = false; }
                rest = later;
            }
            for (int pass = 0; pass < 150; pass++)
            {
                foreach (int i in list)
                {
                    if (i < W || i >= W * (H - 1)) { continue; }
                    for (int c = 0; c < 3; c++) { p[i * 3 + c] = (p[(i - 1) * 3 + c] + p[(i + 1) * 3 + c] + p[(i - W) * 3 + c] + p[(i + W) * 3 + c]) / 4; }
                }
            }
            // etwas Koernung, sonst wirkt die Stelle glatt poliert
            var rnd = new Random(5);
            foreach (int i in list)
            {
                float k = 1 + (float)(rnd.NextDouble() + rnd.NextDouble() - 1) * 0.22f;
                for (int c = 0; c < 3; c++) { p[i * 3 + c] = Math.Min(255, p[i * 3 + c] * k); }
            }
        }

        static float Luma(float[] p, int i) { return p[i * 3] * 0.3f + p[i * 3 + 1] * 0.59f + p[i * 3 + 2] * 0.11f; }

        public Bitmap Background(string name, Rectangle[] texts, Rectangle[] areas)
        {
            float[] p = Camera(name);
            Clean(p, texts, areas);
            var raw = new byte[640 * 240 * 4];
            for (int i = 0; i < 640 * 240; i++)
            {
                raw[i * 4] = (byte)p[i * 3 + 2]; raw[i * 4 + 1] = (byte)p[i * 3 + 1]; raw[i * 4 + 2] = (byte)p[i * 3]; raw[i * 4 + 3] = 255;
            }
            return ToBitmap(raw, 640, 240);
        }

        static Bitmap ToBitmap(byte[] bgra, int w, int h)
        {
            var bmp = new Bitmap(w, h, PixelFormat.Format32bppArgb);
            var d = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            for (int y = 0; y < h; y++) { Marshal.Copy(bgra, y * w * 4, d.Scan0 + y * d.Stride, w * 4); }
            bmp.UnlockBits(d);
            return bmp;
        }

        // Formate wie in AliveLibAO/Animation.cpp und AliveLibCommon/CompressionType_*.cpp
        public Sprite[] Animation(string file, int table)
        {
            foreach (var res in Chunks(Read(file), "Anim"))
            {
                if (table + 8 > res.Length) { continue; }
                int count = BitConverter.ToInt16(res, table + 2);
                if (count <= 0 || count >= 200) { continue; }
                var frames = new Sprite[count];
                for (int i = 0; i < count; i++) { frames[i] = Frame(res, BitConverter.ToInt32(res, table + 8 + 4 * i)); }
                return frames;
            }
            throw new InvalidDataException(file);
        }

        static Sprite Frame(byte[] res, int info)
        {
            int head = BitConverter.ToInt32(res, info);
            int offX = BitConverter.ToInt16(res, info + 8), offY = BitConverter.ToInt16(res, info + 10);
            int clut = BitConverter.ToInt32(res, head);
            int w = res[head + 4], h = res[head + 5], depth = res[head + 6], kind = res[head + 7];
            int stride = (w * depth + 31) / 32 * 4;
            byte[] px;
            if (kind == 0) { px = new byte[stride * h]; Buffer.BlockCopy(res, head + 8, px, 0, px.Length); }
            else if (kind == 3) { px = Unpack3(res, head + 12, BitConverter.ToInt32(res, head + 8), stride * h); }
            else if (kind == 4 || kind == 5) { px = Unpack45(res, head + 8); }
            else { throw new InvalidDataException("Kompression " + kind); }
            var o = new byte[w * h * 4];
            for (int y = 0; y < h; y++)
            {
                for (int x = 0; x < w; x++)
                {
                    int v = depth == 8 ? px[y * stride + x] : (px[y * stride + x / 2] >> (4 * (x % 2))) & 15;
                    int c = BitConverter.ToUInt16(res, clut + 4 + 2 * v);
                    if (c == 0) { continue; }
                    int k = (y * w + x) * 4;
                    o[k + 2] = Five(c); o[k + 1] = Five(c >> 5); o[k] = Five(c >> 10); o[k + 3] = 255;
                }
            }
            return new Sprite { Image = ToBitmap(o, w, h), X = offX * 2, Y = offY * 4 };
        }

        static byte Five(int c) { c &= 31; return (byte)((c << 3) | (c >> 2)); }

        static byte[] Unpack45(byte[] d, int pos)
        {
            var o = new byte[BitConverter.ToInt32(d, pos)];
            pos += 4;
            int n = 0;
            while (n < o.Length)
            {
                int code = d[pos++];
                if ((code & 0x80) != 0)
                {
                    int count = ((code & 0x7C) >> 2) + 3, back = ((code & 3) << 8) + d[pos++] + 1;
                    for (int i = 0; i < count && n < o.Length; i++, n++) { o[n] = o[n - back]; }
                }
                else { for (int i = 0; i <= code && n < o.Length; i++) { o[n++] = d[pos++]; } }
            }
            return o;
        }

        static byte[] Unpack3(byte[] d, int pos, int total, int size)
        {
            int packed = total & ~3;
            var t = new byte[total];
            for (int i = 0; i < packed; i++)
            {
                int bit = i * 6, at = pos + bit / 8;
                int two = d[at] | (at + 1 < d.Length ? d[at + 1] << 8 : 0);
                t[i] = (byte)((two >> (bit % 8)) & 63);
            }
            for (int i = packed; i < total; i++) { t[i] = (byte)(d[pos + packed * 6 / 8 + i - packed] & 63); }
            var o = new byte[size];
            int n = 0;
            for (int i = 0; i < total;)
            {
                int code = t[i++];
                if ((code & 0x20) != 0) { for (int k = 0; k <= (code & 31) && i < total && n < size; k++) { o[n++] = t[i++]; } }
                else { n += code + 1; }
            }
            return o;
        }

        // Anzeigeschrift: 15 x 14 Raster, 8 Zeichen je Zeile
        public Bitmap LcdFont(Color color)
        {
            foreach (var b in Chunks(Read("LCDFONT.FNT"), "Font"))
            {
                int w = BitConverter.ToInt16(b, 0), h = BitConverter.ToInt16(b, 2);
                var o = new byte[w * h * 4];
                for (int i = 0; i < w * h; i++)
                {
                    if (((b[40 + i / 2] >> (4 * (i % 2))) & 15) == 0) { continue; }
                    o[i * 4] = color.B; o[i * 4 + 1] = color.G; o[i * 4 + 2] = color.R; o[i * 4 + 3] = 255;
                }
                return ToBitmap(o, w, h);
            }
            throw new InvalidDataException("LCDFONT.FNT");
        }
    }

    // ---------------------------------------------------------------- Einstellungen
    public class Settings
    {
        public string Dir = "", Port = "7777", Ip = "", Code = "", Lang = "en";
        public bool Leash, Abilities = true;
        readonly string mFile;

        public Settings(string file, string dir)
        {
            mFile = file;
            Dir = dir;
            try
            {
                var j = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(file, Encoding.UTF8));
                Dir = Text(j, "dir", Dir); Port = Text(j, "port", Port); Ip = Text(j, "ip", Ip); Code = Text(j, "code", Code);
                Lang = Text(j, "lang", Lang) == "de" ? "de" : "en";
                Leash = Text(j, "leash", "False") == "True";
                Abilities = Text(j, "abilities", "True") == "True";
            }
            catch (Exception) { } // fehlt oder kaputt: Standardwerte
        }

        static string Text(Dictionary<string, object> j, string key, string old)
        {
            object v;
            return j != null && j.TryGetValue(key, out v) && v != null ? v.ToString() : old;
        }

        public void Save()
        {
            try
            {
                var j = new Dictionary<string, object> { { "dir", Dir }, { "port", Port }, { "ip", Ip }, { "code", Code }, { "lang", Lang }, { "leash", Leash }, { "abilities", Abilities } };
                File.WriteAllText(mFile, new JavaScriptSerializer().Serialize(j), new UTF8Encoding(false));
            }
            catch (Exception) { }
        }
    }

    // ---------------------------------------------------------------- Sprache
    // Im Code stehen die englischen Texte; uebersetzt wird erst beim Zeichnen, deshalb wirkt ein Wechsel sofort.
    static class German
    {
        public static readonly Dictionary<string, string> Texts = new Dictionary<string, string>
        {
            { "HOST", "HOSTEN" },
            { "JOIN", "BEITRETEN" },
            { "SELF-TEST", "SELBSTTEST" },
            { "OPTIONS", "OPTIONEN" },
            { "QUIT", "ENDE" },
            { "START", "STARTEN" },
            { "BACK", "ZURÜCK" },
            { "SAVE", "SICHERN" },
            { "Port, forward it on your router (UDP)", "Port, am Router weiterleiten (UDP)" },
            { "Screen", "Bildschirm" },
            { "separate", "getrennt" },
            { "shared", "gemeinsam" },
            { "Abilities", "Fähigkeiten" },
            { "on", "an" },
            { "off", "aus" },
            { "Session code", "Sitzungscode" },
            { "copy", "kopieren" },
            { "Host's IP", "IP des Hosts" },
            { "Game folder (with relive.exe)", "Spielordner (mit relive.exe)" },
            { "Game folder", "Spielordner" },
            { "browse", "suchen" },
            { "Folder with relive.exe", "Ordner mit relive.exe" },
            { "Ready.", "Bereit." },
            { "Please choose the game folder in Options.", "Bitte unter Optionen den Spielordner wählen." },
            { "The host gives you the IP and code.", "IP und Code bekommst du vom Host." },
            { "relive.exe not found. Choose the game folder in Options.", "relive.exe fehlt. Spielordner unter Optionen wählen." },
            { "The game is already running. Close it first.", "Das Spiel läuft schon. Bitte erst beenden." },
            { "The port must be 1 to 65535.", "Der Port muss 1 bis 65535 sein." },
            { "Game is starting, waiting for the code ...", "Spiel startet, warte auf den Code ..." },
            { "Enter the host's IP.", "Trag die IP des Hosts ein." },
            { "The code has 8 characters (letters and digits).", "Der Code hat 8 Zeichen (Buchstaben und Ziffern)." },
            { "Game started, connecting ...", "Spiel gestartet, verbinde ..." },
            { "SDL3.dll is missing in the game folder.", "SDL3.dll fehlt im Spielordner." },
            { "Host is starting, the guest follows ...", "Host startet, dann folgt der Gast ..." },
            { "Game closed.", "Spiel beendet." },
            { "No code from the game yet. Is it running properly?", "Noch kein Code vom Spiel. Läuft es richtig?" },
            { "Copy the code and send it to your partner.", "Code kopieren und deinem Mitspieler schicken." },
            { "Two windows, you control both.", "Zwei Fenster, du steuerst beide." },
            { "Start first, then you get a code.", "Erst starten, dann gibt es einen Code." },
            { "Code copied.", "Code kopiert." },
            { "Copying failed, please try again.", "Kopieren ging nicht, bitte nochmal." },
            { "There is no relive.exe in this folder.", "In diesem Ordner liegt keine relive.exe." },
            { "s1.lvl is missing: is this the Abe's Oddysee folder?", "s1.lvl fehlt: Ist das der Ordner von Abe's Oddysee?" },
            { "Start failed:", "Start fehlgeschlagen:" },
            { "Language", "Sprache" },
            { "Oddworld Co-op", "Oddworld Koop" }
        };
    }

    // ---------------------------------------------------------------- Oberflaeche
    enum Kind { Stone, Field, Lcd, Choice }

    class Item
    {
        public Kind Kind;
        public RectangleF Area;    // anklickbar
        public string Text = "";
        public float TextX, TextY, Size = 64;
        public bool Right;         // Text endet bei TextX
        public PointF Button;      // Mitte des Knopfs im Hintergrundbild
        public float Ring = 94;
        public TextBox Box;        // echtes Textfeld ausserhalb des Fensters: Tippen, Einfuegen, Markieren kommen von Windows
        public Func<bool> On;
        public Action Do;
        public string Face;        // Abes Reaktion beim Zeigen
    }

    class Label
    {
        public string Text;
        public float X, Y, Size;
    }

    public class MainForm : Form
    {
        [DllImport("user32.dll")] static extern bool SetProcessDPIAware();

        static readonly Color Ink = Color.FromArgb(12, 5, 2), Edge = Color.FromArgb(107, 226, 158, 96), Light = Color.FromArgb(240, 196, 144), Bright = Color.FromArgb(255, 217, 163);
        static readonly Color LcdColor = Color.FromArgb(69, 214, 74);
        static readonly string[] Pages = { "menu", "host", "join", "options" };

        readonly Settings mSet;
        readonly PrivateFontCollection mFonts = new PrivateFontCollection();
        readonly FontFamily mFamily;
        readonly float mScale;
        readonly Timer mTick = new Timer { Interval = 50 }, mLog = new Timer { Interval = 500 };
        readonly Dictionary<string, List<Item>> mItems = new Dictionary<string, List<Item>>();
        readonly Dictionary<string, List<Label>> mLabels = new Dictionary<string, List<Label>>();
        readonly Dictionary<string, Sprite[]> mAnims = new Dictionary<string, Sprite[]>();

        GameArt mArt;
        string mArtDir;
        Bitmap mWheel, mGate, mLcd;
        string mPage = "menu", mStatus = "Ready.", mCode = "";
        int mFocus = -1, mHover = -1;
        bool mKeyboard;            // Leuchtring erst zeigen, wenn mit Tasten bedient wird (oder die Maus darauf zeigt)

        string mFace = "hello";
        int mFrame;
        int mDoor = 99, mDoorStep; // 99 = offen
        Action mAfterDoor;
        readonly Random mRandom = new Random();

        Process mHost;
        string mLogFile, mGuestDir;
        long mLogStart;
        int mPort;
        DateTime mLogSince;

        public static void Run(string folder)
        {
            SetProcessDPIAware();
            Application.EnableVisualStyles();
            using (var form = new MainForm(folder)) { form.ShowDialog(); }
        }

        public MainForm(string folder)
        {
            mSet = new Settings(Path.Combine(folder, "CoopLauncher.settings.json"), folder);
            string font = Path.Combine(Path.Combine(folder, "launcher"), "Pompiere-Regular.ttf");
            if (File.Exists(font)) { mFonts.AddFontFile(font); }
            mFamily = mFonts.Families.Length > 0 ? mFonts.Families[0] : new FontFamily("Trebuchet MS");

            Rectangle desk = Screen.PrimaryScreen.WorkingArea;
            float dpi;
            using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) { dpi = g.DpiX / 96; }
            // 640 x 480 wie das Spiel, bei vergroesserter Windows-Anzeige entsprechend mehr
            mScale = Math.Min(0.5f * dpi, Math.Min(desk.Height * 0.9f / 960, desk.Width * 0.9f / 1280));
            Text = L("Oddworld Co-op");
            BackColor = Color.Black;
            AutoScaleMode = AutoScaleMode.None;
            ClientSize = new Size((int)(1280 * mScale), (int)(960 * mScale));
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);

            BuildPages();
            LoadArt();
            mTick.Tick += delegate { Animate(); };
            mLog.Tick += delegate { WatchLog(); };
            mTick.Start();
        }

        string L(string text)
        {
            string german;
            return mSet.Lang == "de" && German.Texts.TryGetValue(text, out german) ? german : text;
        }

        void SetLanguage(string lang)
        {
            mSet.Lang = lang;
            Text = L("Oddworld Co-op");
            mSet.Save();
            Invalidate();
        }

        // ---- Aufbau der Seiten
        void BuildPages()
        {
            foreach (string p in Pages) { mItems[p] = new List<Item>(); mLabels[p] = new List<Label>(); }

            var m = mItems["menu"];
            m.Add(MenuItem("HOST", 122, false, "hello", delegate { Open("host"); }));
            m.Add(MenuItem("JOIN", 210, false, "follow", delegate { Open("join"); }));
            m.Add(MenuItem("SELF-TEST", 296, false, "laugh", delegate { SelfTest(); }));
            m.Add(MenuItem("OPTIONS", 727, true, "ok", delegate { Open("options"); }));
            m.Add(MenuItem("QUIT", 829, true, "bye", delegate { Close(); }));

            TextBox port = Box("Port", 5, delegate(string t) { mSet.Port = t; }, mSet.Port);
            Text2("host", "Port, forward it on your router (UDP)", 254);
            Field("host", Kind.Field, port, 812, 254, 140);
            Text2("host", "Screen", 344);
            Choice("host", 560, 344, 134, "separate", delegate { return !mSet.Leash; }, delegate { mSet.Leash = false; });
            Choice("host", 712, 344, 158, "shared", delegate { return mSet.Leash; }, delegate { mSet.Leash = true; });
            Text2("host", "Abilities", 428);
            Choice("host", 560, 428, 68, "on", delegate { return mSet.Abilities; }, delegate { mSet.Abilities = true; });
            Choice("host", 646, 428, 76, "off", delegate { return !mSet.Abilities; }, delegate { mSet.Abilities = false; });
            Text2("host", "Session code", 541);
            Choice("host", 866, 544, 132, "copy", null, delegate { CopyCode(); });
            BottomButtons("host", "START", delegate { StartHost(); });

            Text2("join", "Host's IP", 282);
            Field("join", Kind.Field, Box("Host's IP", 253, delegate(string t) { mSet.Ip = t; }, mSet.Ip), 560, 282, 330);
            Text2("join", "Port", 376);
            Field("join", Kind.Field, port, 560, 376, 140);
            Text2("join", "Session code", 470);
            TextBox code = Box("Session code", 8, delegate(string t) { mSet.Code = t; }, mSet.Code);
            code.CharacterCasing = CharacterCasing.Upper;
            Field("join", Kind.Lcd, code, 560, 470, 290);
            Text2("join", "Screen", 566);
            Choice("join", 560, 566, 134, "separate", delegate { return !mSet.Leash; }, delegate { mSet.Leash = false; });
            Choice("join", 712, 566, 158, "shared", delegate { return mSet.Leash; }, delegate { mSet.Leash = true; });
            BottomButtons("join", "START", delegate { StartJoin(); });

            Text2("options", "Game folder (with relive.exe)", 280);
            TextBox dir = Box("Game folder", 0, delegate(string t) { mSet.Dir = t; }, mSet.Dir);
            Field("options", Kind.Field, dir, 330, 354, 480);
            Choice("options", 826, 356, 104, "browse", null, delegate
            {
                using (var d = new FolderBrowserDialog { SelectedPath = mSet.Dir, Description = L("Folder with relive.exe") })
                {
                    if (d.ShowDialog(this) == DialogResult.OK) { dir.Text = d.SelectedPath; }
                }
            });
            Text2("options", "Language", 484);
            Choice("options", 560, 484, 124, "English", delegate { return mSet.Lang == "en"; }, delegate { SetLanguage("en"); });
            Choice("options", 702, 484, 130, "Deutsch", delegate { return mSet.Lang == "de"; }, delegate { SetLanguage("de"); });
            BottomButtons("options", "SAVE", delegate { SaveOptions(); });
        }

        static Item MenuItem(string text, float y, bool right, string face, Action act)
        {
            return new Item
            {
                Kind = Kind.Stone, Text = text, Face = face, Do = act, Right = right, Button = new PointF(right ? 1165 : 115, y),
                Area = right ? new RectangleF(925, y - 44, 290, 88) : new RectangleF(70, y - 44, 350, 88),
                TextX = right ? 1116 : 152, TextY = y, Size = right ? 54 : 66
            };
        }

        void BottomButtons(string page, string text, Action act)
        {
            mItems[page].Add(new Item { Kind = Kind.Stone, Text = text, Do = act, Button = new PointF(219, 828), Ring = 108, Area = new RectangleF(165, 775, 290, 105), TextX = 274, TextY = 826, Size = 60 });
            mItems[page].Add(new Item { Kind = Kind.Stone, Text = "BACK", Do = delegate { Back(); }, Button = new PointF(1017, 832), Ring = 108, Area = new RectangleF(963, 779, 280, 105), TextX = 1072, TextY = 830, Size = 60 });
        }

        void Text2(string page, string text, float y) { mLabels[page].Add(new Label { Text = text, X = 330, Y = y + 31, Size = 44 }); }

        void Field(string page, Kind kind, TextBox box, float x, float y, float w)
        {
            var item = new Item { Kind = kind, Box = box, Area = new RectangleF(x, y, w, 62), Size = 44 };
            item.Do = delegate { };
            mItems[page].Add(item);
        }

        void Choice(string page, float x, float y, float w, string text, Func<bool> on, Action act)
        {
            mItems[page].Add(new Item { Kind = Kind.Choice, Area = new RectangleF(x, y, w, 58), Text = text, On = on, Do = act, Size = 40 });
        }

        TextBox Box(string name, int max, Action<string> store, string text)
        {
            var b = new TextBox { AccessibleName = name, Text = text, Location = new Point(-3000, 0), Width = 400, TabStop = false };
            if (max > 0) { b.MaxLength = max; }
            b.TextChanged += delegate { store(b.Text.Trim()); Invalidate(); };
            b.KeyUp += delegate { Invalidate(); };
            Controls.Add(b);
            return b;
        }

        // ---- Bilder
        void LoadArt()
        {
            string lvl = Path.Combine(mSet.Dir, "s1.lvl");
            if (mArtDir == mSet.Dir && mArt != null) { return; }
            mArtDir = mSet.Dir;
            mArt = null; mWheel = mGate = mLcd = null; mAnims.Clear();
            try
            {
                if (!File.Exists(lvl)) { throw new FileNotFoundException(lvl); }
                mArt = new GameArt(lvl);
                mWheel = Scaled(mArt.Background("S1P01C01.CAM",
                    new[] { new Rectangle(152, 84, 278, 76), new Rectangle(152, 174, 278, 74), new Rectangle(152, 258, 216, 72), new Rectangle(980, 695, 142, 70), new Rectangle(908, 796, 214, 70) },
                    new[] { new Rectangle(458, 784, 292, 100) }));
                mGate = Scaled(mArt.Background("S1P01C06.CAM",
                    new[] { new Rectangle(268, 785, 176, 78), new Rectangle(1066, 795, 130, 76) },
                    new[] { new Rectangle(570, 80, 136, 128), new Rectangle(572, 732, 132, 140) }));
                mLcd = mArt.LcdFont(LcdColor);
                foreach (string a in new[] { "idle", "door", "ring" }) { Anim(a); }
            }
            catch (Exception)
            {
                mArt = null; mWheel = mGate = mLcd = null; mAnims.Clear();
                mStatus = "Please choose the game folder in Options.";
            }
            try { Icon = Icon.ExtractAssociatedIcon(Path.Combine(mSet.Dir, "relive.exe")); } catch (Exception) { }
            Invalidate();
        }

        Bitmap Scaled(Bitmap b)
        {
            var o = new Bitmap(ClientSize.Width, ClientSize.Height, PixelFormat.Format32bppPArgb);
            using (var g = Graphics.FromImage(o))
            using (var a = new ImageAttributes())
            {
                a.SetWrapMode(WrapMode.TileFlipXY);
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                g.DrawImage(b, new Rectangle(0, 0, o.Width, o.Height), 0, 0, b.Width, b.Height, GraphicsUnit.Pixel, a);
            }
            b.Dispose();
            return o;
        }

        Sprite[] Anim(string name)
        {
            Sprite[] s;
            if (mAnims.TryGetValue(name, out s)) { return s; }
            try
            {
                switch (name)
                {
                    case "hello": s = mArt.Animation("STARTANM.BND", 201320); break;
                    case "idle": s = mArt.Animation("STARTANM.BND", 201508); break;
                    case "blink": s = mArt.Animation("STARTANM.BND", 201384); break;
                    case "ok": s = mArt.Animation("STARTANM.BND", 201632); break;
                    case "follow": s = mArt.Animation("ABESPEAK.BAN", 2115300); break;
                    case "wait": s = mArt.Animation("ABESPEAK.BAN", 2115912); break;
                    case "anger": s = mArt.Animation("ABESPEAK.BAN", 2115180); break;
                    case "chant": s = mArt.Animation("ABESPEAK.BAN", 2115472); break;
                    case "bye": s = mArt.Animation("ABESPEAK.BAN", 2115120); break;
                    case "laugh": s = mArt.Animation("ABESPEAK.BAN", 2115576); break;
                    case "door": s = mArt.Animation("DOOR.BAN", 41420); break;
                    case "ring": s = mArt.Animation("HIGHLITE.BAN", 6152); break;
                }
            }
            catch (Exception) { s = null; } // andere Spielfassung: dann eben ohne diese Bewegung
            mAnims[name] = s;
            return s;
        }

        // ---- Bewegung
        void Animate()
        {
            if (mArt == null || mPage != "menu") { return; }
            Sprite[] a = Anim(mFace);
            if (++mFrame >= (a == null ? 0 : a.Length))
            {
                bool waiting = mFace == "chant" && mCode != "" && mLog.Enabled;
                mFrame = waiting ? 4 : 0;
                if (!waiting) { mFace = mRandom.Next(3) == 0 ? "blink" : "idle"; }
            }
            if (mDoorStep != 0)
            {
                Sprite[] d = Anim("door");
                mDoor += mDoorStep;
                if (d == null || mDoor < 0 || mDoor >= d.Length)
                {
                    mDoor = mDoorStep < 0 ? 0 : 99;
                    mDoorStep = 0;
                    Action f = mAfterDoor;
                    mAfterDoor = null;
                    if (f != null) { f(); return; }
                }
            }
            Invalidate(Px(new RectangleF(500, 368, 280, 280)));
        }

        void Play(string face) { mFace = face; mFrame = 0; }

        void Say(string text, string face)
        {
            mStatus = text;
            if (face != null) { Play(face); }
            Invalidate();
        }

        void Open(string page)
        {
            if (mDoorStep != 0) { return; }
            if (mArt == null || !SystemInformation.UIEffectsEnabled || Anim("door") == null) { ShowPage(page); return; }
            mDoor = Anim("door").Length;
            mDoorStep = -1;
            mAfterDoor = delegate { ShowPage(page); };
        }

        void ShowPage(string page)
        {
            mPage = page;
            mHover = -1;
            if (mHost == null) { mStatus = page == "join" ? "The host gives you the IP and code." : page == "host" ? "Ready." : ""; }
            int first = mItems[page].FindIndex(delegate(Item i) { return i.Box != null && (page != "join" || i.Box.Text == ""); });
            Focus2(Math.Max(0, first));
            Invalidate();
        }

        void Back()
        {
            mSet.Save();
            LoadArt();
            mPage = "menu";
            mHover = -1;
            Focus2(-1);
            if (mHost == null && mArt != null) { mStatus = "Ready."; }
            bool waiting = mCode != "" && mLog.Enabled;
            Play(waiting ? "chant" : "hello");
            if (mArt != null && SystemInformation.UIEffectsEnabled && Anim("door") != null) { mDoor = 0; mDoorStep = 1; }
            Invalidate();
        }

        // ---- Aktionen
        string Exe()
        {
            string exe = Path.Combine(mSet.Dir, "relive.exe");
            if (!File.Exists(exe)) { Say("relive.exe not found. Choose the game folder in Options.", "anger"); return null; }
            if (Process.GetProcessesByName("relive").Length > 0) { Say("The game is already running. Close it first.", "anger"); return null; }
            return exe;
        }

        bool PortOk()
        {
            if (int.TryParse(mSet.Port, out mPort) && mPort >= 1 && mPort <= 65535) { return true; }
            Say("The port must be 1 to 65535.", "anger");
            return false;
        }

        string HostArgs() { return "-host=" + mPort + (mSet.Leash ? " -coop_leash" : "") + (mSet.Abilities ? "" : " -coop_no_abilities"); }

        static Process Launch(string exe, string args)
        {
            return Process.Start(new ProcessStartInfo(exe, args) { WorkingDirectory = Path.GetDirectoryName(exe), UseShellExecute = false });
        }

        void Try(Action act)
        {
            try { act(); }
            catch (Exception e) { mLog.Stop(); mHost = null; Say(L("Start failed:") + " " + e.Message, "anger"); }
        }

        void StartHost()
        {
            string exe = Exe();
            if (exe == null || !PortOk()) { return; }
            mSet.Save();
            Try(delegate
            {
                Watch(mSet.Dir, null);
                mHost = Launch(exe, HostArgs());
                Say("Game is starting, waiting for the code ...", "wait");
            });
        }

        void StartJoin()
        {
            string exe = Exe();
            if (exe == null) { return; }
            if (!Regex.IsMatch(mSet.Ip, @"^[A-Za-z0-9.\-]+$")) { Say("Enter the host's IP.", "anger"); return; }
            if (!PortOk()) { return; }
            if (!Regex.IsMatch(mSet.Code, "^[A-Z0-9]{8}$")) { Say("The code has 8 characters (letters and digits).", "anger"); return; }
            mSet.Save();
            Try(delegate
            {
                mCode = "";
                Launch(exe, "-join=" + mSet.Ip + ":" + mPort + " -code=" + mSet.Code + (mSet.Leash ? " -coop_leash" : ""));
                Say("Game started, connecting ...", "follow");
            });
        }

        // Zwei Instanzen brauchen getrennte Ordner (eigenes Log, eigene ini). Die grossen Dateien (.lvl/.ddv) werden als
        // Hardlink geteilt, das kostet keinen Platz.
        void SelfTest()
        {
            string exe = Exe();
            if (exe == null || !PortOk()) { return; }
            if (!File.Exists(Path.Combine(mSet.Dir, "SDL3.dll"))) { Say("SDL3.dll is missing in the game folder.", "anger"); return; }
            mSet.Save();
            Try(delegate
            {
                string host = RunDir("host"), guest = RunDir("guest");
                Watch(host, guest);
                mHost = Launch(Path.Combine(host, "relive.exe"), HostArgs());
                Say("Host is starting, the guest follows ...", "wait");
            });
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        static extern bool CreateHardLink(string link, string target, IntPtr none);

        string RunDir(string name)
        {
            string game = Path.GetFullPath(mSet.Dir).TrimEnd('\\');
            string dir = Path.Combine(Path.Combine(Path.GetDirectoryName(game), "netplay-run"), name);
            Directory.CreateDirectory(dir);
            foreach (string f in Directory.GetFiles(game))
            {
                string ext = Path.GetExtension(f).ToLowerInvariant(), to = Path.Combine(dir, Path.GetFileName(f));
                if ((ext == ".lvl" || ext == ".ddv") && !File.Exists(to) && !CreateHardLink(to, f, IntPtr.Zero)) { File.Copy(f, to); }
                if (ext == ".ini") { File.Copy(f, to, true); }
            }
            foreach (string f in new[] { "relive.exe", "SDL3.dll" }) { File.Copy(Path.Combine(game, f), Path.Combine(dir, f), true); }
            string skins = Path.Combine(game, "skins");
            if (Directory.Exists(skins))
            {
                Directory.CreateDirectory(Path.Combine(dir, "skins"));
                foreach (string f in Directory.GetFiles(skins, "*.abeskin"))
                {
                    string to = Path.Combine(Path.Combine(dir, "skins"), Path.GetFileName(f));
                    if (!File.Exists(to)) { File.Copy(f, to); }
                }
            }
            string log = Path.Combine(Path.Combine(dir, "logs"), "myeasylog.log");
            if (File.Exists(log)) { File.Delete(log); }
            return dir;
        }

        // Der Sitzungscode steht im Log des Hosts.
        void Watch(string dir, string guest)
        {
            mCode = "";
            mGuestDir = guest;
            mLogFile = Path.Combine(Path.Combine(dir, "logs"), "myeasylog.log");
            mLogStart = File.Exists(mLogFile) ? new FileInfo(mLogFile).Length : 0;
            mLogSince = DateTime.Now;
            mLog.Start();
        }

        void WatchLog()
        {
            if (mHost == null || mHost.HasExited)
            {
                mLog.Stop(); mHost = null; mCode = "";
                Say("Game closed.", null);
                return;
            }
            if (mCode != "" || !File.Exists(mLogFile)) { return; }
            string text;
            try
            {
                using (var f = new FileStream(mLogFile, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                {
                    if (f.Length < mLogStart) { mLogStart = 0; }
                    f.Position = mLogStart;
                    text = new StreamReader(f).ReadToEnd();
                }
            }
            catch (IOException) { return; }
            Match m = Regex.Match(text, @"NETPLAY-LOBBY role=host port=\d+ code=([A-Z0-9]{8})");
            if (!m.Success)
            {
                if ((DateTime.Now - mLogSince).TotalSeconds > 90) { Say("No code from the game yet. Is it running properly?", "anger"); mLogSince = DateTime.Now; }
                return;
            }
            mCode = m.Groups[1].Value;
            if (mGuestDir == null) { Say("Copy the code and send it to your partner.", "chant"); return; }
            Try(delegate
            {
                Launch(Path.Combine(mGuestDir, "relive.exe"), "-join=127.0.0.1:" + mPort + " -code=" + mCode + (mSet.Leash ? " -coop_leash" : ""));
                Say("Two windows, you control both.", "laugh");
            });
        }

        void CopyCode()
        {
            if (mCode == "") { Say("Start first, then you get a code.", "anger"); return; }
            try { Clipboard.SetText(mCode); Say("Code copied.", "ok"); }
            catch (ExternalException) { Say("Copying failed, please try again.", "anger"); }
        }

        void SaveOptions()
        {
            if (!File.Exists(Path.Combine(mSet.Dir, "relive.exe"))) { Say("There is no relive.exe in this folder.", "anger"); return; }
            Back();
            if (mArt == null) { Say("s1.lvl is missing: is this the Abe's Oddysee folder?", null); }
        }

        protected override void OnFormClosing(FormClosingEventArgs e) { mSet.Save(); base.OnFormClosing(e); }

        // ---- Bedienung
        List<Item> Items { get { return mItems[mPage]; } }

        void Focus2(int index)
        {
            mFocus = index;
            if (index >= 0 && Items[index].Box != null) { Items[index].Box.Focus(); Items[index].Box.SelectAll(); }
            else { ActiveControl = null; Focus(); }
            Invalidate();
        }

        int At(Point p)
        {
            var q = new PointF(p.X / mScale, p.Y / mScale);
            return Items.FindIndex(delegate(Item i) { return i.Area.Contains(q); });
        }

        void Press(int index)
        {
            if (index < 0 || mDoorStep != 0) { return; }
            Items[index].Do();
            Invalidate();
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            int at = At(e.Location);
            if (at == mHover) { return; }
            mHover = at;
            mKeyboard = false;
            Cursor = at < 0 ? Cursors.Default : Items[at].Box != null ? Cursors.IBeam : Cursors.Hand;
            if (at >= 0 && Items[at].Face != null && (mFace == "idle" || mFace == "blink")) { Play(Items[at].Face); }
            Invalidate();
        }

        protected override void OnMouseLeave(EventArgs e) { mHover = -1; Invalidate(); }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            int at = At(e.Location);
            if (e.Button != MouseButtons.Left || at < 0) { return; }
            Focus2(at);
            if (Items[at].Box != null) { Items[at].Box.Select(Items[at].Box.TextLength, 0); }
            Press(at);
        }

        protected override bool ProcessCmdKey(ref Message msg, Keys key)
        {
            int n = Items.Count;
            switch (key)
            {
                case Keys.Tab: case Keys.Down: MoveFocus(1, n); return true;
                case Keys.Shift | Keys.Tab: case Keys.Up: MoveFocus(-1, n); return true;
                case Keys.Escape: if (mPage != "menu" && mDoorStep == 0) { Back(); } return true;
                case Keys.Enter:
                    mKeyboard = true;
                    if (mFocus >= 0 && Items[mFocus].Box != null) { Press(Items.FindIndex(delegate(Item i) { return i.Kind == Kind.Stone; })); }
                    else { Press(mFocus); }
                    return true;
                case Keys.Space:
                    if (mFocus >= 0 && Items[mFocus].Box == null) { mKeyboard = true; Press(mFocus); return true; }
                    break;
                case Keys.Left: case Keys.Right:
                    if (mFocus < 0 || Items[mFocus].Box == null) { MoveFocus(key == Keys.Left ? -1 : 1, n); return true; }
                    break;
            }
            return base.ProcessCmdKey(ref msg, key);
        }

        void MoveFocus(int step, int n)
        {
            mKeyboard = true;
            mHover = -1;
            Focus2(mFocus < 0 ? (step > 0 ? 0 : n - 1) : (mFocus + step + n) % n);
        }

        // ---- Zeichnen
        Rectangle Px(RectangleF r) { return Rectangle.Round(new RectangleF(r.X * mScale, r.Y * mScale, r.Width * mScale, r.Height * mScale)); }

        protected override void OnPaint(PaintEventArgs e)
        {
            Graphics g = e.Graphics;
            Bitmap back = mPage == "menu" ? mWheel : mGate;
            if (back != null) { g.DrawImage(back, e.ClipRectangle, e.ClipRectangle, GraphicsUnit.Pixel); }
            else { g.Clear(Color.FromArgb(74, 44, 26)); }
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
            g.ScaleTransform(mScale, mScale);
            var clip = new RectangleF(e.ClipRectangle.X / mScale, e.ClipRectangle.Y / mScale, e.ClipRectangle.Width / mScale, e.ClipRectangle.Height / mScale);

            if (mPage == "menu") { DrawAbe(g); }
            if (new RectangleF(495, 360, 290, 290).Contains(clip)) { return; } // nur Abe hat sich bewegt

            if (mPage == "menu") { DrawStatus(g, 600, 834, 420, 40); }
            else
            {
                DrawText(g, L(mPage == "host" ? "HOST" : mPage == "join" ? "JOIN" : "OPTIONS"), 640, 146, 90, 0.5f, false);
                DrawStatus(g, 655, 782, 350, 36);
                if (mPage == "host") { Slot(g, new RectangleF(560, 536, 290, 70), true, false); DrawLcd(g, mCode == "" ? "--------" : mCode, 574, 546, 1f); }
            }
            foreach (Label l in mLabels[mPage]) { DrawText(g, L(l.Text), l.X, l.Y, l.Size, 0, true); }
            for (int i = 0; i < Items.Count; i++) { DrawItem(g, Items[i], i == mHover || (mKeyboard && i == mFocus), i == mFocus); }
        }

        void DrawAbe(Graphics g)
        {
            if (mArt == null) { return; }
            GraphicsState s = g.Save();
            using (var hole = new GraphicsPath())
            {
                hole.AddEllipse(509, 377, 262, 262);
                g.SetClip(hole, CombineMode.Intersect);
                Sprite[] a = Anim(mFace) ?? Anim("idle");
                if (a != null) { Draw(g, a[Math.Min(mFrame, a.Length - 1)], 583, 678); }
            }
            g.Restore(s);
            Sprite[] d = Anim("door");
            if (d != null && mDoor < 99) { Draw(g, d[Math.Max(0, Math.Min(mDoor, d.Length - 1))], 586, 644); }
        }

        static void Draw(Graphics g, Sprite s, float x, float y) { Stretch(g, s.Image, new RectangleF(x + s.X, y + s.Y, s.Image.Width * 2, s.Image.Height * 4)); }

        static void Stretch(Graphics g, Image i, RectangleF to)
        {
            g.InterpolationMode = InterpolationMode.HighQualityBilinear;
            g.DrawImage(i, to, new RectangleF(0, 0, i.Width, i.Height), GraphicsUnit.Pixel);
        }

        void DrawItem(Graphics g, Item i, bool lit, bool focus)
        {
            switch (i.Kind)
            {
                case Kind.Stone:
                    if (mArt == null) { using (var b = new SolidBrush(Color.FromArgb(76, 52, 150))) { g.FillEllipse(b, i.Button.X - 34, i.Button.Y - 34, 68, 68); } }
                    Sprite[] ring = lit && mArt != null ? Anim("ring") : null;
                    if (ring != null) { Stretch(g, ring[0].Image, new RectangleF(i.Button.X - i.Ring / 2, i.Button.Y - i.Ring / 2, i.Ring, i.Ring)); }
                    else if (lit) { using (var p = new Pen(Color.FromArgb(63, 154, 24), 9)) { g.DrawEllipse(p, i.Button.X - 40, i.Button.Y - 40, 80, 80); } }
                    DrawText(g, L(i.Text), i.TextX, i.TextY, i.Size, i.Right ? 1 : 0, false);
                    break;
                case Kind.Choice:
                    bool on = i.On != null && i.On();
                    using (GraphicsPath r = Round(i.Area, 9))
                    {
                        if (on) { using (var b = new SolidBrush(Color.FromArgb(91, 52, 32))) { g.FillPath(b, r); } }
                        if (lit) { using (var p = new Pen(Color.FromArgb(63, 154, 24), 4)) { g.DrawPath(p, r); } }
                    }
                    DrawPlain(g, L(i.Text), i.Area.X + i.Area.Width / 2, i.Area.Y + i.Area.Height / 2, i.Size, 0.5f, on ? Bright : Color.FromArgb(208, 157, 107), i.Area.Width - 12);
                    break;
                default:
                    Slot(g, i.Area, i.Kind == Kind.Lcd, focus || lit);
                    DrawField(g, i, focus);
                    break;
            }
        }

        // eingelassenes Feld
        void Slot(Graphics g, RectangleF a, bool lcd, bool lit)
        {
            using (GraphicsPath r = Round(a, 9))
            using (var fill = new LinearGradientBrush(new RectangleF(a.X, a.Y - 1, a.Width, a.Height + 2), Color.FromArgb(235, 0, 0, 0), lcd ? Color.FromArgb(245, 4, 30, 6) : Color.FromArgb(215, 22, 9, 4), 90f))
            using (var low = new Pen(Color.FromArgb(110, 240, 176, 110), 2))
            {
                g.FillPath(fill, r);
                g.DrawLine(low, a.X + 9, a.Bottom + 1, a.Right - 9, a.Bottom + 1);
                if (lit) { using (var p = new Pen(Color.FromArgb(63, 154, 24), 4)) { g.DrawPath(p, r); } }
            }
        }

        void DrawField(Graphics g, Item i, bool focus)
        {
            string text = i.Box.Text;
            int from = i.Box.SelectionStart, len = i.Box.SelectionLength;
            Func<string, float> width = delegate(string t) { return i.Kind == Kind.Lcd ? t.Length * 32f : TextWidth(t, i.Size) * 0.92f; };
            float room = i.Area.Width - 32, caret = width(text.Substring(0, Math.Min(text.Length, from + len)));
            float x = i.Area.X + 16 - Math.Max(0, (focus ? caret : 0) - room);
            GraphicsState s = g.Save();
            g.SetClip(new RectangleF(i.Area.X + 8, i.Area.Y, i.Area.Width - 16, i.Area.Height), CombineMode.Intersect);
            if (focus && len > 0)
            {
                float a = width(text.Substring(0, from));
                using (var b = new SolidBrush(Color.FromArgb(150, 63, 120, 30))) { g.FillRectangle(b, x + a, i.Area.Y + 8, caret - a, i.Area.Height - 16); }
            }
            if (i.Kind == Kind.Lcd) { DrawLcd(g, text, x, i.Area.Y + 6, 1f); }
            else { DrawPlain(g, text, x, i.Area.Y + i.Area.Height / 2, i.Size, 0, Bright, 0); }
            if (focus && len == 0) { using (var p = new Pen(i.Kind == Kind.Lcd ? LcdColor : Bright, 2.5f)) { g.DrawLine(p, x + caret + 2, i.Area.Y + 11, x + caret + 2, i.Area.Bottom - 11); } }
            g.Restore(s);
        }

        // Zeichenraster der Anzeigeschrift (sFont2Atlas in AliveLibAO/Font.cpp): A-Z ab Zeile 0, Ziffern ab Zeile 4
        void DrawLcd(Graphics g, string text, float x, float y, float k)
        {
            if (mLcd == null) { DrawPlain(g, text, x, y + 26, 44, 0, LcdColor, 0); return; }
            InterpolationMode old = g.InterpolationMode;
            g.InterpolationMode = InterpolationMode.HighQualityBilinear;
            foreach (char c in text)
            {
                int n = c >= 'A' && c <= 'Z' ? c - 'A' : c >= '0' && c <= '9' ? 32 + c - '0' : -1;
                if (n >= 0) { g.DrawImage(mLcd, new RectangleF(x, y, 28 * k, 52 * k), new RectangleF(n % 8 * 15, n / 8 * 14, 14, 13), GraphicsUnit.Pixel); }
                else if (c == '-') { using (var b = new SolidBrush(LcdColor)) { g.FillRectangle(b, x + 4, y + 24, 20 * k, 4); } }
                x += 32 * k;
            }
            g.InterpolationMode = old;
        }

        // Text als Umriss: (x, y) ist die Mitte der Grossbuchstaben, align 0 links, 0.5 mittig, 1 rechts
        GraphicsPath TextPath(string text, float x, float y, float size, float align, float squeeze)
        {
            var p = new GraphicsPath();
            if (text == "") { return p; }
            FontStyle style = mFamily.IsStyleAvailable(FontStyle.Regular) ? FontStyle.Regular : FontStyle.Bold;
            p.AddString(text, mFamily, (int)style, size, PointF.Empty, StringFormat.GenericTypographic);
            float em = size / mFamily.GetEmHeight(style), up = mFamily.GetCellAscent(style) * em;
            using (var cap = new GraphicsPath())
            {
                cap.AddString("H", mFamily, (int)style, size, PointF.Empty, StringFormat.GenericTypographic);
                RectangleF c = cap.GetBounds();
                up = c.Y + c.Height / 2;
            }
            using (var m = new Matrix())
            {
                m.Translate(x - TextWidth(text, size) * squeeze * align, y - up);
                m.Scale(squeeze, 1);
                p.Transform(m);
            }
            return p;
        }

        float TextWidth(string text, float size)
        {
            if (text == "") { return 0; }
            using (var f = new Font(mFamily, size, mFamily.IsStyleAvailable(FontStyle.Regular) ? FontStyle.Regular : FontStyle.Bold, GraphicsUnit.Pixel))
            using (var b = new Bitmap(1, 1))
            using (Graphics g = Graphics.FromImage(b))
            using (var s = new StringFormat(StringFormat.GenericTypographic))
            {
                s.FormatFlags |= StringFormatFlags.MeasureTrailingSpaces;
                g.TextRenderingHint = TextRenderingHint.AntiAlias;
                return g.MeasureString(text, f, PointF.Empty, s).Width;
            }
        }

        // gemeisselt (dunkel mit heller Kante) oder hell mit Schatten
        void DrawText(Graphics g, string text, float x, float y, float size, float align, bool light)
        {
            using (GraphicsPath p = TextPath(text, x, y, size, align, 0.92f))
            using (var body = new SolidBrush(light ? Light : Ink))
            using (var line = new Pen(light ? Light : Ink, size / 52) { LineJoin = LineJoin.Round })
            using (var under = new SolidBrush(light ? Color.FromArgb(230, 0, 0, 0) : Edge))
            {
                float d = light ? 3 : 2.2f;
                g.TranslateTransform(d, d);
                g.FillPath(under, p);
                g.TranslateTransform(-d, -d);
                g.FillPath(body, p);
                g.DrawPath(line, p);
            }
        }

        void DrawPlain(Graphics g, string text, float x, float y, float size, float align, Color color, float max)
        {
            float w = TextWidth(text, size) * 0.92f, k = max > 0 && w > max ? max / w : 1;
            using (GraphicsPath p = TextPath(text, x, y, size, align, 0.92f * k))
            using (var b = new SolidBrush(color))
            using (var line = new Pen(color, size / 60)) { g.FillPath(b, p); g.DrawPath(line, p); }
        }

        void DrawStatus(Graphics g, float x, float y, float max, float size)
        {
            string a = L(mStatus), b = "";
            if (TextWidth(a, size) * 0.92f > max && a.Length > 12)
            {
                int cut = a.LastIndexOf(' ', a.Length / 2 + 6);
                if (cut > 0) { b = a.Substring(cut + 1); a = a.Substring(0, cut); }
            }
            float widest = Math.Max(TextWidth(a, size), TextWidth(b, size)) * 0.92f;
            if (widest > max) { size *= max / widest; }
            if (b == "") { DrawText(g, a, x, y, size, 0.5f, true); return; }
            DrawText(g, a, x, y - size * 0.46f, size, 0.5f, true);
            DrawText(g, b, x, y + size * 0.52f, size, 0.5f, true);
        }

        static GraphicsPath Round(RectangleF a, float r)
        {
            var p = new GraphicsPath();
            p.AddArc(a.X, a.Y, r * 2, r * 2, 180, 90);
            p.AddArc(a.Right - r * 2, a.Y, r * 2, r * 2, 270, 90);
            p.AddArc(a.Right - r * 2, a.Bottom - r * 2, r * 2, r * 2, 0, 90);
            p.AddArc(a.X, a.Bottom - r * 2, r * 2, r * 2, 90, 90);
            p.CloseFigure();
            return p;
        }
    }
}
