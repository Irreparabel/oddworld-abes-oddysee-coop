#pragma once

#include "ChantStage.hpp"

// COOP: Chant-Effekte des Themes Cyber. Vorlage: sprite-tool/chant_themes.py und chant_themes_mehr.py.
namespace Netplay {
namespace Chant {

// Laufende Uhr in ganzen Schritten zu n Takten
inline s32 CyberTakt(float o, float n)
{
    return static_cast<s32>(std::floor(o / n));
}

// Rest wie in Python: immer 0..n
inline float CyberMod(float a, float n)
{
    return a - n * std::floor(a / n);
}

inline float CyberSign(s32 i)
{
    return i % 2 ? -1.0f : 1.0f;
}

// Rechteck nur als Rahmen
inline void CyberFrame(Light& l, float x, float y, float w, float h, float v)
{
    l.Path({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {x, y}}, v);
}

// ---- 0: Hack ----

// Pixelbild. build: Anteil schon da, scatter: Pixel fliegen auseinander
inline void CyberPix(Light& l, const char* const* rows, s32 h, Vec p, float s, float v, float build, s32 seed, float scatter)
{
    const s32 w = static_cast<s32>(std::strlen(rows[0]));
    const float x0 = p.x - w * s / 2, y0 = p.y - 2.0f * h;
    for (s32 y = 0; y < h; ++y)
    {
        for (s32 x = 0; x < w; ++x)
        {
            if (rows[y][x] != '#')
            {
                continue;
            }
            Vec a{x0 + x * s, y0 + y * 4.0f};
            if (build < 1 || scatter > 0)
            {
                Rnd q(90 + seed, y, x);
                if (q.Range(0, 1) >= build)
                {
                    continue;
                }
                a.x += scatter * (q.Range(-1, 1) + q.Range(-1, 1) + q.Range(-1, 1));
                a.y += scatter * (q.Range(-1, 1) + q.Range(-1, 1) + q.Range(-1, 1));
            }
            Rect(l, a.x, a.y, s - 1, 2, v);
        }
    }
}

// Invader stehen im Raster ueber Abe, marschieren ruckweise und fliegen in Stufen zum Opfer
inline Vec CyberPlace(const Stage& f, s32 i)
{
    constexpr float kStep[4] = {0, 5, 10, 5};
    const float x = (i % 4) * 44.0f + kStep[CyberTakt(f.o, 6) & 3], y = (i / 4) * 42.0f;
    const Vec home{x - 52, f.Sky(-186, 18) + y};
    const float k = std::min(1.0f, std::max(0.0f, (CyberTakt(f.t, 3) * 3.0f - LOS - 2) / 24));
    return k > 0 ? Mix(home, {f.MX - 66 + x, f.Sky(f.FV - 186, 18) + y}, k) : home;
}

inline void CyberHack(Stage& f)
{
    static constexpr const char* kInv[3][8] = {
        {"..#.....#..", "...#...#...", "..#######..", ".##.###.##.", "###########", "#.#######.#", "#.#.....#.#", "...##.##..."},
        {"...##...", "..####..", ".######.", "##.##.##", "########", "..#..#..", ".#.##.#.", "#.#..#.#"},
        {"....####....", ".##########.", "############", "###..##..###", "############", "...##..##...", "..##.##.##..", "##........##"},
    };
    static constexpr const char* kSmile[9] = {"..######..", ".#......#.", "#..#..#..#", "#..#..#..#", "#........#", "#.#....#.#", "#..####..#", ".#......#.", "..######.."};
    const float t = f.t;
    const bool flug = t >= LOS;
    Light& C1 = f.Custom(100, {60, 235, 255}, {6, 90, 140}, 5, 1.7f, true);
    Light& M = f.Custom(flug ? 101 : 102, {255, 70, 200}, {130, 8, 90}, 5, 1.7f, flug);
    Light& D = f.Custom(103, {14, 92, 120}, {4, 30, 50}, 4, 1.3f, false);
    Light& Y = f.Custom(104, {250, 250, 160}, {120, 120, 20}, 5, 1.7f, true);
    const float out = 1 - Ease(t, DRIN + 24, DRIN + 48);
    f.look.dark = 0.45f * Ease(t, START, START + 40) * (1 - Ease(t, DRIN + 30, DRIN + 54));

    // Neonraster am Boden, waechst mit und laeuft nach vorn
    const float reach = 130 + (flug ? std::max(0.0f, f.MX - 18) * Ease(t, LOS, DRIN) : 0.0f);
    const auto boden = [&](float x) { return flug ? f.Floor(x) : 0.0f; };
    constexpr float kRow[4] = {0, 5, 9, 12};
    for (s32 n = 0; n < 4; ++n)
    {
        const float y = 1 - kRow[n], v = (190 - 38 * n) * f.on * out, x = reach * f.on;
        const float knick = flug ? std::min(x, f.MX) : 0.0f;
        M.Path({{-110 * f.on, y}, {0, y}, {knick, y + boden(knick)}, {x, y + boden(x)}}, v);
    }
    for (float x = -110 + CyberMod(f.o * 2, 22); x < reach * f.on; x += 22)
    {
        const float y = boden(x);
        M.Line({x, y + 1}, {x + (40 - x) * 0.12f, y - 11}, 150 * f.on * out);
    }
    // Coderegen hinter Abe
    const float regen = f.on * (1 - Ease(t, LOS + 4, LOS + 20));
    for (s32 i = 0; i < 15 && regen > 0; ++i)
    {
        Rnd r(92, i);
        const float speed = r.Range(3, 6);
        const float head = CyberMod(f.o * speed + r.Range(0, 260), 260);
        for (s32 n = 0; n < 11; ++n)
        {
            const float y = -210 + head - n * 10;
            if (y <= -205 || y >= -14)
            {
                continue;
            }
            Rnd g(93 + i, CyberTakt(y, 10), CyberTakt(f.o, 4));
            Light& l = n == 0 ? C1 : D;
            const Vec p = l.Where().ToScreen({-92.0f + i * 15, y});
            for (s32 b = 0; b < 20; ++b)
            {
                if (g.Range(0, 1) < 0.72f)
                {
                    l.Plot(static_cast<s32>(p.x) + b % 5, static_cast<s32>(p.y / 2) + b / 5, 255 * regen * (1 - n / 12.0f));
                }
            }
        }
    }
    // Invader setzen sich aus Pixeln zusammen
    for (s32 i = 0; i < 8; ++i)
    {
        const float t0 = START + 8 + 6 * i;
        const float b = Ease(t, t0, t0 + 14), gone = Ease(t, DRIN - 2 + i, DRIN + 8 + i);
        if (b > 0 && gone < 1)
        {
            CyberPix(i < 4 ? C1 : M, kInv[(i + i / 4) % 3], 8, CyberPlace(f, i), 3, 245 * (1 - gone), b, i, 26 * (1 - b) + 34 * gone);
        }
    }
    // Tastatur aus Licht unter den Haenden
    const float tasten = f.on * (1 - Ease(t, LOS + 10, LOS + 20));
    if (tasten > 0)
    {
        Rnd g(94, CyberTakt(f.o, 3));
        for (s32 i = 0; i < 24; ++i)
        {
            const s32 x = i % 8, y = i / 8;
            const bool hot = g.Range(0, 1) < 0.16f;
            Rect(hot ? Y : D, f.hand.x - 12 + x * 6 - y * 2, f.hand.y + 5 + y * 5, 4, 3, (hot ? 255.0f : 170.0f) * tasten);
        }
    }
    if (!flug)
    {
        return;
    }
    // Laserfeuer von oben
    for (s32 i = 0; i < 24 && t < DRIN + 6; ++i)
    {
        const float u = t - (LOS + 20 + (i / 3) * 1.3f + (i % 3) * 7);
        if (u >= 0 && u < 6)
        {
            const Vec p = CyberPlace(f, i / 3);
            const float y = p.y + 14 + (f.MY - p.y - 20) * u / 6;
            Y.Line({p.x, y}, {p.x, y + 14}, 255, 2);
        }
    }
    // Zielrahmen rastet ein, Ladebalken laeuft voll
    const float lock = Ease(t, LOS + 12, DRIN - 4);
    const float v = lock * (1 - Ease(t, ENDE - 14, ENDE - 4));
    if (v <= 0)
    {
        return;
    }
    const float s = 50 + 60 * (1 - lock);
    for (s32 i = 0; i < 4; ++i)
    {
        const float sx = CyberSign(i), sy = CyberSign(i / 2);
        const Vec e{f.MX - 2 + sx * s, f.MY - 4 + sy * s * 0.86f};
        C1.Path({{e.x - sx * 14, e.y}, e, {e.x, e.y - sy * 14}}, 255 * v, 2);
    }
    const float load = Ease(t, DRIN - 2, DRIN + 26);
    if (load > 0)
    {
        const float x = f.MX - 40, y = f.MY - 70;
        CyberFrame(C1, x - 3, y - 3, 82, 12, 255 * v);
        for (s32 n = 0; n < static_cast<s32>(load * 10); ++n)
        {
            Rect(M, x + n * 7.7f, y, 5, 6, 255 * v);
        }
    }
    if (load >= 1)
    {
        const float b = Ease(t, DRIN + 26, DRIN + 32);
        CyberPix(Y, kSmile, 9, {f.MX - 2, f.Sky(f.MY - 96, 20)}, 3, 255 * v * (CyberTakt(f.o, 4) & 1 ? 1.0f : 0.7f), b, 40, 0);
    }
    // Bildstoerung: verrutschte Farbzeilen statt verschobener Bildpunkte
    const float stoer = Ease(t, DRIN - 2, DRIN + 2) * (1 - Ease(t, ENDE - 40, ENDE - 24));
    if (stoer > 0)
    {
        Rnd g(95, CyberTakt(f.o, 2));
        f.look.jerkX = g.Range(-4, 4) * stoer;
        for (s32 i = 0; i < 7; ++i)
        {
            const float y = f.FV - 86 + i * 12 + g.Range(0, 8), d = g.Range(-14, 14), w = g.Range(8, 26);
            C1.Line({f.MX + d - w - 4, y}, {f.MX + d + w - 4, y}, 100 * stoer);
            M.Line({f.MX + d - w + 4, y + 2}, {f.MX + d + w + 4, y + 2}, 120 * stoer);
        }
    }
}

// ---- 1: Trojaner ----

inline void CyberTrojaner(Stage& f)
{
    static constexpr s32 kRows = 16;
    static constexpr const char* kPferd[kRows] = {
        "...........##......", "..........####.....", ".........#######...", ".........########..", "........####..###..", "........####.......", ".......#####.......", "#..###########.....",
        "##############.....", "#.############.....", "#.############.....", "..####....####.....", "..###......###.....", "..##........##.....", "..##........##.....", ".############### .."};
    const float t = f.t;
    Light& G = f.L(Hue::Gruen);
    Light& W = f.L(Hue::Weiss, 4);
    Light& D = f.B(Hue::Moos, 5);
    Light& B = f.B(Hue::Gruen, 5);
    f.Finster(0.3f);

    // Terminalfenster klappen auf, ihr Text laeuft durch
    struct Fenster
    {
        float x, y, w, h;
    };
    constexpr Fenster kFenster[] = {{-104, -214, 92, 58}, {50, -236, 118, 66}, {-60, -144, 70, 34}};
    const float g0 = f.on * (1 - Ease(t, LOS + 8, LOS + 24));
    for (s32 i = 0; i < 3; ++i)
    {
        const Fenster& e = kFenster[i];
        const float auf = Ease(t, START + 8 * i, START + 8 * i + 6), v = auf * g0;
        if (v <= 0)
        {
            continue;
        }
        const float y = f.Sky(e.y, 4), h = e.h * auf;
        Rect(D, e.x, y, e.w, h, 90 * v);
        CyberFrame(B, e.x, y, e.w, h, 230 * v);
        Rect(B, e.x, y, e.w, 6, 200 * v);
        for (s32 r = 0; r < static_cast<s32>((h - 12) / 6); ++r)
        {
            Rnd q(351, i, r + CyberTakt(f.o, 5));
            float x = e.x + 5 + 6 * std::floor(q.Range(0, 3));
            while (x < e.x + e.w - 12)
            {
                const float l = q.Range(4, 18);
                Rect(B, x, y + 10 + 6 * r, std::min(l, e.x + e.w - 6 - x), 2, 200 * v);
                x += l + 5;
                if (q.Range(0, 1) < 0.25f)
                {
                    break;
                }
            }
        }
    }
    // Pixelpferd wird Zeile fuer Zeile aufgebaut und rollt zum Opfer
    const float b = Ease(t, START + 22, LOS - 4), k = Ease(t, LOS + 2, DRIN - 4), fall = Ease(t, DRIN + 2, DRIN + 14);
    constexpr float s = 6;
    const float x0 = 34 + (k > 0 ? (std::max(34.0f, f.MX - 74) - 34) * k : 0.0f);
    const auto boden = [&](float x) { return k > 0 ? f.Floor(x0 + x * s) : 0.0f; }; // auf Schraegen kippt es mit
    const float y0 = -10 - kRows * s + (k > 0 && k < 1 ? 2 * std::fabs(std::sin(f.o * 0.5f)) : 0.0f);
    for (s32 r = 0; r < kRows && fall < 1; ++r)
    {
        if (static_cast<float>(kRows - r) / kRows > b)
        {
            continue;
        }
        for (s32 x = 0; kPferd[r][x]; ++x)
        {
            if (kPferd[r][x] != '#')
            {
                continue;
            }
            Vec d;
            if (fall > 0)
            {
                Rnd q(352, r, x);
                d.x = (q.Range(-60, 60) + q.Range(-60, 60) + q.Range(-60, 60)) * fall;
                d.y = -q.Range(0, 60) * fall + 60 * fall * fall;
            }
            const bool hot = (x * 3 + r * 7 + CyberTakt(f.o, 3) % 11 + 11) % 11 == 0;
            Rect(hot ? W : G, x0 + x * s + d.x, y0 + boden(static_cast<float>(x)) + r * s + d.y, s - 2, s - 2, (hot ? 235.0f : 175.0f) * (1 - fall));
        }
    }
    if (b > 0.1f && fall < 1)
    {
        for (float x : {3.0f, 13.0f})
        {
            const Vec c{x0 + x * s, boden(x) - 5};
            Ring(G, c, 8, 8, 240 * (1 - fall), 2);
            for (s32 j = 0; j < 3; ++j)
            {
                const float a = x0 / 8 + j * PI / 1.5f;
                G.Line(c, {c.x + 7 * std::cos(a), c.y + 7 * std::sin(a)}, 220 * (1 - fall));
            }
        }
    }
    // Viren krabbeln aus dem Bauch
    for (s32 i = 0; i < 12; ++i)
    {
        const float u = t - DRIN + 2 - i * 1.2f;
        if (u <= 0 || u >= 40)
        {
            continue;
        }
        const float a = i * 2.4f + f.o * 0.1f;
        const float r = 60 * (1 - Ease(u, 0, 14)) + 26 + 8 * std::sin(f.o * 0.3f + i);
        const Vec p{f.MX - 2 + r * std::cos(a), f.MY - 4 + r * 0.9f * std::sin(a)};
        const float v = 250 * (1 - Ease(u, 30, 40));
        Rect(G, p.x - 3, p.y - 3, 6, 6, v);
        const float bein = 7.0f + 2 * ((CyberTakt(f.o, 1) + i) & 1);
        for (float sx : {-1.0f, 1.0f})
        {
            for (float sy : {-4.0f, 0.0f, 4.0f})
            {
                G.Line({p.x + 3 * sx, p.y + sy * 0.6f}, {p.x + bein * sx, p.y + sy}, v);
            }
        }
    }
    // Zugriff: Schloss springt auf
    const float v = Ease(t, DRIN + 16, DRIN + 26) * f.out;
    if (v > 0)
    {
        const Tf P{{f.MX - 2, f.Sky(f.MY - 74, 28)}, 1.4f};
        const float op = 5 * Ease(t, DRIN + 28, DRIN + 34);
        Fill(G, P, {{-11, 0}, {11, 0}, {11, 15}, {-11, 15}}, 210 * v);
        Hole(G, P, {{-2, 5}, {2, 5}, {2, 11}, {-2, 11}});
        Line(G, Map(P, {{-7, 0}, {-7, -8 - op}, {-4, -13 - op}, {4, -13 - op}, {7, -8 - op}, {7, -1 - op}}), 250 * v, 4);
    }
}

// ---- 2: Zahnraeder ----

inline void CyberRad(Light& L, Light& H, Vec c, float r, s32 n, float a, float v, s32 arms = 5)
{
    constexpr float kD[4] = {-0.3f, -0.2f, 0.2f, 0.3f}, kR[4] = {-5, 3, 3, -5};
    const Tf P{c};
    Shape p;
    for (s32 i = 0; i < n * 4; ++i)
    {
        const float b = a + (i / 4 + kD[i % 4]) * 2 * PI / n, rr = r + kR[i % 4];
        p.push_back({rr * std::cos(b), rr * std::sin(b)});
    }
    Fill(L, P, p, v * 0.55f, v, &H);
    Hole(L, P, Oval(0, 0, r * 0.62f, r * 0.62f, 28));
    for (s32 i = 0; i < arms; ++i)
    {
        const float b = a + i * 2 * PI / arms, x = r * std::cos(b), y = r * std::sin(b);
        L.Line(P(0.2f * x, 0.2f * y), P(0.66f * x, 0.66f * y), v * 0.6f, std::max(3.0f, r * 0.16f));
    }
    L.Dot(c, r * 0.24f, v * 0.7f);
    Ring(H, c, r * 0.24f, r * 0.24f, v);
    Ring(H, c, r * 0.62f, r * 0.62f, v * 0.7f);
}

inline void CyberZahnraeder(Stage& f)
{
    const float t = f.t;
    Light& O = f.L(Hue::Orange, 5);
    Light& Y = f.L(Hue::Gelb, 4);
    Light& T = f.L(Hue::Tuerkis, 5);
    Light& W = f.L(Hue::Weiss, 4);
    Light& OB = f.B(Hue::Orange, 5);
    Light& TB = f.B(Hue::Tuerkis, 5);
    Light& YB = f.B(Hue::Gelb, 4);

    // Raederwerk baut sich hinter Abe auf und greift ineinander; dreht immer, beim Aufladen schneller
    struct Rad
    {
        float x, y, r;
        s32 n;
    };
    constexpr Rad kRad[] = {{-34, -120, 40, 16}, {34, -148, 28, 11}, {84, -122, 25, 10}, {92, -76, 19, 8}, {-84, -64, 24, 10}};
    const float v0 = 1 - Ease(t, LOS + 16, LOS + 30), lauf = std::max(0.0f, t - START - 10);
    const float spin = 0.035f * f.o + 0.00036f * lauf * lauf;
    for (s32 i = 0; i < 5; ++i)
    {
        const Rad& e = kRad[i];
        const float on = Ease(t, START + 8 * i, START + 8 * i + 9);
        if (on * v0 > 0)
        {
            const Vec c{14 + e.x, f.Sky(e.y, e.r + 6) - 60 * (1 - on)};
            CyberRad(i % 2 == 0 ? OB : TB, YB, c, e.r, e.n, spin * (40 / e.r) * CyberSign(i) + i, 235 * on * v0);
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Foerderkette laeuft zum Opfer, daran eine Greifklaue, die es anhebt
    const float rail = Ease(t, LOS, LOS + 8) * f.out;
    const float y = f.Sky(std::min(-226.0f, f.MY - 182), 10);
    const float tief = std::max(0.0f, f.MY - 66 - y); // Weg der Klaue nach unten
    const float hub = std::min(37.0f, tief) * (Ease(t, DRIN + 6, DRIN + 20) - Ease(t, ENDE - 34, ENDE - 24));
    f.look.jerkY = -hub * O.Where().scale;
    f.look.jerkX = hub > 6 ? 2.5f * std::sin(f.o * 0.35f) : 0.0f;
    if (rail > 0)
    {
        const float a0 = std::min(98.0f, f.MX - 40), a1 = 98 + (f.MX + 40 - 98) * Ease(t, LOS, LOS + 12);
        for (float x = a0 + CyberMod(f.o * 4, 14); x < a1; x += 14)
        {
            Ring(Y, {x, y}, 5, 3, 200 * rail);
        }
        const float x = 110 + (f.MX - 2 - 110) * Ease(t, LOS, DRIN - 8);
        const Vec p{x, y + 14 + tief * Ease(t, DRIN - 9, DRIN) - hub};
        const float grab = Ease(t, DRIN - 2, DRIN + 4) * (1 - Ease(t, ENDE - 28, ENDE - 20));
        Rect(O, x - 13, y - 7, 26, 13, 220 * rail);
        for (s32 j = 0; j < static_cast<s32>((p.y - y) / 9); ++j) // Hydraulik
        {
            T.Line({x - 5, y + 8 + 9 * j}, {x + 5, y + 12 + 9 * j}, 220 * rail, 2);
        }
        W.Line({x, y + 6}, p, 230 * rail, 3);
        O.Dot(p, 9, 230 * rail);
        Ring(Y, p, 9, 9, 255 * rail, 2);
        for (float s : {-1.0f, 1.0f})
        {
            const Vec b{p.x + s * (40 - 12 * grab), p.y + 22}, c{p.x + s * (32 - 18 * grab), p.y + 54};
            O.Path({{p.x + s * 8, p.y + 3}, b, c}, 240 * rail, 6);
            Y.Dot(b, 4, 255 * rail);
            Y.Poly({{c.x - 4, c.y - 3}, {c.x + 4, c.y - 3}, {c.x - s * 8, c.y + 8}}, 250 * rail);
        }
        Spray(Y, {p.x, p.y + 44}, t - DRIN, 26, 361, f.FV, 2, 6, -PI, PI, 12, 0.3f, 1.7f);
    }
    // Kleine Zahnraeder klemmen am Opfer
    const float v = Ease(t, DRIN + 2, DRIN + 12) * f.out;
    if (v > 0)
    {
        CyberRad(T, W, {f.MX - 34, f.FV - 16}, 17, 8, f.o * 0.2f, 220 * v);
        CyberRad(O, Y, {f.MX + 32, f.FV - 14}, 14, 7, -f.o * 0.24f, 220 * v, 4);
    }
}

// ---- 3: Scanner ----

inline void CyberScanner(Stage& f)
{
    const float t = f.t;
    Light& R = f.L(Hue::Rot, 5);
    Light& W = f.L(Hue::Weiss, 4);
    Light& D = f.L(Hue::Blut, 8);
    f.Finster(0.45f);
    const Vec eye{26, -76}, c0{16, -70};

    // Sammeln: Kreise fahren zusammen, Datenringe um Abe
    const float v = f.on * (1 - Ease(t, LOS + 20, LOS + 32));
    for (s32 n = 0; n < 4 && v > 0; ++n)
    {
        const float r = 40 + 20 * n + 26 * (1 - f.on), a = f.o * 0.05f * CyberSign(n) + n;
        for (s32 j = 0; j < 3 + n; ++j)
        {
            const float b = a + j * 2 * PI / (3 + n);
            R.Ring(c0, r, 225 * v * (1 - 0.16f * n), 2, b, b + 1.1f);
        }
    }
    for (s32 j = 0; j < 24 && v > 0; ++j)
    {
        const float b = j * PI / 12 + f.o * 0.02f, x = std::cos(b), y = std::sin(b), r = j % 3 ? 114.0f : 120.0f;
        if (c0.y + 110 * y < 0)
        {
            R.Line({c0.x + 110 * x, c0.y + 110 * y}, {c0.x + r * x, c0.y + r * y}, 200 * v);
        }
    }
    R.Dot(eye, 2 + 5 * Ease(t, START + 30, LOS), 255 * v);

    // Faecher aus Laserlinien tastet die Halle ab; das Ziel kennt er erst ab LOS
    const float s = Ease(t, LOS - 14, LOS - 6) * (1 - Ease(t, DRIN + 2, DRIN + 10));
    if (s > 0)
    {
        const float k = t >= LOS ? Ease(t, LOS, DRIN - 10) : 0.0f;
        float c = -0.95f, boden = 0, wand = 446, len = 420;
        if (k > 0)
        {
            const float dx = f.MX - eye.x, dy = f.MY - eye.y;
            c += (0.95f + std::atan2(dy, dx)) * k;
            boden = std::max(0.0f, f.FV * k);
            wand += (f.MX + 24 - wand) * k;
            len += (std::sqrt(dx * dx + dy * dy) + 60 - len) * k;
        }
        const float w = 0.5f * (1 - k) + 0.085f;
        for (s32 j = 0; j < 13; ++j)
        {
            const float a = c + w * (j / 6.0f - 1);
            Vec q{eye.x + len * std::cos(a), eye.y + len * std::sin(a)};
            if (q.y > boden)
            {
                q = Mix(eye, q, (boden - eye.y) / (q.y - eye.y));
            }
            if (q.x > wand)
            {
                q = Mix(eye, q, (wand - eye.x) / (q.x - eye.x));
            }
            R.Line(eye, q, (j % 6 == 0 ? 230.0f : 90.0f) * s, j == 6 ? 2.0f : 1.0f);
            W.Dot(q, 1.5f, 230 * s);
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Drahtgitter legt sich ueber das Opfer, Scanbalken laeuft
    const float g = Ease(t, DRIN - 8, DRIN + 4) * f.out;
    if (g > 0)
    {
        constexpr float kRx[9] = {20, 26, 30, 34, 37, 36, 30, 22, 13};
        const float bar = f.FV - 92 * (0.5f + 0.5f * std::sin(f.o * 0.16f));
        for (s32 i = 0; i < 9; ++i)
        {
            const float y = f.FV - 4 - i * 10.5f, rx = kRx[i] * Ease(t, DRIN - 8 + i, DRIN + i);
            const bool nah = std::fabs(y - bar) < 9;
            Ring(nah ? W : R, {f.MX - 3 - i * 1.5f, y}, rx, rx * 0.22f, (nah ? 255 : 165) * g, nah ? 2.0f : 1.0f);
        }
        for (s32 j = 0; j < 8; ++j)
        {
            const float a = j * PI / 4 + f.o * 0.06f;
            Shape p;
            for (s32 i = 0; i < std::max(2, static_cast<s32>(9 * g)); ++i)
            {
                p.push_back({f.MX - 3 - i * 1.5f + kRx[i] * std::cos(a), f.FV - 4 - i * 10.5f + kRx[i] * 0.22f * std::sin(a)});
            }
            Line(R, p, (std::sin(a) > 0 ? 150 : 60) * g);
        }
        D.Line({f.MX - 58, bar}, {f.MX + 52, bar}, 220 * g, 7);
        W.Line({f.MX - 58, bar}, {f.MX + 52, bar}, 235 * g);
        // Messwerte neben ihm, am Bildrand auf der anderen Seite
        const float m = f.MX + 98 > f.right ? -1.0f : 1.0f;
        for (s32 i = 0; i < 7; ++i)
        {
            Rnd q(371, i, CyberTakt(f.o, 6));
            const float y = f.MY - 58 + 10 * i;
            R.Line({f.MX + m * 60, y}, {f.MX + m * (62 + q.Range(6, 34)), y}, 220 * g, 3);
        }
        R.Path({{f.MX + m * 24, f.MY - 30}, {f.MX + m * 44, f.MY - 58}, {f.MX + m * 92, f.MY - 66}}, 210 * g);
    }
    // Haken: Ziel bestaetigt (auch auf gespiegelter Buehne richtig herum)
    const float h = Ease(t, DRIN + 28, DRIN + 34) * f.out;
    if (h > 0)
    {
        const float m = W.Where().dir, y = f.Sky(f.MY - 92, 6);
        W.Path({{f.MX - m * 16, y + 14}, {f.MX - m * 5, y + 26}, {f.MX + m * 15, y}}, 255 * h * (CyberTakt(f.o, 4) & 1 ? 1.0f : 0.6f), 5);
    }
}

// ---- 4: Pillen ----

inline void CyberGeist(Light& l, Light& W, Vec p, float v, s32 takt)
{
    static constexpr const char* kGeist[10] = {"...####...", ".########.", "##########", "##..##..##", "##..##..##", "##########", "##########", "##########", "##.####.##", "#...##...#"};
    constexpr float s = 3;
    for (s32 y = 0; y < 10; ++y)
    {
        for (s32 x = 0; x < 10; ++x)
        {
            // die Fuesse zappeln
            const bool voll = kGeist[y == 9 && (takt & 1) ? 8 : y][x] == '#';
            if (voll || y == 3 || y == 4)
            {
                Rect(voll ? l : W, p.x - 5 * s + x * s, p.y - 5 * s + y * s, s - 1, s - 1, v);
            }
        }
    }
}

inline void CyberPillen(Stage& f)
{
    const float t = f.t;
    Light& Y = f.L(Hue::Gelb, 5);
    Light& W = f.L(Hue::Weiss, 4);
    Light& B = f.L(Hue::Blau, 5);
    Light* geister[4] = {&f.L(Hue::Rot, 5), &f.L(Hue::Pink, 5), &f.L(Hue::Tuerkis, 5), &f.L(Hue::Orange, 5)};
    const bool flug = t >= LOS;
    const float v = f.on * f.out;
    const auto boden = [&](float x) { return (flug ? f.Floor(x) : 0.0f) - 30; };

    // Labyrinthwaende aus Neon, wachsen ab LOS bis hinter das Opfer
    const float weit = 130 + (flug ? std::max(0.0f, f.MX - 20) * Ease(t, LOS, LOS + 12) : 0.0f);
    const float ende = -110 + (weit + 110) * f.on;
    for (float dy : {-46.0f, -41.0f, 20.0f, 25.0f})
    {
        const float a = std::min(0.0f, ende), b = flug ? std::max(a, std::min(ende, f.MX)) : a;
        B.Path({{-110, dy - 30}, {a, boden(a) + dy}, {b, boden(b) + dy}, {ende, boden(ende) + dy}}, 210 * v, 2);
    }
    for (float x = -90; x < ende - 40; x += 76)
    {
        const float y = boden(x + 22) - 62;
        B.Path({{x + 4, y}, {x + 40, y}, {x + 44, y + 4}, {x + 44, y + 7}, {x + 40, y + 11}, {x + 4, y + 11}, {x, y + 7}, {x, y + 4}, {x + 4, y}}, 150 * v);
    }
    // Pillenspur, stroemt dem Fresser entgegen
    const float k = std::min(1.0f, std::max(0.0f, (t - LOS) / (DRIN - LOS)));
    const float px = 62 + (k > 0 ? (f.MX - 68) * k : 0.0f);
    const s32 zug = CyberTakt(f.o * 1.2f, 19);
    for (s32 i = 0; i < 40; ++i)
    {
        const float x = 76 + i * 19 - CyberMod(f.o * 1.2f, 19);
        if (x > weit - 6)
        {
            break;
        }
        const float on = Ease(t, START + 8 + 2 * std::min(i, 3), START + 10 + 2 * std::min(i, 3));
        if (x > px + 8 && on > 0 && (k < 1 || x > f.MX + 40))
        {
            const float r = (i + zug) % 8 == 5 ? (CyberTakt(f.o, 5) & 1 ? 6.0f : 4.0f) : 2.0f;
            Rect(W, x - r, boden(x) - r, 2 * r, 2 * r, 240 * on * f.out);
        }
    }
    // Fresser setzt sich zusammen, frisst los und waechst
    const float b = Ease(t, START + 8, START + 26), fade = 1 - Ease(t, DRIN + 12, DRIN + 20);
    if (b > 0 && fade > 0.2f)
    {
        const float size = 16 + 28 * Ease(t, DRIN - 12, DRIN - 2);
        const float a = t < DRIN - 3 ? 0.02f + 0.73f * b * std::fabs(std::sin(f.o * 0.5f)) : 0.9f * (1 - Ease(t, DRIN - 3, DRIN + 1)) + 0.12f * std::fabs(std::sin(f.o * 0.7f));
        const s32 n = static_cast<s32>(size * b / 4);
        const Vec p{std::floor(px / 4) * 4, std::floor((boden(px) - (size - 16) * 0.6f) / 4) * 4};
        for (s32 y = -n; y <= n; ++y)
        {
            for (s32 x = -n; x <= n; ++x)
            {
                const bool maul = x > 0 && std::fabs(std::atan2(static_cast<float>(y), static_cast<float>(x))) < a;
                if (x * x + y * y <= (n + 0.3f) * (n + 0.3f) && !maul)
                {
                    Rect(Y, p.x + x * 4, p.y + y * 4, 3, 3, 225 * b * fade);
                }
            }
        }
    }
    // Vier Geister jagen hinterher und umkreisen danach das Opfer
    for (s32 i = 0; i < 4; ++i)
    {
        const float on = Ease(t, START + 18 + 8 * i, START + 24 + 8 * i);
        if (on <= 0)
        {
            continue;
        }
        const float x = -14.0f - 34 * i + (px - 62) * 0.92f, w = Ease(t, DRIN + 6 + 3 * i, DRIN + 20 + 3 * i);
        Vec q{x, boden(x) - 2 * (CyberTakt(f.o, 4) & 1)};
        if (w > 0)
        {
            const float a = f.o * 0.09f + i * PI / 2;
            q = Mix(q, {f.MX - 2 + 62 * std::cos(a), f.MY - 34 + 30 * std::sin(a)}, w);
        }
        CyberGeist(*geister[i], W, q, 235 * on * f.out, CyberTakt(f.o + i * 2, 4));
    }
    // Punkte steigen auf (auch auf gespiegelter Buehne lesbar)
    const float u = t - DRIN - 2;
    if (u >= 0 && u < 44)
    {
        static constexpr const char* kZahl[4] = {".#.##..#..#.###", "####..####.####", "####.##.##.####", "####.##.##.####"};
        const float m = W.Where().dir, y = f.Sky(f.MY - 70 - Ease(u, 0, 20) * 26, 4), hell = 255 * (1 - Ease(u, 30, 44));
        for (s32 i = 0; i < 60; ++i)
        {
            const s32 z = i / 15, j = i % 15;
            if (kZahl[z][j] == '#')
            {
                const float x = f.MX + m * (-34 + 17 * z + 4 * (j % 3));
                Rect(*geister[2], m > 0 ? x : x - 3, y + 4 * (j / 3), 3, 2, hell);
            }
        }
    }
}

// ---- 5: Neonklinge ----

inline void CyberNeonklinge(Stage& f)
{
    const float t = f.t;
    Light& P = f.L(Hue::Pink);
    Light& T = f.L(Hue::Tuerkis);
    Light& W = f.L(Hue::Weiss, 5);
    Light& R = f.B(Hue::Rot, 12);
    Light& OB = f.B(Hue::Orange, 12);
    Light& PB = f.B(Hue::Pink, 5);
    f.Finster(0.6f);

    // Untergehende Neonsonne mit Streifen und Torii
    const float sonne = Ease(t, START, START + 34) * (1 - Ease(t, DRIN + 14, DRIN + 34));
    if (sonne > 0)
    {
        constexpr s32 r = 66;
        const Vec c{60, f.Sky(-118, 70)};
        for (s32 y = -r; y < r; y += 2)
        {
            if (y < 0 || (y / 7) % 2 == 0)
            {
                const float w = std::sqrt(static_cast<float>(r * r - y * y));
                Rect(y > -10 ? R : OB, c.x - w, c.y + y, 2 * w, 1, 175 * sonne);
            }
        }
        const float v = 235 * sonne, y = f.Sky(-156, 8);
        PB.Path({{c.x - 78, y}, {c.x, y + 8}, {c.x + 78, y}}, v, 7);
        PB.Line({c.x - 60, y + 28}, {c.x + 60, y + 28}, v, 4);
        for (float s : {-1.0f, 1.0f})
        {
            PB.Line({c.x + s * 46, y + 8}, {c.x + s * 54, 0}, v, 6);
        }
    }
    // Pixel-Kirschblueten treiben durchs Bild; in Bildschirmkoordinaten, damit beim Wenden nichts springt
    const Frame& bild = P.Where();
    const float boe = 150 * bild.dir * Ease(t, LOS, DRIN + 10), oben = std::max(4.0f, bild.foot.y - 302);
    for (s32 i = 0; i < 46; ++i)
    {
        Rnd q(391, i);
        const float x0 = q.Range(0, 680), y0 = q.Range(0, 300), vx = q.Range(1, 2.2f), vy = q.Range(0.8f, 1.7f);
        const Vec p = bild.ToLocal({CyberMod(x0 + f.o * vx + boe, 680) - 20, oben + CyberMod(y0 + f.o * vy + 8 * std::sin(f.o * 0.1f + i), 300)});
        const float s = i % 3 ? 3.0f : 5.0f;
        Rect(i % 4 ? P : W, p.x, p.y, s, 2.0f + ((CyberTakt(f.o, 4) + i) & 1) * 2, 215 * f.on * f.out);
    }
    // Klinge wird in den Haenden gezogen
    const float d = Ease(t, START + 20, LOS - 14), h = d * (1 - Ease(t, LOS, LOS + 3));
    if (h > 0)
    {
        const Vec p{f.hand.x + 2, f.hand.y - 2};
        const float a = -1.1f + 0.06f * std::sin(f.o * 0.2f);
        Shape klinge;
        for (s32 i = 0; i < 12; ++i)
        {
            const float u = i / 11.0f;
            klinge.push_back({p.x + 104 * d * u * std::cos(a - 0.28f * u), p.y + 104 * d * u * std::sin(a - 0.28f * u)});
        }
        Line(T, klinge, 255 * h, 5);
        Line(W, klinge, 255 * h, 2);
        P.Line({p.x - 9, p.y - 5}, {p.x + 9, p.y + 5}, 255 * h, 4);
        P.Line(p, {p.x - 14 * std::cos(a), p.y - 14 * std::sin(a)}, 230 * h, 4);
    }
    if (t < LOS)
    {
        return;
    }
    // Schattenhafter Sprung: Nachbilder des Samurai zucken nach vorn
    for (s32 j = 0; j < 5; ++j)
    {
        const float u = t - (LOS + 2 + 2.4f * j);
        if (u < 0 || u >= 10)
        {
            continue;
        }
        const float x0 = std::min(60.0f, f.MX * 0.3f), x = x0 + (f.MX - 9 - x0) * j / 4;
        const Tf Q{{x, f.Floor(x) - 36 - 22 * std::sin(j * 0.8f)}, 1.35f, 0.25f};
        const float v = 210 * (1 - u / 10);
        Light& l = j % 2 ? P : T;
        Fill(l, Q, {{-10, -8}, {6, -14}, {16, -10}, {12, 0}, {22, 18}, {14, 20}, {2, 8}, {-12, 18}, {-22, 20}, {-8, 4}}, v * 0.6f, v);
        l.Dot(Q(12, -20), 6, v * 0.7f);
        l.Line(Q(8, -26), Q(4, -34), v, 2);
        l.Line(Q(16, -26), Q(22, -33), v, 2);
        l.Line(Q(8, -6), Q(44, -16), v, 2);
    }
    // Fuenf Schnitte
    constexpr float kSchnitt[5][3] = {{-0.5f, 0, -6}, {0.6f, -6, 0}, {-1.3f, 4, 4}, {0.1f, 0, -14}, {2.2f, -2, 6}};
    for (s32 i = 0; i < 5; ++i)
    {
        const float u = t - (LOS + 17 + 4 * i);
        if (u < 0 || u >= 26)
        {
            continue;
        }
        const float v = 255 * (1 - Ease(u, 5, 26)), x = 78 * std::cos(kSchnitt[i][0]), y = 78 * std::sin(kSchnitt[i][0]);
        const Vec q{f.MX + kSchnitt[i][1], f.MY - 4 + kSchnitt[i][2]}, a{q.x - x, q.y - y};
        const Vec e = Mix(a, {q.x + x, q.y + y}, Ease(u, 0, 3));
        (i % 2 ? P : T).Line(a, e, v, u < 4 ? 7.0f : 3.0f);
        W.Line(a, e, v, 2);
    }
    Spray(P, {f.MX, f.MY - 6}, t - DRIN - 2, 34, 392, f.FV, 2, 7, -PI, PI, 24, 0.12f, 2);
    // Bluetensiegel ueber dem Opfer
    const float v = Ease(t, DRIN + 14, DRIN + 24) * f.out;
    if (v > 0)
    {
        const Vec q{f.MX - 2, f.Sky(f.MY - 74, 20)};
        Ring(P, q, 17, 17, 240 * v, 3);
        for (s32 n = 0; n < 5; ++n)
        {
            const Tf B{q, 1.05f, -PI / 2 + n * 2 * PI / 5 + f.o * 0.02f};
            Fill(P, B, {{2, 0}, {7, -4}, {12, -2}, {10, 0}, {12, 2}, {7, 4}}, 235 * v);
        }
        W.Dot(q, 2.4f, 255 * v);
    }
}

inline void DrawCyber(s32 n, Stage& f)
{
    switch (n)
    {
        case 0: CyberHack(f); break;
        case 1: CyberTrojaner(f); break;
        case 2: CyberZahnraeder(f); break;
        case 3: CyberScanner(f); break;
        case 4: CyberPillen(f); break;
        case 5: CyberNeonklinge(f); break;
        default: break;
    }
}

} // namespace Chant
} // namespace Netplay
