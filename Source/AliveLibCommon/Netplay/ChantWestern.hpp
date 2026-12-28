#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Western. Vorlage: sprite-tool/chant_themes_5.py.
namespace Netplay {
namespace Chant {

// Boden bei x. Vor LOS ist das Opfer unbekannt, danach laeuft er weich auf dessen Hoehe zu.
inline float WesternBoden(const Stage& f, float x)
{
    return f.t < LOS ? 0.0f : f.Floor(x) * Ease(f.t, LOS, LOS + 8);
}

// Neigung dieses Bodens, fuer Zug und Herde
inline float WesternHang(const Stage& f, float x)
{
    return std::atan2(WesternBoden(f, x + 40) - WesternBoden(f, x - 40), 80.0f);
}

// ---- 0: High Noon ----

inline void WesternHighNoon(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &G = f.L(Hue::Gelb, 5), &O = f.L(Hue::Orange, 6), &W = f.L(Hue::Weiss, 4), &Bk = f.B(Hue::Gold, 5), &Bo = f.B(Hue::Orange, 14), &Bg = f.B(Hue::Gelb, 6), &S = f.B(Hue::Ocker, 6);
    const float v = f.on * (1 - Ease(t, LOS + 16, LOS + 34));
    const Vec c{54, f.Sky(-162, 80)};
    if (v > 0) // Turmuhr
    {
        Bo.Dot(c, 78, 80 * v);
        Ring(Bk, c, 70, 70, 245 * v, 4);
        Ring(Bk, c, 62, 62, 150 * v);
        for (s32 h = 0; h < 12; ++h)
        {
            const float a = h * PI / 6, r = h % 3 ? 50.0f : 44.0f;
            Bk.Line(Polar(c, r, r, a), Polar(c, 60, 60, a), 240 * v, h % 3 ? 2.0f : 5.0f);
        }
        const float zeit = 10 * std::min(1.0f, std::max(0.0f, (t - START - 8) / (LOS - START - 18))); // ruckweise auf zwoelf
        const float rest = 1 - std::min(1.0f, (std::floor(zeit) + Ease(Mod(zeit, 1), 0, 0.35f)) / 10);
        const float a = -PI / 2 - 1.9f * PI * rest, b = -PI / 2 - 0.95f * rest;
        Bk.Line(c, Polar(c, 56, 56, a), 255 * v, 4);
        Bk.Line(c, Polar(c, 36, 36, b), 255 * v, 7);
        Bk.Dot(c, 6, 255 * v);
    }
    for (s32 j = 0; j < 3; ++j) // Glockenschlag
    {
        const float u = t - LOS + 9 - 4 * j;
        if (u >= 0 && u < 20)
        {
            Ring(Bg, c, 70 + 7 * u, 70 + 7 * u, 220 * (1 - u / 20), 2);
        }
    }
    const float breit = f.right - f.left;
    if (v > 0) // Steppenlaeufer
    {
        const float x = f.left - 40 + Mod(9.5f * (o - START - 6), breit + 80);
        const Vec p{x, WesternBoden(f, x) - 19 - 26 * std::fabs(std::sin(o * 0.13f))};
        for (s32 j = 0; j < 6; ++j)
        {
            Rnd q(551, j);
            const float rx = 18 * q.Range(0.6f, 1), ry = 18 * q.Range(0.5f, 1), a = o * 0.3f + j;
            Shape zweig;
            for (s32 i = 0; i <= 26; ++i)
            {
                const float r = q.Range(-1.6f, 1.6f);
                zweig.push_back(Polar(p, rx + r, ry + r, a + 4.6f * i / 26));
            }
            Line(O, zweig, 215 * v);
        }
    }
    for (s32 j = 0; j < 18; ++j) // Staub zieht mit
    {
        Rnd q(552, j);
        const float x = f.left - 30 + Mod(q.Range(0, breit + 60) + 6 * o, breit + 60), y = WesternBoden(f, x) + 4 - q.Range(0, 34);
        S.Line({x, y}, {x + q.Range(10, 34), y}, 120 * f.on * f.out, 2);
    }
    const Vec m{f.MX - 8, f.MY - 12};
    const float s = t - LOS - 21; // Ein einziger Schuss
    if (s >= 0 && s < 12)
    {
        const float n = 1 - s / 12;
        W.Line(f.hand, m, 255 * n, 3 + 5 * n);
        G.Line(f.hand, m, 220 * n, 12 * n);
        Stern(G, {f.hand.x + 8, f.hand.y}, 50 * n, 255 * n, 0.2f);
    }
    const float u = t - LOS - 22;
    if (u >= 0)
    {
        Stern(W, m, 74 * (1 - u / 18), 255 * (1 - u / 18));
        Ringe(G, m, u, 20, 240, 2, 1, 5);
        Spray(G, m, u, 24, 553, f.FV, 2, 7, -PI, PI, 24, 0.15f, 1.8f);
    }
    const float n = Ease(t, DRIN + 6, DRIN + 18) * f.out; // Sheriffstern dreht sich ein
    if (n > 0)
    {
        const Tf P{{f.MX - 3, f.MY - 70}, 1.25f};
        const float dreh = std::cos(6 * (1 - Ease(t, DRIN + 6, DRIN + 40)));
        Shape stern;
        for (s32 j = 0; j < 10; ++j)
        {
            const float r = j % 2 ? 10.0f : 22.0f, a = j * PI / 5 - PI / 2;
            stern.push_back({r * std::cos(a) * dreh, r * std::sin(a)});
        }
        Fill(G, P, stern, 150 * n, 255 * n, &W);
        for (size_t j = 0; j < stern.size(); j += 2)
        {
            G.Dot(P(stern[j]), 4, 255 * n);
        }
    }
    const float h = Ease(t, DRIN - 8, DRIN - 5) * (1 - Ease(t, DRIN, DRIN + 16));
    f.look.jerkX = 16 * h * G.Where().dir;
    f.look.jerkY = -4 * h;
}

// ---- 1: Zugueberfall ----

inline void WesternRad(Light& l, Vec m, float r, float a, float v)
{
    Ring(l, m, r, r, v, 3);
    for (const float b : {a, a + PI / 2})
    {
        l.Line(Polar(m, r, r, b), Polar(m, -r, -r, b), v);
    }
}

inline void WesternZug(Stage& f, float x, float v)
{
    const float o = f.o, zit = 2 + 1.4f * std::sin(o * 1.9f);
    Light &E = f.L(Hue::Eis, 5), &W = f.L(Hue::Weiss, 4), &Bk = f.B(Hue::Grau, 10), &G = f.L(Hue::Gelb, 6), &O = f.L(Hue::Feuer, 7);
    const Tf P{{x, WesternBoden(f, x) + zit}, 1.75f, WesternHang(f, x)};
    Fill(E, P, {{-6, -36}, {44, -36}, {48, -32}, {48, -16}, {-6, -16}}, v * 0.6f, v, &W); // Kessel
    Fill(E, P, {{-34, -52}, {-4, -52}, {-4, -14}, {-34, -14}}, v * 0.6f, v, &W);
    const Shape fenster{{-28, -46}, {-12, -46}, {-12, -34}, {-28, -34}};
    Hole(E, P, fenster);
    Fill(O, P, fenster, v * 0.7f);
    E.Line(P(-38, -53), P(0, -53), v, 5);
    Fill(E, P, {{34, -36}, {31, -52}, {45, -52}, {42, -36}}, v * 0.8f, v, &W);
    Fill(E, P, {{8, -36}, {8, -42}, {18, -42}, {18, -36}}, v * 0.8f, v);
    Fill(E, P, {{48, -15}, {62, 0}, {40, 0}, {40, -15}}, v * 0.5f, v, &W);
    E.Line(P(48, -8), P(54, 0), v, 2);
    G.Poly({P(50, -30), P(110, -48), P(110, 0), P(50, -25)}, v * 0.35f);
    G.Dot(P(50, -28), 9, v);
    constexpr float kRad[4][2] = {{-24, 10}, {0, 10}, {22, 7}, {36, 7}};
    for (const auto& r : kRad)
    {
        WesternRad(W, P(r[0], -r[1]), r[1] * 1.75f, o * 0.6f, v);
    }
    const float kx = 5 * std::cos(o * 0.6f), ky = -10 + 5 * std::sin(o * 0.6f);
    W.Line(P(-24 + kx, ky), P(kx, ky), v, 3); // Kuppelstange
    for (s32 w = 0; w < 2; ++w)               // Waggons voller Beute
    {
        const float wx = x - 138 - 104 * w;
        const Tf Q{{wx, WesternBoden(f, wx) + zit}, 1.75f, WesternHang(f, wx)};
        Fill(E, Q, {{-26, -40}, {26, -40}, {26, -12}, {-26, -12}}, v * 0.5f, v, &W);
        E.Line(Q(26, -14), Q(34, -14), v, 3);
        Fill(G, Q, {{-20, -40}, {-10, -47}, {6, -50}, {18, -44}, {20, -40}}, v * 0.8f, v);
        for (const float rx : {-15.0f, 15.0f})
        {
            Ring(W, Q(rx, -6), 10, 10, v, 3);
        }
    }
    const Vec schlot = P(38, -54);
    for (s32 i = 0; i < 20; ++i) // Dampf
    {
        Rnd q(561, i);
        const float u = Mod(o + q.Range(0, 22), 22) / 22;
        Bk.Dot({schlot.x - 190 * u + q.Range(-8, 8), schlot.y - 60 * std::pow(u, 0.7f)}, 8 + 24 * u, 150 * (1 - u) * v / 245);
    }
    const Vec rad = P(-24, 0);
    Spray(O, rad, Mod(o, 6), 8, static_cast<s32>(o / 6) + 562, rad.y, 3, 7, -PI, -2.2f, 6, 0.3f, 1.8f, v);
}

inline void WesternZugueberfall(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &Bk = f.B(Hue::Grau, 10), &S = f.B(Hue::Ocker, 4), &L = f.B(Hue::Gelb, 14), &G = f.L(Hue::Gelb, 6);
    const float v = f.on * f.out;
    const float ende = f.left + (f.right - f.left + 10) * Ease(t, START, START + 38); // Gleis wird gelegt
    for (float x = f.left + 8; x < ende; x += 19)
    {
        const float y = WesternBoden(f, x);
        S.Line({x, y - 1}, {x - 6, y + 9}, 220 * v, 4);
    }
    for (const float dy : {0.0f, 7.0f})
    {
        const float x1 = std::min(ende, std::max(0.0f, f.left)), x2 = t < LOS ? ende : std::max(x1, std::min(ende, f.MX));
        S.Path({{f.left, dy}, {x1, dy}, {x2, WesternBoden(f, x2) + dy}, {ende, WesternBoden(f, ende) + dy}}, 230 * v, 2);
    }
    // Scheinwerfer naehert sich, die Schienen glitzern schon
    const float licht = Ease(t, START + 2, START + 22) * (1 - Ease(t, LOS - 2, LOS + 6));
    const float kommt = Ease(t, START + 14, LOS);
    if (licht > 0)
    {
        const float hell = licht * (0.55f + 0.45f * kommt) * (0.92f + 0.08f * std::sin(o * 0.9f)), x = f.left - 10;
        L.Poly({{x, -70}, {180, -120}, {180, 6}, {x, -46}}, 95 * hell);
        for (s32 j = 0; j < 3; ++j)
        {
            Bk.Dot({f.left + 10 + 26 * j + 6 * std::sin(o * 0.2f + j), -100.0f - 24 * j + 4 * std::sin(o * 0.13f + 2 * j)}, 18.0f + 5 * j, 90 * hell);
            const float u = Mod(o / 34 + j / 3.0f, 1), g = f.left + (ende - f.left) * u;
            L.Line({g - 16, 0}, {g, 0}, 230 * licht * std::sin(PI * u), 3);
        }
    }
    const float n = 245 * (1 - Ease(t, DRIN + 22, DRIN + 30));
    if (n > 0)
    {
        float x = f.left - 260 + 150 * kommt;
        if (t > LOS) // bei DRIN ist die Lok genau beim Opfer
        {
            x += (f.MX - x) / 0.572f * std::pow(Ease(t, LOS, DRIN + 22), 1.15f);
        }
        if (x > f.left - 120 && x < f.right + 620)
        {
            WesternZug(f, x, n);
        }
    }
    const float hoch = f.Sky(f.FV - 284, 6);
    for (s32 i = 0; i < 26; ++i) // Beute regnet herab
    {
        const float u = t - DRIN - 6 - i;
        if (u >= 0 && u < 40)
        {
            const float y = std::min(f.FV + 1 - (i % 4), hoch + 0.42f * u * u);
            const bool faellt = y < f.FV - 5;
            const float w = faellt ? 5 * std::fabs(std::cos(o * 0.4f + i)) : 5;
            Poly(G, Oval(f.MX + 60 * std::sin(i * 2.4f), y, w, faellt ? 5.0f : 2.0f, 12), 245 * f.out * (1 - Ease(u, 34, 40)));
        }
    }
    const float h = Ease(t, DRIN - 6, DRIN + 2) * (1 - Ease(t, DRIN + 14, DRIN + 34));
    f.look.jerkX = (9 * h * std::sin(o * 1.7f) + 20 * h) * G.Where().dir;
    f.look.jerkY = -34 * h;
}

// ---- 2: Stachelregen ----

inline void WesternKaktus(Stage& f, bool vorn, Vec p, float h, float v, float bluete)
{
    if (h < 3 || v < 4)
    {
        return;
    }
    Light &L = vorn ? f.L(Hue::Gruen, 5) : f.B(Hue::Moos, 6), &H = vorn ? f.L(Hue::Schleim, 3) : f.B(Hue::Gruen, 3), &B = vorn ? f.L(Hue::Pink, 6) : f.B(Hue::Pink, 6);
    const float w = 9 + h * 0.05f;
    const auto ast = [&](std::initializer_list<Vec> punkte, float d) {
        L.Path(punkte, v * 0.8f, d);
        for (const float dx : {-0.28f * d, 0.22f * d}) // Rippen
        {
            Shape q;
            for (const Vec& a : punkte)
            {
                q.push_back({a.x + dx, a.y});
            }
            Line(H, q, v * 0.45f);
        }
    };
    ast({p, {p.x, p.y - h}}, w * 1.5f);
    L.Dot({p.x, p.y - h}, w * 0.72f, v * 0.8f);
    constexpr float kArm[2][3] = {{-1, 0.42f, 0.3f}, {1, 0.58f, 0.26f}};
    for (const auto& a : kArm)
    {
        const float x = p.x + a[0] * w * 1.9f, y = p.y - h * a[1];
        const Vec e{x, y - h * a[2]};
        ast({{p.x, y}, {x, y}, e}, w);
        L.Dot(e, w * 0.48f, v * 0.8f);
    }
    for (s32 j = 0; j < static_cast<s32>(h / 11); ++j)
    {
        const float y = p.y - 8 - 11 * j;
        for (const float sx : {-1.0f, 1.0f})
        {
            H.Line({p.x + sx * (w * 0.7f + 4), y - 2}, {p.x + sx * w * 0.7f, y}, v);
        }
    }
    if (bluete > 0)
    {
        const Vec c{p.x, p.y - h - 7};
        for (s32 k = 0; k < 6; ++k)
        {
            B.Dot(Polar(c, 7 * bluete, 5 * bluete, k * PI / 3 + 0.06f * f.o), 5 * bluete, v);
        }
        f.L(Hue::Gelb, 4).Dot(c, 3.5f * bluete, v);
    }
}

inline void WesternStachelregen(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    Light &H = f.L(Hue::Schleim, 3), &R = f.L(Hue::Pink, 6), &Y = f.L(Hue::Gelb, 4);
    constexpr float kPlatz[6][2] = {{-98, 96}, {-58, 142}, {76, 158}, {122, 112}, {162, 74}, {-124, 58}};
    const float v = 235 * (1 - Ease(t, DRIN + 8, DRIN + 26));
    const float hoch = std::min(1.0f, std::max(0.4f, (-f.top - 14) / 170));
    for (s32 i = 0; i < 6; ++i)
    {
        const float k = Ease(t, START + 3 * i, START + 18 + 3 * i) * (1 + 0.06f * std::sin(o * 0.2f + i));
        const float zit = t < LOS + 16 ? 1.8f * std::sin(o * 2 + i) * Ease(t, LOS - 10, LOS) : 0;
        WesternKaktus(f, i % 2 == 0, {kPlatz[i][0] + zit, 4}, kPlatz[i][1] * hoch * k, v, Ease(t, LOS - 26 + 3 * i, LOS - 12 + 3 * i));
    }
    for (s32 i = 0; i < 64 && t >= LOS; ++i) // Stacheln
    {
        Rnd q(571, i);
        const Vec a{kPlatz[i % 6][0], -kPlatz[i % 6][1] * hoch * q.Range(0.3f, 1)};
        const Vec z{f.MX + q.Range(-20, 18), f.MY + q.Range(-34, 34)};
        const float k = (t - LOS - q.Range(0, 14)) / 14;
        if (k >= 0 && k < 1)
        {
            const Vec c{a.x + std::min(80.0f, 0.22f * f.MX), f.Sky(a.y - 90, 4)}, d{z.x - std::min(120.0f, 0.33f * f.MX), f.Sky(z.y - 110, 4)};
            (i % 3 ? Y : H).Line(Bezier(a, c, d, z, std::max(0.0f, k - 0.07f)), Bezier(a, c, d, z, k), 255, 2);
        }
    }
    Ringe(H, {f.MX, f.MY}, t - DRIN, 16, 230, 2, 1, 5);
    const float g = Ease(t, DRIN + 2, DRIN + 18) * f.out; // Das Opfer wird selbst zum Kaktus
    if (g > 0)
    {
        const Vec m{f.MX - 2, f.MY - 2}, b{f.MX - 4, f.MY - 62};
        for (s32 j = 0; j < 20; ++j)
        {
            const float a = j * 2 * PI / 20 + 0.05f * std::sin(o * 0.3f), r = 38 + 3 * std::sin(o * 0.4f + j), r1 = r + 13 * g;
            Y.Line(Polar(m, r, r * 1.05f, a), Polar(m, r1, r1 * 1.05f, a), 235 * g, 2);
        }
        for (s32 k = 0; k < 7; ++k)
        {
            R.Dot(Polar(b, 12 * g, 8 * g, k * 2 * PI / 7 + 0.04f * o), 8 * g, 230 * g);
        }
        Y.Dot(b, 6 * g, 255 * g);
    }
    if (t >= DRIN - 8 && t < DRIN + 14)
    {
        f.look.jerkX = 3 * std::sin(o * 2.1f);
    }
}

// ---- 3: Kreisende Geier ----

inline void WesternGeier(Stage& f, bool vorn, Vec p, float s, float a, float takt, float v, float schlag)
{
    Light &L = vorn ? f.L(Hue::Ocker, 5) : f.B(Hue::Ocker, 5), &H = vorn ? f.L(Hue::Creme, 4) : f.B(Hue::Creme, 4);
    const Tf P{p, s, a};
    const float w = 7 * std::sin(takt * 0.3f) * schlag;
    for (const float sx : {-1.0f, 1.0f})
    {
        Fill(L, P, {{0, -2}, {sx * 14, -7 - w}, {sx * 30, -4 - 1.6f * w}, {sx * 40, 3 - 1.2f * w}, {sx * 33, 2 - w}, {sx * 31, 7 - w}, {sx * 25, 4 - w}, {sx * 22, 9 - w * 0.6f}, {sx * 15, 5}, {sx * 6, 6}}, v * 0.7f, v, &H);
    }
    Fill(L, P, {{-4, -3}, {4, -3}, {3, 9}, {6, 15}, {-6, 15}, {-3, 9}}, v * 0.9f);
    f.L(Hue::Rosa, 4).Dot(P(0, -8), 3.6f * s, v);
    H.Line(P(-3.5f, -5), P(3.5f, -5), v, 3);
    f.L(Hue::Gelb, 5).Line(P(0, -9), P(2, -13), v, 2);
}

inline void WesternKreisendeGeier(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &O = f.L(Hue::Ocker, 5), &W = f.L(Hue::Creme, 4), &Bk = f.B(Hue::Ocker, 5), &Bo = f.B(Hue::Orange, 16), &Bg = f.B(Hue::Gelb, 10);
    const float v = f.on * (1 - Ease(t, DRIN + 16, DRIN + 36));
    const Vec c{100, f.Sky(-218, 60)};
    Bo.Dot(c, 42, 170 * v);
    Bg.Dot(c, 30, 190 * v);
    for (s32 j = 0; j < 12; ++j)
    {
        const float a = j * PI / 6 + o * 0.015f, r = 62 + 6 * std::sin(o * 0.2f + j);
        Bg.Line(Polar(c, 48, 48, a), Polar(c, r, r, a), 200 * v, 3);
    }
    const float zu = Ease(t, LOS, LOS + 18), hoch = f.Sky(f.FV - 218, 44);
    const Vec abe{80, f.Sky(-218, 44)};
    const Vec mitte = zu > 0 ? Mix(abe, {f.MX - 2, hoch}, zu) : abe;
    for (s32 i = 0; i < 9; ++i)
    {
        const float da = Ease(t, START + 2 * i, START + 14 + 2 * i);
        const float a = i * 2 * PI / 9 + 0.05f * o + 0.0008f * t * t, r = 118 - 50 * zu, ab = LOS + 12 + 2.2f * i;
        const float k = Ease(t, ab, ab + 9), weg = Ease(t, ab + 11, ab + 30);
        const Vec home{mitte.x + r * std::cos(a), mitte.y + r * 0.22f * std::sin(a) - 80 * (1 - da)};
        Vec p = home;
        if (k > 0)
        {
            p = Mix(home, {f.MX + 26 * std::cos(2.4f * i), f.MY - 16 + 20 * std::sin(2.4f * i)}, k);
            p.x += 120 * weg * std::cos(2.4f * i);
            p.y -= 210 * weg;
        }
        const bool vorn = std::sin(a) > 0 || k > 0;
        const float n = 240 * da * (1 - weg);
        if (n > 4)
        {
            WesternGeier(f, vorn, p, vorn ? 1.05f : 0.82f, 0.35f * std::cos(a) * (1 - k), o + 6 * i, n, k > 0 ? 1.3f : 0.35f);
        }
        if (k > 0 && k < 1)
        {
            O.Line(Mix(home, p, 0.3f), p, 130, 3);
        }
    }
    const float g = Ease(t, LOS + 10, DRIN) * (1 - Ease(t, DRIN + 16, DRIN + 30));
    for (s32 i = 0; i < 8 && g > 0; ++i) // Wirbel nach unten
    {
        const float u = Mod(o * 0.05f + i / 8.0f, 1);
        Ring(Bk, {f.MX - 2, hoch + (f.FV - hoch) * u}, 66 - 36 * u, 14 - 7 * u, 170 * g * std::sin(PI * u), 2, o * 0.3f, o * 0.3f + 4.4f);
    }
    for (s32 i = 0; i < 20; ++i) // Federn
    {
        Rnd q(581, i);
        const float u = t - DRIN + 2 - 0.8f * i;
        if (u >= 0 && u < 48)
        {
            const Tf P{{f.MX + q.Range(-70, 70) + 10 * std::sin(u * 0.18f + i), f.MY - 66 + 2.2f * u}, 1, 0.8f * std::sin(u * 0.18f + i)};
            const float n = (1 - u / 48) * f.out;
            Fill(O, P, {{-9, 0}, {-2, -3}, {8, 0}, {-2, 3}}, 215 * n);
            W.Line(P(-9, 0), P(8, 0), 200 * n);
        }
    }
    const float n = Ease(t, DRIN + 24, DRIN + 34) * f.out; // Rinderschaedel
    if (n > 0)
    {
        const Tf P{{f.MX - 3, f.MY - 66 + 2 * std::sin(o * 0.15f)}, 1.35f};
        Fill(W, P, {{-8, -9}, {8, -9}, {9, -2}, {4, 5}, {4, 15}, {-4, 15}, {-4, 5}, {-9, -2}}, 140 * n, 250 * n);
        for (const float sx : {-1.0f, 1.0f})
        {
            W.Path({P(sx * 8, -7), P(sx * 18, -9), P(sx * 23, -18)}, 250 * n, 4);
            Hole(W, P, Oval(sx * 4.5f, -2, 2.4f, 3, 8));
        }
    }
    if (t >= DRIN - 4 && t < DRIN + 16)
    {
        f.look.jerkX = 4 * std::sin(o * 1.5f);
        f.look.jerkY = -3 * std::fabs(std::sin(o));
    }
}

// ---- 4: Geisterherde ----

inline void WesternReiter(Stage& f, float x, float v)
{
    const float t = f.t, o = f.o;
    Light &B = f.L(Hue::Blau, 7), &E = f.L(Hue::Eis, 5), &W = f.L(Hue::Weiss, 4), &G = f.L(Hue::Gelb, 4);
    const float takt = t < DRIN ? o * 1.1f : 4.9f; // nach dem Wurf steht das Pferd
    const Tier pferd = Vier(B, E, {x, WesternBoden(f, x) + 4}, 1.8f, takt, 235 * v, 20, 8, 17, 0.55f);
    const Tf& P = pferd.P;
    const float h = pferd.y;
    Fill(B, P, {{12, h - 4}, {20, h - 20}, {25, h - 24}, {37, h - 15}, {35, h - 11}, {27, h - 13}, {20, h + 2}}, 160 * v, 245 * v, &E);
    for (s32 j = 0; j < 4; ++j)
    {
        E.Line(P(13.0f + 2 * j, h - 7 - 4 * j), P(5.0f + 2 * j, h - 9 - 4 * j + 2 * std::sin(o * 0.6f + j)), 230 * v, 3);
    }
    E.Path({P(-19, h - 3), P(-29, h + 3), P(-31, h + 14)}, 230 * v, 4);
    Fill(B, P, {{-5, h - 7}, {5, h - 7}, {5, h - 23}, {-4, h - 23}}, 190 * v, 250 * v, &E);
    W.Dot(P(1, h - 28), 9, 230 * v);
    Hole(W, P, Oval(3, h - 29, 1.6f, 2, 8));
    E.Line(P(-10, h - 33), P(12, h - 33), 250 * v, 4);
    Fill(E, P, {{-5, h - 33}, {-4, h - 41}, {5, h - 41}, {6, h - 33}}, 230 * v);
    // Lasso kreist ueber dem Hut, fliegt und zieht sich um das Opfer zu
    const Vec hand = P(9, h - 30);
    const float k = Ease(t, LOS + 12, DRIN), locker = 1 - Ease(t, DRIN, DRIN + 12), rx = 34 - 6 * k;
    const Vec m = Mix({hand.x + 10, hand.y - 26}, {f.MX - 2 + f.look.jerkX * B.Where().dir / B.Where().scale, f.MY - 8}, k);
    Ring(G, m, rx, 10, 250 * v, 3, o * 0.5f, o * 0.5f + 6.2f);
    const float weit = std::max(0.0f, m.x - hand.x);
    Line(G, Curve(hand, {hand.x + std::min(40.0f, 0.3f * weit), hand.y - 40 * locker}, {m.x - std::min(60.0f, 0.4f * weit), m.y - 50 * locker}, {m.x - rx * k, m.y}, 16), 240 * v, 2);
}

inline void WesternGeisterherde(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &B = f.L(Hue::Blau, 7), &E = f.L(Hue::Eis, 5), &W = f.L(Hue::Weiss, 4), &Bk = f.B(Hue::Blau, 7), &G = f.L(Hue::Gelb, 4), &Be = f.B(Hue::Eis, 5), &Bt = f.B(Hue::Tief, 14);
    const float h = Ease(t, DRIN, DRIN + 10) * (1 - Ease(t, ENDE - 30, ENDE - 14));
    f.look.jerkX = (-34 * h + 3 * h * std::sin(o * 0.9f)) * B.Where().dir;
    const float breit = f.right - f.left;
    for (s32 i = 0; i < 9; ++i) // Himmel mit gluehenden Wolken
    {
        const float x = f.left - 60 + Mod(i * (breit + 120) / 9 + o * 1.2f, breit + 120);
        Poly(Bt, Oval(x, f.Sky(-266, 8) + 11 * (i % 4), 58, 7), 105 * f.on * f.out);
    }
    const float v = f.on * (1 - Ease(t, LOS + 4, LOS + 24)); // Blaue Flammen fressen sich um Abe
    for (s32 j = 0; j < 16 && v > 0; ++j)
    {
        Flamme(Bk, Be, {-118.0f + 19 * j, 3}, (22.0f + 22 * ((j * 7) % 3)) * v * (0.7f + 0.3f * std::sin(o * 0.4f + j)), 8, o, 190 * v, static_cast<float>(j));
    }
    for (s32 i = 0; i < 12; ++i) // Rinder
    {
        const float x = f.left - 90 - 62 * i + 17 * std::max(0.0f, t - LOS + 30);
        if (x < f.left - 80 || x > f.right + 80)
        {
            continue;
        }
        const bool vorn = i % 2 == 0;
        Light &L = vorn ? B : Bk, &H = vorn ? E : Be, &Horn = vorn ? W : Be;
        const float s = vorn ? 1.45f : 1.15f;
        const Tier rind = Vier(L, H, {x, WesternBoden(f, x) + (vorn ? 5 : -7)}, s, o * 1.25f + 5 * i, 225, 21, 9, 13, 0.6f, WesternHang(f, x));
        const Tf& P = rind.P;
        const float y = rind.y;
        Fill(L, P, {{16, y - 7}, {27, y - 10}, {36, y - 2}, {32, y + 4}, {22, y + 5}}, 150, 235, &H);
        for (const float sx : {-1.0f, 1.0f})
        {
            Horn.Path({P(25, y - 9), P(25 + 7 * sx, y - 14), P(26 + 11 * sx, y - 22)}, 240, 3);
        }
        G.Dot(P(29, y - 5), 1.8f * s, 250);
        for (s32 j = 0; j < 4; ++j)
        {
            Flamme(L, H, P(-16.0f + 9 * j, y - 7), 15 * s, 4 * s, o, 190, static_cast<float>(i + j));
        }
    }
    const float z = Ease(t, LOS, LOS + 8) * (1 - Ease(t, ENDE - 26, ENDE - 10)); // Reiter mit Lasso
    if (z > 0)
    {
        const float ziel = std::max(f.MX - 225, f.left + 50);
        WesternReiter(f, f.left - 100 + (ziel - 60 - f.left + 100) * Ease(t, LOS - 6, LOS + 14) + 60 * Ease(t, LOS + 12, DRIN + 6), z);
    }
    const float staub = Ease(t, LOS - 20, LOS) * (1 - Ease(t, DRIN + 14, DRIN + 34));
    for (s32 i = 0; i < 26 && staub > 0; ++i) // Staub
    {
        Rnd q(592, i);
        const float u = Mod(o + q.Range(0, 28), 28) / 28, x = q.Range(f.left, f.right);
        Bk.Dot({x, WesternBoden(f, x) - 26 * u}, 6 + 12 * u, 85 * (1 - u) * staub);
    }
}

inline void DrawWestern(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            WesternHighNoon(f);
            break;
        case 1:
            WesternZugueberfall(f);
            break;
        case 2:
            WesternStachelregen(f);
            break;
        case 3:
            WesternKreisendeGeier(f);
            break;
        default:
            WesternGeisterherde(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
