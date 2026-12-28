#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Garten. Vorlage: sprite-tool/chant_themes_6.py.
namespace Netplay {
namespace Chant {

// ---- 0: Hexenring ----

inline void GartenPilz(Light& l, Light& w, Vec p, float s, float v, s32 n, float o)
{
    if (s < 0.05f || v <= 0)
    {
        return;
    }
    const Tf P{p, s, 0.04f * std::sin(o * 0.12f + n)};
    Fill(w, P, {{-4, 0}, {-3, -14}, {3, -14}, {4, 0}}, v * 0.28f, v * 0.8f);
    Shape hut = Oval(0, -14, 14, 13, 16, PI, 2 * PI);
    hut.push_back({9, -11});
    hut.push_back({-9, -11});
    Fill(l, P, hut, v * 0.75f, v);
    constexpr float kTupfen[4][3] = {{-6, -20, 2.4f}, {3, -23, 2.8f}, {8, -17, 1.9f}, {-1, -16, 1.6f}};
    for (const auto& c : kTupfen)
    {
        Hole(l, P, Oval(c[0], c[1], c[2], c[2] * 0.9f, 10));
        w.Dot(P(c[0], c[1]), c[2] * s * 0.9f, v);
    }
}

inline void GartenHexenring(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    constexpr Hue kHut[4] = {Hue::Rot, Hue::Lila, Hue::Tuerkis, Hue::Orange};
    constexpr Hue kSpore[4] = {Hue::Pink, Hue::Tuerkis, Hue::Gelb, Hue::Lila};
    Light &W = f.L(Hue::Weiss, 4), &BW = f.B(Hue::Creme, 4);
    const float v = f.on * (1 - Ease(t, LOS + 14, LOS + 34));
    if (v > 0)
    {
        Poly(f.B(Hue::Gruen, 14), Oval(18, 3, 124 * f.on, 11), 110 * v);
    }
    for (s32 i = 0; i < 14 && v > 0; ++i) // Ring um Abe
    {
        const float a = i * 2 * PI / 14;
        const bool vorn = std::sin(a) > 0;
        const float k = Ease(t, START + 3 * i, START + 12 + 3 * i);
        const float puls = 1 + 0.2f * std::pow(std::max(0.0f, std::sin(o * 0.2f - i * 0.45f)), 6.0f);
        const float s = (1.05f + 0.45f * (i % 3)) * k * puls * (vorn ? 1.1f : 0.9f);
        GartenPilz(vorn ? f.L(kHut[i % 4], 6) : f.B(kHut[i % 4], 6), vorn ? W : BW, {18 + 122 * std::cos(a), 4 + 9 * std::sin(a)}, s, 230 * v, i, o);
    }
    for (s32 i = 0; i < 60; ++i) // Sporen: erst Kreis, dann Wolke zum Opfer
    {
        Rnd q(801, i);
        const float a = o * 0.07f + i * 2.4f, r = q.Range(34, 128);
        Vec p{18 + r * std::cos(a), f.Sky(-26 - 150 * q.Range(0, 1) + 0.2f * r * std::sin(a), 4)};
        const float ab = LOS + q.Range(0, 11), an = DRIN + q.Range(-6, 8);
        const float zu = Ease(t, ab, an);
        if (zu > 0)
        {
            const float b = o * 0.1f + i, rx = q.Range(12, 68), ry = q.Range(8, 52);
            p = Mix(p, {f.MX - 2 + rx * std::cos(b), f.MY - 6 + ry * std::sin(b)}, zu);
            p.y = f.Sky(p.y - 60 * std::sin(PI * zu), 4);
        }
        f.L(kSpore[i % 4], 6).Dot(p, 2.4f + 1.3f * std::sin(o * 0.25f + i), 225 * Ease(t, START + 6, START + 34) * f.out);
    }
    // Hut waechst dem Opfer ueber den Kopf, kleine Pilze ringsum
    const float g = Ease(t, DRIN + 2, DRIN + 18) * f.out;
    if (g > 0)
    {
        Light& R = f.L(Hue::Rot, 7);
        const Tf P{{f.MX - 3, f.MY - 30 + 3 * std::sin(o * 0.15f)}, 1, 0.05f * std::sin(o * 0.2f)};
        Shape hut = Oval(0, 0, 58 * g, 50 * g, 22, PI, 2 * PI);
        hut.push_back({40 * g, 9});
        hut.push_back({0, 13});
        hut.push_back({-40 * g, 9});
        Fill(R, P, hut, 125 * g, 245 * g, &W);
        constexpr float kTupfen[4][3] = {{-28, -19, 7}, {4, -34, 9}, {32, -16, 6}, {-6, -11, 5}};
        for (const auto& c : kTupfen)
        {
            Hole(R, P, Oval(c[0] * g, c[1] * g, c[2] * g, c[2] * 0.85f * g, 14));
            W.Dot(P(c[0] * g, c[1] * g), c[2] * g * 0.9f, 215 * g);
        }
        for (s32 i = 0; i < 7; ++i)
        {
            GartenPilz(f.L(kHut[(i + 1) % 4], 6), W, {f.MX - 66 + 21 * i, f.FV + 5}, (0.8f + 0.4f * (i % 2)) * Ease(t, DRIN + 8 + 2 * i, DRIN + 18 + 2 * i) * f.out, 230, i, o);
        }
    }
    Ringe(f.L(Hue::Tuerkis, 7), {f.MX, f.FV}, t - DRIN, 22, 220, 2, 0.2f, 5);
    f.look.jerkX = 3 * std::sin(o * 0.3f) * Ease(t, DRIN, DRIN + 10) * (1 - Ease(t, ENDE - 24, ENDE - 8));
}

// ---- 1: Zwergenaufstand ----

inline void GartenZwerg(Stage& f, Vec p, float s, float v, s32 n, bool vorn, float flip, bool graben)
{
    constexpr Hue kFarbe[5] = {Hue::Rot, Hue::Blau, Hue::Gruen, Hue::Orange, Hue::Lila};
    const float o = f.o;
    const auto ebene = [&](Hue h, float blur) -> Light& { return vorn ? f.L(h, blur) : f.B(h, blur); };
    Light &K = ebene(kFarbe[(n * 3 + 1) % 5], 5), &M = ebene(kFarbe[n % 5], 5), &W = ebene(Hue::Weiss, 3), &S = ebene(Hue::Ocker, 4);
    const Tf P = Figur(K, W, p, s, o + 2 * n, v, graben ? 0.15f : 0.55f, flip, 4.5f, 3);
    Fill(M, P, {{-6, -30}, {7, -30}, {-3 + 1.5f * std::sin(o * 0.4f + n), -50}}, v * 0.9f, v);
    Fill(W, P, {{-2, -28}, {6, -28}, {7, -20}, {3, -13}, {-2, -20}}, v * (graben ? 0.35f : 0.85f));
    const float a = -0.7f + (graben ? 0.9f * std::max(0.0f, std::sin(o * 0.5f + n)) : 0.12f * std::sin(o * 0.55f + n));
    const float c = std::cos(a), d = std::sin(a);
    S.Line(P(-3, -17), P(-3 + 24 * c, -17 + 24 * d), v, 2);
    Fill(ebene(Hue::Grau, 4), P, {{-6 + 22 * c, -20 + 22 * d}, {-3 + 31 * c, -19 + 31 * d}, {1 + 24 * c, -13 + 24 * d}}, v);
}

inline void GartenZwergenaufstand(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    const float weg = Ease(t, ENDE - 26, ENDE - 8);
    for (s32 i = 0; i < 17; ++i) // Zwerge schluepfen aus Erdloechern rund um Abe
    {
        const bool vorn = i % 3 != 0;
        const float x0 = -118 + 15.5f * i, t0 = START + 3.0f * ((i * 7) % 17);
        const float k = Ease(t, t0, t0 + 10);
        if (k <= 0)
        {
            continue;
        }
        const float ab = LOS + 0.9f * (16 - i), an = ab + 22; // erst ab LOS ist das Opfer bekannt
        const float seite = i % 2 ? -1.0f : 1.0f;
        float x = x0, y = 5.0f - (vorn ? 0 : 8), flip = 1;
        if (t > ab)
        {
            const float ziel = f.MX - 2 + seite * (40 + 10 * (i / 2 % 5));
            const float m = std::min(1.0f, (t - ab) / 22);
            x = x0 + (ziel - x0) * m;
            y += f.FV * m; // auch die Zwerge vor dem Opfer stehen auf seinem Boden
            flip = ziel < x0 ? -1.0f : 1.0f;
        }
        const float s = vorn ? 1.15f : 0.95f;
        const float loch = 200 * (1 - Ease(t, LOS, LOS + 20));
        if (loch > 0)
        {
            Poly(f.B(Hue::Braun, 5), Oval(x0, 4, 13 * k, 4), loch);
        }
        if (t < an)
        {
            const float huepf = 11 * std::fabs(std::sin(o * 0.25f + i)) * (1 - Ease(t, LOS - 6, LOS)) * Ease(t, t0 + 10, t0 + 14);
            GartenZwerg(f, {x, y - huepf}, s * k, 175 * k, i, vorn, flip, false);
        }
        else if (weg < 1)
        {
            const float v = 175 - 80 * Ease(t, an, an + 6);
            GartenZwerg(f, {x + seite * 260 * std::pow(weg, 1.5f), y - 3 * (i / 2 % 2)}, s, v * (1 - weg), i, vorn, weg > 0 ? seite : -seite, weg <= 0);
        }
    }
    Light &O = f.L(Hue::Ocker, 6), &B = f.L(Hue::Braun, 6);
    const float wurf = Ease(t, DRIN - 6, DRIN - 2) * (1 - Ease(t, ENDE - 34, ENDE - 28));
    for (s32 i = 0; i < 40 && wurf > 0; ++i) // Erde fliegt
    {
        Rnd q(811, i);
        const float u = Mod(o + q.Range(0, 18), 18), sx = i % 2 ? -1.0f : 1.0f;
        const float x = f.MX + sx * (56 - 4.4f * u * q.Range(0.6f, 1.1f)), y = f.FV - 9 - 7 * u * q.Range(0.7f, 1) + 0.33f * u * u;
        O.Dot({x, y}, q.Range(1.6f, 3.6f), 220 * wurf);
    }
    const float g = Ease(t, DRIN - 2, DRIN + 30), r = 1 - weg;
    if (g > 0 && r > 0) // der Huegel waechst
    {
        Shape h;
        for (s32 j = 0; j < 26; ++j)
        {
            const float a = 0.001f + (PI - 0.002f) * j / 25;
            h.push_back({f.MX - 2 + 66 * std::cos(a) * (1 + 0.03f * std::sin(9 * a)), f.FV + 6 - (74 + 4 * std::sin(7 * a)) * g * r * std::pow(std::max(0.0f, std::sin(a)), 0.8f)});
        }
        Poly(B, h, 150 * r);
        Line(O, h, 215 * r, 2);
        for (s32 i = 0; i < 26; ++i)
        {
            Rnd q(812, i);
            const float a = q.Range(0.2f, 2.9f), d = q.Range(0.1f, 0.9f);
            O.Dot({f.MX - 2 + 62 * d * std::cos(a), f.FV + 2 - 68 * g * r * d * std::sin(a)}, q.Range(1.4f, 3), 150 * r);
        }
        const float s = Ease(t, DRIN + 28, DRIN + 36) * r; // Blume obendrauf
        if (s > 0)
        {
            Light& Gr = f.L(Hue::Gruen, 4);
            const Vec p{f.MX - 2, f.FV - 66 * g * r};
            Gr.Line(p, {p.x, p.y - 30 * s}, 245 * s, 3);
            Blatt(Gr, f.L(Hue::Schleim, 3), {p.x, p.y - 9}, 0.5f * s, -0.5f, 230 * s);
            const Vec c{p.x, p.y - 34 * s};
            for (s32 j = 0; j < 7; ++j)
            {
                f.L(Hue::Pink, 5).Dot(Polar(c, 9 * s, 9 * s, j * 2 * PI / 7 + 0.05f * o), 6 * s, 215 * s);
            }
            f.L(Hue::Gelb, 5).Dot(c, 5 * s, 250 * s);
        }
    }
    f.look.jerkY = 30 * Ease(t, DRIN, DRIN + 28) * (1 - Ease(t, ENDE - 26, ENDE - 12));
}

// ---- 2: Honigwabe ----

inline void GartenBiene(Stage& f, Vec p, float s, float v, s32 n, float flip, bool vorn)
{
    Light &G = vorn ? f.L(Hue::Gelb, 4) : f.B(Hue::Gelb, 4), &W = vorn ? f.L(Hue::Eis, 4) : f.B(Hue::Eis, 4);
    const Tf P{p, s, 0.2f * std::sin(f.o * 0.3f + n), flip};
    Fill(G, P, Oval(0, 0, 8, 5, 14), v);
    for (const float x : {-4.0f, 0.0f, 4.0f})
    {
        Hole(G, P, {{x - 1, -5}, {x + 0.8f, -5}, {x + 0.8f, 5}, {x - 1, 5}});
    }
    const float h = (static_cast<s32>(f.o) + n) % 2 ? 5.0f : 9.0f;
    W.Poly({P(-1, -4), P(-6, -4 - h), P(0, -6 - h)}, v * 0.75f);
    W.Poly({P(1, -4), P(2, -6 - h), P(7, -3 - h)}, v * 0.75f);
}

inline void GartenWabe(Light& l, Light& h, Vec c, float r, float k, float fuell, float v)
{
    if (k <= 0 || v <= 0)
    {
        return;
    }
    Closed(l, Oval(c.x, c.y, r * k, r * k, 6, PI / 6, PI / 6 + 2 * PI), v * k, 3);
    if (fuell > 0)
    {
        Shape q = Oval(c.x, c.y, r * 0.84f, r * 0.84f, 6, PI / 6, PI / 6 + 2 * PI);
        for (Vec& p : q)
        {
            p.y = std::max(p.y, c.y + r - 2 * r * fuell);
        }
        Poly(h, q, 125 * v / 255 * fuell);
    }
}

inline void GartenHonigwabe(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gold, 6), &W = f.L(Hue::Weiss, 4), &BO = f.B(Hue::Orange, 6), &BG = f.B(Hue::Gold, 7);
    const float rest = 1 - Ease(t, LOS + 12, LOS + 32), r = 19;
    const Vec m{28, f.Sky(-112, 100)};
    for (s32 a = -4; a < 5 && rest > 0; ++a) // Wabenwand hinter Abe
    {
        for (s32 b = -3; b < 4; ++b)
        {
            const float dx = a * r * 1.76f + ((b + 4) % 2) * r * 0.88f, dy = b * r * 1.52f, d = std::sqrt(dx * dx + dy * dy);
            if (d > 128 || m.y + dy > -8)
            {
                continue;
            }
            const float t0 = START + 26 + 9.0f * ((a * 5 + b * 3 + 40) % 4);
            GartenWabe(BO, BG, {m.x + dx, m.y + dy}, r, Ease(t, START + d * 0.28f, START + 10 + d * 0.28f), Ease(t, t0, t0 + 24) * ((a + 2 * b + 30) % 3 ? 1.0f : 0.4f), 235 * rest);
        }
    }
    for (s32 i = 0; i < 9 && rest > 0; ++i) // Honig tropft
    {
        Rnd q(821, i);
        const float u = Mod(o + q.Range(0, 44), 44) / 44, x = -70.0f + 25 * i;
        BG.Line({x, -60}, {x, -60 + 52 * u}, 200 * rest * f.on, 3);
        BG.Dot({x, -60 + 52 * u}, 4.5f, 235 * rest * f.on);
    }
    for (s32 i = 0; i < 26; ++i) // Bienen: erst Kreise, dann Schwarm, dann Bau um das Opfer
    {
        const float a = o * (0.11f + 0.03f * (i % 3)) + i * 1.9f, b = o * 0.15f + i * 0.9f;
        const float zu = Ease(t, LOS + 0.5f * i, LOS + 22 + 0.5f * i);
        Vec p{22 + (50 + 3 * i) * std::cos(a), f.Sky(-92, 74) + (26 + 1.6f * i) * std::sin(a) + 6 * std::sin(o * 0.5f + i)};
        if (zu > 0)
        {
            const Vec z{f.MX - 2 + (62 + 8 * (i % 3)) * std::cos(b), f.MY - 6 + 44 * std::sin(b * 1.3f) + 5 * std::sin(o * 0.6f + i)};
            const float bogen = std::sin(PI * zu);
            p = Mix(p, z, zu);
            p.y = f.Sky(p.y - 70 * bogen, 6) + 9 * std::sin(o * 0.4f + 2 * i) * bogen;
        }
        const bool flug = zu > 0 && zu < 1;
        const float kreis = std::sin(zu > 0 ? b : a);
        const float k = Ease(t, START + 1.6f * i, START + 10 + 1.6f * i) * f.out;
        if (k > 0)
        {
            GartenBiene(f, p, 1.1f, 235 * k, i, flug || kreis < 0 ? 1.0f : -1.0f, flug || kreis > 0);
        }
    }
    s32 n = 0;
    for (s32 b = -2; b < 3 && t > DRIN - 3; ++b)
    {
        for (s32 a = -2; a < 3; ++a)
        {
            const float dx = a * 33.4f + ((b + 2) % 2) * 16.7f - 8;
            if (std::fabs(dx) > 62)
            {
                continue;
            }
            const float t0 = DRIN - 2 + 2.4f * ((n * 7) % 19);
            GartenWabe(O, G, {f.MX - 2 + dx, f.MY - 4 + b * 28.9f}, r, Ease(t, t0, t0 + 6) * f.out, Ease(t, t0 + 10, t0 + 30) * f.out, 240);
            ++n;
        }
    }
    const float s = std::max(0.0f, std::sin((t - DRIN - 30) * 0.12f)) * Ease(t, DRIN + 30, DRIN + 36) * f.out;
    if (s > 0) // Glanz
    {
        W.Line({f.MX - 58 + 90 * s, f.MY - 60}, {f.MX - 82 + 90 * s, f.MY + 40}, 150 * s, 5);
    }
    if (t >= DRIN && t < DRIN + 18)
    {
        f.look.jerkX = 3 * std::sin(o * 1.6f);
    }
}

// ---- 3: Spirale ----

// Schneckenhaus: von innen nach aussen breiter, mit Rippen. teile = Stuecke der ganzen Windung (gerade Zahl)
inline void GartenHaus(Light& l, Light& h, Vec c, float r, float dreh, float v, float bau = 1, float wd = 3.2f, s32 teile = 90)
{
    if (r < 1 || v <= 0)
    {
        return;
    }
    const s32 n = static_cast<s32>(teile * bau);
    Shape p;
    for (s32 j = 0; j <= n; ++j)
    {
        const float u = static_cast<float>(j) / teile, q = r * std::pow(u, 1.5f);
        p.push_back(Polar(c, q, q, dreh + wd * 2 * PI * (1 - u)));
    }
    for (s32 j = 0; j < n; ++j)
    {
        const float u = static_cast<float>(j / 2 * 2) / teile;
        l.Line(p[j], p[j + 1], v * (0.55f + 0.45f * u), 2 + r * 0.15f * std::pow(u, 1.3f));
    }
    Line(h, p, v, 1);
    for (s32 j = 24; j < n && r > 20; j += 5)
    {
        const float a = std::atan2(p[j].y - c.y, p[j].x - c.x), q = r * 0.11f * j / teile;
        h.Line(Polar(p[j], -q, -q, a), Polar(p[j], q, q, a), v * 0.8f);
    }
}

inline void GartenSpirale(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &V = f.L(Hue::Lila, 6), &R = f.L(Hue::Rosa, 5), &W = f.L(Hue::Weiss, 4), &S = f.L(Hue::Tuerkis, 7);
    const Vec c0{36, f.Sky(-118, 104)};
    const float ab = 1 - Ease(t, LOS + 2, LOS + 16), w = 220 * f.on * ab;
    if (ab > 0)
    {
        GartenHaus(f.B(Hue::Orange, 7), f.B(Hue::Gelb, 4), c0, 108 * Ease(t, START, START + 46), -o * 0.03f, 225 * f.on * ab, Ease(t, START, START + 40));
    }
    for (s32 i = 0; i < 4 && w > 0; ++i) // Kleine Schnecken kriechen los
    {
        const Tf P{{-100 + 58 * i + 0.3f * t, 5}, 1.05f};
        const float zieh = 1.2f * std::sin(o * 0.15f + i);
        Fill(V, P, {{-16 - zieh, 0}, {14 + zieh, 0}, {19 + zieh, -8}, {14, -13}, {9, -5}, {-10, -4}}, w * 0.8f, w, &R);
        for (const float d : {0.0f, 5.0f})
        {
            const float y = -20 + std::sin(o * 0.2f + i);
            R.Line(P(15 + d * 0.5f, -12), P(17 + d, y), w);
            W.Dot(P(17 + d, y - 1), 1.7f, w);
        }
        GartenHaus(f.L(Hue::Orange, 5), f.L(Hue::Gelb, 3), P(-2, -12), 11, 0.4f, w, 1, 2, 40);
    }
    const float dreh = o * 0.1f + std::min(t, DRIN) * 0.23f; // im Flug schnell, danach langsam, ohne Sprung
    const float k = (t - LOS) / (DRIN - LOS);
    if (k >= 0 && k < 1.02f) // eine grosse zieht die Bahn
    {
        const float e = Ease(k, 0, 1);
        const auto bahn = [&](float u) { return Bezier(c0, {f.MX * 0.44f, f.Sky(-264, 30)}, {f.MX * 0.69f, f.Sky(f.FV - 204, 30)}, {f.MX - 2, f.MY - 4}, u); };
        GartenHaus(V, W, bahn(e), 60 - 6 * std::sin(PI * e), dreh, 235 * Ease(t, LOS, LOS + 4));
        for (s32 j = 0; j < 20; ++j) // Glitzerschleim
        {
            const float u = e - 0.03f * j;
            if (u > 0)
            {
                const Vec p = bahn(u);
                S.Dot({p.x, p.y + 34 * std::sin(j * 1.7f)}, 3.4f, 190 * (1 - j / 20.0f));
            }
        }
    }
    // Dreht sich langsam um das Opfer zu, saugt es ein
    const float g = Ease(t, DRIN - 2, DRIN + 10) * (1 - Ease(t, ENDE - 14, ENDE - 3));
    if (g > 0)
    {
        const Vec c{f.MX - 2, f.MY - 4};
        const float r = 60 + 14 * Ease(t, DRIN, ENDE - 30) - 40 * Ease(t, ENDE - 26, ENDE - 6);
        GartenHaus(V, W, c, r, dreh, 205 * g);
        for (s32 i = 0; i < 26; ++i)
        {
            Rnd q(831, i);
            const float u = 1 - Mod(o * 0.017f + q.Range(0, 1), 1);
            (i % 2 ? S : R).Dot(Polar(c, 108 * u, 92 * u, o * 0.08f + i * 2.4f + 5 * (1 - u)), 1.4f + 2 * u, 225 * g * std::sin(PI * u));
        }
    }
    const float h = Ease(t, DRIN, DRIN + 16) * (1 - Ease(t, ENDE - 22, ENDE - 8));
    f.look.jerkX = 9 * h * std::cos(o * 0.1f);
    f.look.jerkY = -12 * h + 8 * h * std::sin(o * 0.1f);
}

// ---- 4: Kornfeld ----

inline void GartenKornfeld(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.65f);
    Light &G = f.L(Hue::Gold, 5), &BG = f.B(Hue::Gold, 5), &R = f.B(Hue::Rot, 16), &Y = f.B(Hue::Gelb, 14), &O = f.L(Hue::Orange, 6);
    const float v = f.on * (1 - Ease(t, LOS + 20, LOS + 42)), rot = Ease(t, START + 26, LOS - 6);
    if (v > 0) // Mond faerbt sich rot
    {
        const Vec m{78, f.Sky(-172, 50) + 30 * (1 - f.on)};
        Y.Dot(m, 44, 170 * v * (1 - rot));
        R.Dot(m, 44, 235 * v * rot);
        constexpr float kKrater[3][3] = {{-14, -9, 9}, {13, 8, 12}, {8, -20, 6}};
        for (const auto& c : kKrater)
        {
            const Shape rund = Oval(m.x + c[0], m.y + c[1], c[2], c[2]);
            PolyOver(R, rund, 110 * v * rot);
            PolyOver(Y, rund, 110 * v * (1 - rot));
        }
    }
    for (s32 i = 0; i < 46 && v > 0; ++i) // Wogendes Korn vor und hinter Abe
    {
        Rnd q(841, i);
        const bool vorn = i % 3 == 0;
        const float x = -134 + 6.6f * i;
        const float h = (vorn ? q.Range(36, 52) : q.Range(62, 88)) * Ease(t, START + 0.4f * i, START + 26 + 0.4f * i) * (1 - Ease(t, LOS + 18, LOS + 38));
        if (h < 6)
        {
            continue;
        }
        Light& l = vorn ? G : BG;
        const float w = (9 * std::sin(o * 0.13f - x * 0.03f) + 3 * std::sin(o * 0.31f + x)) * h / 80;
        l.Path({{x, 6}, {x + w * 0.4f, 6 - h * 0.6f}, {x + w, 6 - h}}, 190 * v, 2);
        for (s32 j = 0; j < 4; ++j)
        {
            const Vec a{x + w * (1 - 0.06f * j), 6 - h + 5 * j};
            l.Line(a, {a.x - 5, a.y - 5}, 230 * v, 2);
            l.Line(a, {a.x + 5, a.y - 5}, 230 * v, 2);
        }
    }
    for (s32 i = 0; i < 6; ++i) // Augen im Feld
    {
        const float k = std::max(0.0f, std::sin(o * 0.1f + i * 1.9f)) * rot * v;
        if (k > 0)
        {
            const Vec p{-96.0f + 44 * i, -40.0f - 9 * (i % 3)};
            f.L(Hue::Rot, 5).Dot(p, 2.2f, 255 * k);
            f.L(Hue::Rot, 5).Dot({p.x + 8, p.y}, 2.2f, 255 * k);
        }
    }
    for (s32 i = 0; i < 19; ++i) // Kraehen steigen auf, kreisen ueber dem Feld, stuerzen sich auf das Opfer
    {
        const float t0 = START + 32 + 1.3f * i, auf = Ease(t, t0, t0 + 18);
        if (auf <= 0)
        {
            continue;
        }
        const float b = o * 0.16f + i * 2 * PI / 19;
        const float ab = LOS + 0.6f * i, k = Ease(t, ab, ab + 22), weg = Ease(t, ENDE - 34 + i, ENDE - 14 + i);
        Vec p = Mix({-90.0f + 12 * i, -30}, {30 + (74 + 12 * (i % 3)) * std::cos(b), f.Sky(-150.0f - 18 * (i % 4), 24) + 14 * std::sin(b)}, auf);
        if (k > 0)
        {
            const Vec z{f.MX - 2 + (54 + 11 * (i % 3)) * std::cos(b), f.MY - 18 - 24 * (i % 3) + 14 * std::sin(b)};
            p = Bezier(p, {f.MX * 0.3f, f.Sky(-270.0f + 7 * (i % 5), 16)}, {f.MX * 0.62f, f.Sky(f.FV - 270 + 11 * (i % 6), 16)}, z, k);
            p.x += 90 * weg * std::cos(b);
            p.y -= 210 * weg;
        }
        const bool flug = (k > 0 && k < 1) || auf < 1;
        const float hin = flug || std::sin(b) < 0 ? 1.0f : -1.0f;
        const bool vorn = flug || std::sin(b) > 0;
        const float hell = Ease(auf, 0, 0.15f) * (1 - weg);
        if (hell > 0)
        {
            Vogel(vorn ? f.L(Hue::Blau, 4) : f.B(Hue::Tief, 4), p, 1.2f, o * 1.2f + 4 * i, 225 * hell, k > 0.5f && k < 1 ? 0.25f : 0, hin, 7);
            if (vorn)
            {
                O.Dot({p.x + 10.8f * hin, p.y - 3}, 1.5f, 255 * hell);
            }
        }
    }
    // Vogelscheuchen-Kreuz mit Hut hinter dem Opfer, Stroh ueberall
    const float g = Ease(t, DRIN + 4, DRIN + 20) * f.out, mx = f.MX - 3;
    if (g > 0)
    {
        Light& H = f.B(Hue::Ocker, 5);
        H.Line({mx, f.FV + 5}, {mx, f.FV + 5 - 132 * g}, 230 * g, 6);
        H.Line({f.MX - 58, f.MY - 24}, {f.MX + 52, f.MY - 24}, 230 * g, 5);
        for (const float sx : {-1.0f, 1.0f})
        {
            for (s32 j = 0; j < 6; ++j)
            {
                G.Line({mx + 54 * sx, f.MY - 24}, {mx + (66 + 3 * (j % 2)) * sx, f.MY - 38 + 6 * j + 2 * std::sin(o * 0.3f + j)}, 235 * g, 2);
            }
        }
        Fill(O, {{mx, f.MY - 68}, 1.35f, 0.08f * std::sin(o * 0.15f)}, {{-24, 0}, {-10, -5}, {-6, -21}, {7, -19}, {10, -5}, {24, 0}, {0, 4}}, 130 * g, 240 * g, &G);
    }
    for (s32 i = 0; i < 28; ++i)
    {
        Rnd q(843, i);
        const float u = t - DRIN + 2 - 0.5f * i;
        if (u >= 0 && u < 44)
        {
            const float a = q.Range(0, 6) + u * 0.1f;
            const Vec p{f.MX + q.Range(-4, 4) * u, f.MY - 10 - q.Range(1, 5) * u + 0.12f * u * u};
            G.Line(Polar(p, -6, -6, a), Polar(p, 6, 6, a), 225 * (1 - u / 44), 2);
        }
    }
    if (t >= DRIN - 2 && t < DRIN + 20)
    {
        f.look.jerkX = 3 * std::sin(o * 1.4f);
    }
}

inline void DrawGarten(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            GartenHexenring(f);
            break;
        case 1:
            GartenZwergenaufstand(f);
            break;
        case 2:
            GartenHonigwabe(f);
            break;
        case 3:
            GartenSpirale(f);
            break;
        default:
            GartenKornfeld(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
