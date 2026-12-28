#pragma once

#include "ChantStage.hpp"

// COOP: Chant-Effekte des Themes Halloween. Vorlage: sprite-tool/chant_themes.py und chant_themes_mehr.py.
namespace Netplay {
namespace Chant {

// Rest wie % in Python, nie negativ
inline float HwMod(float a, float n)
{
    return a - n * std::floor(a / n);
}

// Wie weit die Strecke span zum Opfer an die der Vorlage (full) heranreicht: staucht Boegen, negativ = rueckwaerts
inline float HwReach(float span, float full)
{
    return std::min(1.0f, std::max(-1.0f, span / full));
}

// Bogenhoehe dazu: nah am Opfer flacher
inline float HwArch(float reach)
{
    return 0.45f + 0.55f * std::fabs(reach);
}

// ---- 0: Kuerbisspuk ----

// Kuerbislaterne aus Licht: b = Schale, g = Gesicht. gape = Maul auf.
inline void HwLantern(Light& b, Light& g, Vec p, float s, float v, float gape, float lean)
{
    const Tf P{p, s, lean};
    const float tall = 9 + 3.5f * gape;
    const float rib[3] = {12, 8.4f, 4}, shade[3] = {0.22f, 0.16f, 0.12f};
    for (s32 i = 0; i < 3; ++i)
    {
        PolyOver(b, Map(P, Oval(0, 2 * gape, rib[i], tall, 24)), v * shade[i]);
    }
    for (const float r : rib)
    {
        Closed(b, Map(P, Oval(0, 2 * gape, r, tall, 24)), v * 0.55f);
    }
    Line(b, {P(0, -tall + 2 * gape), P(1, -tall - 3), P(4, -tall - 5)}, v * 0.8f, std::max(1.0f, s * 1.8f));
    for (const float sx : {-1.0f, 1.0f})
    {
        g.Poly({P(sx * 2, -1), P(sx * 7.5f, -1), P(sx * 5.8f, -5.5f)}, v);
    }
    g.Poly({P(-1, 1.6f), P(1, 1.6f), P(0, -0.4f)}, v);
    const float o = 2.4f + 6 * gape;
    g.Poly({P(-8, 2.4f), P(-5, 4), P(-3.6f, 3), P(-2, 4.4f), P(0, 4.6f), P(2, 4.4f), P(3.6f, 3), P(5, 4), P(8, 2.4f),
            P(5.5f, 4.2f + o * 0.7f), P(3, 4.6f + o), P(1.6f, 3.4f + o), P(0, 4.8f + o), P(-1.6f, 3.4f + o), P(-3, 4.6f + o), P(-5.5f, 4.2f + o * 0.7f)}, v);
}

inline void HwBat(Light& l, Vec p, bool right, float o, float s, float v)
{
    const Tf P{p, s, 0, right ? 1.0f : -1.0f};
    const float y = -5 * std::sin(o * 1.3f);
    l.Poly({P(-2, -2), P(-1, -4), P(0, -2), P(1, -4), P(2, -2), P(1.5f, 3), P(-1.5f, 3)}, v);
    for (const float sx : {-1.0f, 1.0f})
    {
        l.Poly({P(sx, -1), P(sx * 6, y - 1), P(sx * 12, y * 0.5f + 1), P(sx * 9, y * 0.4f + 2), P(sx * 7, y * 0.3f + 4), P(sx * 4, 1.5f), P(sx, 2)}, v);
    }
}

inline void HwKuerbis(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light& fog = f.Custom(100, {0, 0, 0}, {56, 22, 92}, 14, 1.8f, false); // lila Bodennebel
    Light& B = f.Custom(101, {150, 62, 10}, {70, 22, 2}, 6, 1.6f, false);
    Light& N = f.Custom(102, {150, 84, 220}, {52, 16, 110}, 5, 1.6f, true);
    Light& F = f.Custom(103, {255, 120, 24}, {140, 46, 4}, 7, 1.7f, true);
    Light& G = f.Custom(104, {255, 226, 110}, {170, 80, 6}, 5, 1.8f, true);

    float v = Ease(t, START, START + 40) * (1 - Ease(t, DRIN + 10, DRIN + 40));
    for (s32 n = 0; n < 5; ++n)
    {
        Poly(fog, Oval(-60 + 45.0f * n + 16 * std::sin(o * 0.06f + n), -2, 50, 10), 150 * v);
    }
    // Laternen steigen aus dem Boden, kreisen und sammeln sich vor Abe
    const Vec meet{62, f.Sky(-86, 40)};
    for (s32 i = 0; i < 5; ++i)
    {
        const float a = i * 2 * PI / 5 + o * 0.055f, z = std::sin(a);
        const float rise = Ease(t, START + 7.0f * i, START + 7.0f * i + 22);
        const Vec home{14 + 92 * std::cos(a), f.Sky(-26 - 62 * rise + 16 * z + 5 * std::sin(o * 0.21f + i * 2), 22)};
        v = rise * (1 - Ease(t, LOS + 1, LOS + 6));
        if (v > 0)
        {
            const float glow = 0.82f + 0.18f * std::sin(o * 0.9f + i * 2);
            HwLantern(z < 0 ? B : F, G, Mix(home, meet, Ease(t, LOS - 10, LOS + 6)), 1.25f + 0.2f * z, 255 * v * glow * (z < 0 ? 0.65f : 1.0f),
                      0.25f + 0.25f * std::sin(o * 0.35f + i), 0.2f * std::sin(o * 0.13f + i));
        }
    }
    for (s32 i = 0; i < 9; ++i) // Fledermaeuse
    {
        Rnd r(61, i);
        const float t0 = START + 12 + 5.0f * i;
        const float on = Ease(t, t0, t0 + 8) * (1 - Ease(t, ENDE - 40, ENDE - 20));
        if (on > 0)
        {
            const float a0 = r.Range(0, 2 * PI), a = a0 + o * r.Range(0.07f, 0.12f);
            const float rx = r.Range(50, 105), ry = r.Range(12, 34);
            const float go = Ease(t, LOS + 6 + i, DRIN + i);
            const Vec c = go > 0 ? Mix({14, -118}, {f.MX, f.FV - 104}, go) : Vec{14, -118};
            HwBat(N, {c.x + rx * std::cos(a), f.Sky(c.y, 44) + ry * std::sin(a * 1.7f)}, std::sin(a) < 0, o + i * 2, 0.95f, 235 * on);
        }
    }
    // Alle verschmelzen zu einem Riesenkuerbis, der zum Opfer fliegt und es verschlingt
    v = Ease(t, LOS, LOS + 6) * (1 - Ease(t, DRIN + 2, DRIN + 16));
    if (v > 0)
    {
        const float k = Ease(t, LOS + 4, DRIN - 3);
        const Vec goal{f.MX - 4, f.MY - 6};
        const float g = HwReach(goal.x - meet.x, 299), high = std::min(meet.y, goal.y), arch = HwArch(g);
        const auto way = [&](float u) {
            return Bezier(meet, {meet.x + 68 * g, f.Sky(high - 98 * arch, 30)}, {goal.x - 114 * g, f.Sky(high - 78 * arch, 30)}, goal, u);
        };
        const float gape = Ease(t, LOS + 12, DRIN - 6) * (1 - Ease(t, DRIN - 3, DRIN + 1)) + 0.2f;
        for (s32 n = 0; k > 0 && n < 14; ++n) // Flammenschweif
        {
            const Vec q = way(std::max(0.0f, k - 0.018f * n));
            Rnd r(62, n, static_cast<s32>(std::floor(o)));
            const float dx = r.Range(-9, 9), dy = r.Range(-13, 13);
            F.Dot({q.x - 10 * g + dx, q.y + dy}, 7 - n * 0.4f, 105 * v * (1 - n / 14.0f));
        }
        HwLantern(F, G, way(k), 2.2f + 2.1f * k, 255 * v, gape, 0.1f * std::sin(o * 0.8f));
    }
    // Danach leuchtet der Kuerbis ueber dem Kopf des Opfers und lacht
    v = Ease(t, DRIN + 10, DRIN + 22) * (1 - Ease(t, ENDE - 18, ENDE - 6));
    if (v > 0)
    {
        HwLantern(F, G, {f.skopf.x + 2, f.skopf.y - 4}, 1.75f, 230 * v * (0.8f + 0.2f * std::sin(o * 1.1f)),
                  0.3f + 0.3f * std::fabs(std::sin(o * 0.55f)), 0.12f * std::sin(o * 0.55f));
    }
    v = Ease(t, START, START + 6) * (1 - Ease(t, LOS, LOS + 6));
    for (s32 n = 0; v > 0 && n < 8; ++n) // Funken aus den Haenden
    {
        Rnd r(63, n);
        const float u = HwMod(o + n * 5, 26);
        F.Dot({f.hand.x + r.Range(-8, 10) + 4 * std::sin(u * 0.5f + n), f.hand.y - 2.2f * u}, 1.6f, 230 * v * (1 - u / 26));
    }
}

// ---- 1: Blutmond ----

inline void HwBlutmond(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &B = f.B(Hue::Rot, 12), &D = f.B(Hue::Blut), &F = f.L(Hue::Blut, 5), &H = f.L(Hue::Rot, 5);
    const float up = Ease(t, START, START + 56);
    const float shine = up * (1 - Ease(t, DRIN + 24, DRIN + 46));
    constexpr float r = 62;
    const Vec m{40, f.Sky(-70 - 118 * up, r + 4)};
    if (shine > 0)
    {
        B.Dot(m, r, 118 * shine);
        Ring(B, m, r, r, 170 * shine, 2);
        for (s32 i = 0; i < 7; ++i) // Krater
        {
            Rnd q(201, i);
            const float a = q.Range(0, 2 * PI), d = q.Range(0, 44), w = q.Range(5, 13);
            PolyOver(B, Oval(m.x + d * std::cos(a) + (9 - w) / 2, m.y + d * std::sin(a), (9 + w) / 2, 7), 74 * shine);
        }
        for (s32 i = 0; i < 3; ++i) // Wolkenfetzen
        {
            const float w = HwMod(o * (0.5f + 0.2f * i) + i * 70, 180), x = m.x - 90 + w, y = m.y - 24 + i * 26;
            D.Line({x - 40, y}, {x + 36, y - 2}, 200 * shine * std::min(1.0f, 3 * std::sin(PI * w / 180)), 4);
        }
    }
    // Blutfaeden stroemen aus dem Opfer in Abes Haende
    const float flow = Ease(t, LOS, DRIN) * (1 - Ease(t, DRIN + 14, DRIN + 30));
    for (s32 n = 0; flow > 0 && n < 6; ++n)
    {
        const Vec z = f.hand, e{f.skopf.x + 6, f.skopf.y + 10 + 6 * n};
        const float g = HwReach(e.x - z.x, 314);
        const float top = f.Sky(std::min(z.y, f.skopf.y) + (-82 + 18.0f * n) * HwArch(g) + 12 * std::sin(o * 0.2f + n), 6);
        const Vec c{z.x + 80 * g, top}, d{e.x - 90 * g, top + 20};
        const float k = Ease(t, LOS + 1.5f * n, LOS + 18 + 1.5f * n);
        Line(F, Curve(z, c, d, e, 30, k), 235 * flow, 3);
        for (s32 j = 0; j < 3; ++j)
        {
            const float u = 1 - HwMod(o * 0.05f + n * 0.17f + j / 3.0f, 1);
            if (u < k)
            {
                H.Dot(Bezier(z, c, d, e, u), 2.6f, 255 * flow);
            }
        }
    }
    const float rain = f.on * (1 - Ease(t, LOS, LOS + 10));
    for (s32 i = 0; rain > 0 && i < 16; ++i) // Tropfen steigen beim Sammeln auf
    {
        Rnd q(202, i);
        const float u = HwMod(o + q.Range(0, 30), 30), x = q.Range(-60, 90), y = -u * q.Range(3, 5);
        H.Line({x, y}, {x, y + 5}, 220 * rain * (1 - u / 30), 2);
    }
    // Herz in den Haenden schlaegt, spaeter ueber dem Opfer
    const float beat = 1 + 0.28f * std::pow(std::max(0.0f, std::sin(o * 0.55f)), 4.0f);
    const Shape heart{{0, 7}, {-7, 0}, {-7.5f, -4}, {-5, -6.5f}, {-2, -6}, {0, -3.5f}, {2, -6}, {5, -6.5f}, {7.5f, -4}, {7, 0}};
    const float mine = f.on * (1 - f.k), his = Ease(t, DRIN + 8, DRIN + 18) * f.out;
    if (mine > 0)
    {
        Fill(H, Tf{f.hand, 1.2f * beat}, heart, 250 * mine);
    }
    if (his > 0)
    {
        Fill(H, Tf{{f.MX - 4, f.Sky(f.MY - 72, 22)}, 2 * beat}, heart, 250 * his);
    }
}

// ---- 2: Hexenkessel ----

inline void HwKessel(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    Light &G = f.L(Hue::Gruen), &H = f.L(Hue::Lila), &Y = f.L(Hue::Gelb), &D = f.L(Hue::Moos), &K = f.L(Hue::Dunkel);
    const Vec c{74, -20};
    const Tf P{c, 1.25f};
    const float v = f.on * (1 - Ease(t, LOS + 16, LOS + 30));
    if (v > 0)
    {
        Fill(K, P, Oval(0, 0, 25, 17), 190 * v, 200 * v, &H);
        Fill(G, P, Oval(0, -13, 22, 4.5f), 225 * v);
        H.Line(P(-26, -13), P(26, -13), 230 * v, 2);
        for (const float x : {-14.0f, 14.0f})
        {
            H.Line(P(x, 14), P(x * 1.2f, 19), 230 * v, 2);
        }
        for (s32 i = 0; i < 9; ++i) // Flammen
        {
            const float x = -20 + i * 5.0f, h = 9 + 6 * std::sin(o * 0.9f + i * 2.3f);
            Y.Poly({P(x - 3, 20), P(x + 3, 20), P(x + 2 * std::sin(o * 0.7f + i), 20 - h)}, 220 * v);
        }
        for (s32 i = 0; i < 12; ++i) // Blasen
        {
            Rnd q(211, i);
            const float u = HwMod(o + q.Range(0, 24), 24), r = q.Range(2, 6) * (u / 24) + 1;
            Ring(G, P(q.Range(-18, 18), -14 - u * 1.4f), r, r, 230 * v * (1 - u / 26));
        }
    }
    // Giftdampf formt eine Fratze
    const float s = Ease(t, START + 26, LOS - 8) * (1 - Ease(t, LOS + 4, LOS + 14));
    if (s > 0)
    {
        const Vec p{c.x, f.Sky(c.y - 76 - 8 * s, 36)};
        for (s32 i = 0; i < 9; ++i)
        {
            const float a = i * 0.7f + o * 0.05f;
            D.Dot({p.x + 24 * std::cos(a), p.y + 22 * std::sin(a)}, 15 + 3 * std::sin(o * 0.2f + i), 105 * s);
        }
        const Tf Q{p, 1.7f};
        for (const float sx : {-1.0f, 1.0f})
        {
            Fill(G, Q, {{sx * 2, -2}, {sx * 9, -7}, {sx * 8, -1}, {sx * 4, 1}}, 250 * s);
        }
        Fill(G, Q, {{-9, 5}, {-4, 7}, {0, 6}, {4, 7}, {9, 5}, {5, 12}, {0, 13}, {-5, 12}}, 250 * s);
    }
    if (t < LOS)
    {
        return;
    }
    // Trankflasche fliegt im Bogen und zerplatzt
    const float k = (t - LOS - 4) / 22;
    if (k >= 0 && k < 1)
    {
        const Vec from{c.x, c.y - 24}, to{f.MX - 4, f.MY - 10};
        const float g = HwReach(to.x - from.x, 287), high = f.Sky(std::min(from.y, to.y) - 190 * HwArch(g), 0);
        const Vec c1{from.x + 90 * g, high}, c2{to.x - 116 * g, high};
        for (s32 j = 0; j < 9; ++j)
        {
            G.Dot(Bezier(from, c1, c2, to, std::max(0.0f, k - j * 0.018f)), 3 - j * 0.28f, 170 - 17.0f * j);
        }
        const Tf Q{Bezier(from, c1, c2, to, k), 1.5f, o * 0.5f};
        Fill(D, Q, Oval(0, 3, 8, 7), 230, 255, &G);
        Fill(H, Q, Oval(0, 5, 6, 4), 255);
        Line(G, {Q(-2, -4), Q(-2, -9), Q(2, -9), Q(2, -4)}, 255, 2);
    }
    const float u = t - LOS - 26;
    Spray(G, {f.MX, f.MY - 6}, u, 40, 213, f.FV, 2, 8, -PI, 0.3f, 22, 0.3f, 2.2f);
    const float cl = Ease(u, 0, 8) * (1 - Ease(t, ENDE - 30, ENDE - 8));
    if (cl <= 0)
    {
        return;
    }
    for (s32 i = 0; i < 14; ++i) // Giftwolke
    {
        Rnd q(214, i);
        const float a = i * 0.9f + o * 0.03f;
        (i % 3 ? D : K).Dot({f.MX + 44 * std::cos(a) * cl, f.MY + 4 + 34 * std::sin(a * 1.3f) * cl}, q.Range(12, 22) * cl, 95 * cl);
    }
    for (s32 i = 0; i < 7; ++i) // Froesche huepfen heraus
    {
        const float w = t - DRIN - 4.0f * i;
        if (w > 0 && w < 46)
        {
            const float sx = i % 2 ? -1.0f : 1.0f, fv = 245 * (1 - Ease(w, 34, 46));
            const Tf R{{f.MX + sx * (12 + w * 2.1f), f.FV - 4 - std::fabs(std::sin(w * 0.32f)) * 20}, 1.05f, 0, sx};
            Fill(G, R, {{-7, 2}, {-5, -3}, {0, -5}, {5, -5}, {8, -2}, {5, 2}}, fv);
            G.Dot(R(5, -6), 2, fv);
            Line(G, {R(-6, 1), R(-10, 5), R(-4, 5)}, fv, 2);
        }
    }
}

// ---- 3: Wolfsrudel ----

// howl 0..1: Kopf geht in den Nacken. side = Laufrichtung.
inline void HwWolf(Light& l, Light& eye, Vec p, float s, float side, float ph, float v, float howl)
{
    const Tf P{p, s, 0, side};
    const float g = std::sin(ph), by = 2 * std::sin(ph * 2);
    const auto head = [&](Vec run, Vec cry) {
        return P(Mix({run.x, run.y + by}, cry, howl));
    };
    l.Poly({P(-17, -9 + by), P(-6, -12 + by), P(6, -11 + by), P(12, -14 + by - 6 * howl), P(16, -9 + by), P(9, -3 + by), P(-4, -3 + by), P(-14, -2 + by)}, v);
    l.Poly({head({10, -14}, {9, -13}), head({14, -20}, {13, -26}), head({17, -17}, {15, -28.5f}), head({26, -12}, {17, -31}), head({25, -9}, {19, -28}),
            head({19, -8.5f}, {17, -24}), head({15, -8}, {16, -10})}, v);
    l.Poly({head({13, -18}, {11, -22}), head({13, -24}, {8, -27}), head({17, -18}, {13, -26})}, v);
    eye.Dot(head({18.5f, -14.5f}, {14.5f, -26}), 1.5f * s, v * (1 - howl));
    Line(l, {P(-16, -8 + by), P(-24, -13 + by + 2 * g), P(-31, -10 + by + 3 * g)}, v, 4 * s);
    const Vec legs[4] = {{-13, 0}, {-10, 1.2f}, {8, 2.4f}, {11, 3.4f}}; // x, Phase
    for (const Vec& b : legs)
    {
        const float a = ph != 0 ? std::sin(ph + b.y) : 0.0f;
        Line(l, {P(b.x, -5 + by), P(b.x + 5 * a, 3), P(b.x + 10 * a - 1, 10)}, v * 0.95f, 3 * s);
    }
}

inline void HwWolfsrudel(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &F = f.L(Hue::Blau), &H = f.L(Hue::Gelb, 4), &W = f.L(Hue::Weiss), &M = f.B(Hue::Weiss, 14);
    const float m = Ease(t, START, START + 40) * (1 - Ease(t, DRIN + 10, DRIN + 34));
    if (m > 0)
    {
        const Vec c{60, f.Sky(-216, 42)};
        M.Dot(c, 38, 128 * m);
        PolyOver(M, Oval(c.x - 13, c.y - 12, 7, 6), 88 * m);
        PolyOver(M, Oval(c.x + 12, c.y + 13, 10, 7), 96 * m);
    }
    // Woelfe treten aus dem Schatten und heulen, dann stuermen sie los
    const float lair[5] = {-96, -52, 58, 100, 140};
    for (s32 i = 0; i < 5; ++i)
    {
        const float on = Ease(t, START + 9.0f * i, START + 9.0f * i + 14);
        const float x0 = lair[i], t0 = std::max(LOS, LOS - 2 + (4 - i) * 2.2f);
        if (t < t0)
        {
            // Solange kein Opfer da ist, heult reihum einer
            const float w = HwMod(o - 23.0f * i, 115);
            const float idle = Ease(w, 0, 8) * (1 - Ease(w, 26, 36)) * (1 - Ease(t, LOS - 40, LOS - 30));
            const float howl = std::max(idle, Ease(t, LOS - 34 + 3.0f * i, LOS - 26 + 3.0f * i));
            HwWolf(F, H, {x0, -12 + 0.5f * std::sin(o * 0.16f + i)}, 1.3f, 1, 0, 215 * on, howl);
            for (s32 n = 0; howl > 0 && n < 2; ++n)
            {
                const float u = HwMod((o + i * 5) * 0.05f + n * 0.5f, 1);
                Ring(W, {x0 + 22, -58}, 5 + 22 * u, 5 + 22 * u, 130 * howl * on * (1 - u), 1, -2.2f, -0.6f);
            }
            continue;
        }
        const float k = (t - t0) / (16.0f + 3 * (i < 4 ? 3 - i : 0));
        if (k < 1)
        {
            const float side = x0 > f.MX - 10 ? -1.0f : 1.0f; // steht das Opfer naeher als der Wolf, dreht er um
            const float x = x0 + (f.MX - 26 * side - x0) * k, ground = f.Floor(x) * Ease(k, 0, 0.4f);
            const float leap = std::max(0.0f, k - 0.72f) / 0.28f;
            HwWolf(F, H, {x, ground - 12 - 44 * std::sin(leap * PI * 0.6f)}, 1.35f, side, o * 0.95f, 240, 1 - Ease(k, 0, 0.2f));
            for (s32 j = 0; j < 3; ++j)
            {
                const float y = ground - 22 - 8.0f * j;
                F.Line({x - side * (40 + 12 * j), y}, {x - side * (70 + 14 * j), y}, 110);
            }
        }
    }
    // Krallenhiebe
    const Vec cuts[3] = {{LOS + 24, 1}, {LOS + 31, -1}, {LOS + 40, 1}}; // Takt, Richtung
    for (const Vec& cut : cuts)
    {
        const float u = t - cut.x, fl = cut.y;
        for (s32 n = 0; u >= 0 && u < 22 && n < 4; ++n)
        {
            const Vec p{f.MX + fl * (-34 + n * 14), f.MY - 46 + 3 * n};
            const Vec q{p.x + fl * 34, p.y + 72}, c{p.x + fl * 30, p.y + 24};
            Line(W, Curve(p, c, c, q, 10, Ease(u, 0, 4)), 255 * (1 - Ease(u, 7, 22)), u < 6 ? 4.0f : 2.0f);
        }
    }
    const float v = Ease(t, DRIN + 18, DRIN + 30) * f.out; // Pfotenabdruck leuchtet
    if (v > 0)
    {
        const Tf P{{f.MX - 2, f.Sky(f.MY - 70, 24)}, 1.5f};
        Fill(F, P, {{-7, 5}, {-5, -1}, {0, -3}, {5, -1}, {7, 5}, {3, 8}, {-3, 8}}, 240 * v);
        for (const Vec toe : {Vec{-10, -4}, Vec{-4, -9}, Vec{4, -9}, Vec{10, -4}})
        {
            F.Dot(P(toe), 4.4f, 240 * v);
        }
    }
}

// ---- 4: Spuk ----

inline void HwGeist(Light& l, const Tf& P, float o, float v, float boo)
{
    Shape body = Oval(0, -4, 12, 13, 12, PI, 2 * PI);
    for (s32 n = 0; n < 7; ++n)
    {
        body.push_back({12 - 4.0f * n, 15 + (n % 2 ? 4.0f : 0.0f) + 2 * std::sin(o * 0.5f + n)});
    }
    l.Over(true); // verdeckt die Geister hinter sich
    Fill(l, P, body, v * 0.62f, v);
    for (const float sx : {-1.0f, 1.0f})
    {
        Fill(l, P, {{sx * 10, -2}, {sx * 19, -5 - 5 * boo + 2 * std::sin(o * 0.4f)}, {sx * 18, 1}, {sx * 11, 6}}, v * 0.7f);
    }
    l.Over(false);
    for (const float sx : {-1.0f, 1.0f})
    {
        Hole(l, P, Oval(sx * 4 + 1, -5, 2.3f, 3.4f, 8));
    }
    Hole(l, P, Oval(1, 3, 2 + 2 * boo, 2 + 4 * boo, 8));
}

inline void HwSpuk(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &W = f.L(Hue::Weiss, 7), &K = f.B(Hue::Grau, 7), &T = f.L(Hue::Tuerkis);
    for (s32 i = 0; i < 8; ++i)
    {
        const float t0 = START + 6.0f * i, go = LOS + i * 2.2f;
        const float on = Ease(t, t0, t0 + 14), a = i * PI / 4 + o * 0.06f;
        const Vec home{16 + 88 * std::cos(a), f.Sky(-82 + 26 * std::sin(a) - 22.0f * (i % 3) + 5 * std::sin(o * 0.2f + i), 24)};
        const float size = 0.75f + 0.5f * on + 0.15f * std::sin(a), lean = 0.2f * std::sin(o * 0.15f + i), boo = 0.5f + 0.5f * std::sin(o * 0.12f + i);
        if (t < go)
        {
            if (on > 0)
            {
                HwGeist(std::sin(a) > 0 ? W : K, Tf{Mix({16, 0}, home, on), size, lean}, o + i, 215 * on, boo);
            }
            continue;
        }
        const float k = (t - go) / 16;
        if (k < 1)
        {
            const float g = HwReach(f.MX - home.x, 350), turn = Ease(k, 0, 0.3f), arch = HwArch(g);
            const Vec p = Bezier(home, {home.x + 100 * g, f.Sky(home.y - 90 * arch, 10)}, {f.MX - 90 * g, f.Sky(f.MY - (100 - 20.0f * (i % 3)) * arch, 10)}, {f.MX, f.MY}, Ease(k, 0, 1));
            HwGeist(W, Tf{p, size + (1.3f - size) * turn, lean + (0.5f - lean) * turn}, o + i, 235 * (1 - 0.4f * Ease(k, 0.8f, 1)), boo + (1 - boo) * turn);
        }
    }
    // Ein riesiges Bettlaken stuelpt sich ueber das Opfer
    const float k = Ease(t, DRIN - 6, DRIN + 8), v = k * (1 - Ease(t, ENDE - 26, ENDE - 8));
    if (v > 0)
    {
        const Tf P{{f.MX - 2, f.MY - 60 + 52 * k - 70 * Ease(t, ENDE - 30, ENDE - 6)}, 3, 0.08f * std::sin(o * 0.5f)};
        HwGeist(W, P, o, 185 * v, 0.6f + 0.4f * std::sin(o * 0.45f));
        for (const float sx : {-1.0f, 1.0f})
        {
            T.Dot(P(sx * 4 + 1, -5), 3.4f + std::sin(o * 0.6f), 255 * v);
        }
    }
    // Irrlichter, am Bildschirm verankert, damit sie beim Spiegeln der Buehne nicht springen
    const float high = std::max(-164.0f, f.top + 10);
    for (s32 i = 0; i < 14; ++i)
    {
        Rnd q(221, i);
        const Vec p{T.Where().ToLocal({q.Range(20, kW - 20.0f), 0}).x + 14 * std::sin(o * 0.07f + i), q.Range(high, -8) + 8 * std::cos(o * 0.1f + i * 2)};
        T.Dot(p, 1.7f, 190 * f.on * f.out * (0.5f + 0.5f * std::sin(o * 0.2f + i * 1.7f)));
    }
}

// ---- 5: Seelenuhr ----

inline void HwSeelenuhr(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &F = f.L(Hue::Blau), &W = f.L(Hue::Weiss), &G = f.B(Hue::Grau), &T = f.B(Hue::Tief, 9);
    // Zifferblatt hinter Abe, der Zeiger laeuft auf Mitternacht
    float v = Ease(t, START, START + 26) * (1 - Ease(t, LOS + 12, LOS + 26));
    if (v > 0)
    {
        constexpr float r = 78;
        const Vec c{14, f.Sky(-112, r + 4)};
        const auto at = [&](float l, float a) { return Vec{c.x + l * std::cos(a), c.y + l * std::sin(a)}; };
        T.Dot(c, r, 90 * v);
        Ring(G, c, r, r, 255 * v, 3);
        Ring(G, c, r - 9, r - 9, 150 * v);
        for (s32 n = 0; n < 12; ++n)
        {
            const float a = n * PI / 6;
            G.Line(at(r - 20, a), at(r - 11, a), 255 * v, n % 3 == 0 ? 3.0f : 1.0f);
        }
        G.Line(c, at(r - 14, std::floor(o / 5) * PI / 30), 150 * v); // Sekundenzeiger tickt immer
        const float left = 1 - std::floor(Ease(t, START + 10, LOS) * 40) / 40;
        F.Line(c, at(r - 26, -PI / 2 - 2 * PI * left), 255 * v, 2);
        F.Line(c, at(r - 44, -PI / 2 - 0.9f * left), 255 * v, 4);
        F.Dot(c, 4, 255 * v);
        if (t >= LOS)
        {
            const float wide = r + 9 * (t - LOS);
            Ring(W, c, wide, wide, 230 * (1 - Ease(t, LOS, LOS + 12)), 3);
        }
    }
    // Sanduhr zwischen den Haenden
    const float s = f.on * (1 - Ease(t, LOS, LOS + 10));
    if (s > 0)
    {
        const Tf P{{f.hand.x + 12, f.hand.y - 8}, 1.4f};
        const float run = Ease(t, START + 10, LOS), h = 10 * (1 - run);
        for (const float y : {-13.0f, 13.0f})
        {
            W.Line(P(-9, y), P(9, y), 240 * s, 2);
        }
        for (const float x : {-1.0f, 1.0f})
        {
            Line(W, {P(7 * x, -12), P(7 * x, -7), P(x, 0), P(7 * x, 7), P(7 * x, 12)}, 200 * s);
        }
        Fill(F, P, {{-0.6f * h, -h}, {0.6f * h, -h}, {0, 0}}, 255 * s);
        Fill(F, P, {{-6, 12}, {6, 12}, {3, 12 - 8 * run}, {-3, 12 - 8 * run}}, 255 * s);
        F.Line(P(0, 0), P(0, 11), (200 + 55 * std::sin(o * 0.9f)) * s);
    }
    // Geistersense saust durch die Halle und schwingt durch das Opfer
    v = Ease(t, LOS, LOS + 6) * (1 - Ease(t, DRIN + 6, DRIN + 18));
    if (v > 0)
    {
        const Vec p = Mix({60, f.Sky(-120, 60)}, {f.MX - 26, f.MY - 40}, Ease(t, LOS + 2, DRIN - 8));
        const float swing = -2.1f + 3.4f * Ease(t, DRIN - 9, DRIN + 1);
        const float lag = 0.16f * (0.15f + 0.85f * Ease(t, DRIN - 10, DRIN - 7) * (1 - Ease(t, DRIN + 3, DRIN + 7)));
        for (s32 j = 0; j < 5; ++j) // Nachbilder
        {
            const Tf P{p, 2.1f, swing - j * lag};
            const float vv = 245 * v * (1 - j * 0.22f);
            F.Line(P(-4, 32), P(2, -22), vv * 0.8f, 3);
            Fill(j == 0 ? W : F, P, {{1, -22}, {12, -26}, {26, -22}, {38, -11}, {24, -17}, {12, -19}, {2, -17}}, vv);
        }
    }
    // Seele loest sich, haengt als Flamme ueber dem Opfer
    const float u = Ease(t, DRIN + 2, DRIN + 24);
    v = u * f.out;
    if (v > 0)
    {
        const Vec p{f.MX - 2 + 5 * std::sin(o * 0.2f), f.Sky(f.MY - 20 - 58 * u, 34)};
        const Tf P{p, 1.7f};
        const float sw = 3 * std::sin(o * 0.4f);
        Fill(F, P, {{-7, 2}, {-6, -6}, {sw * 0.5f - 1, -12}, {sw, -18}, {5, -8}, {7, 1}, {3, 8}, {-3, 8}}, 235 * v);
        for (const float sx : {-1.0f, 1.0f})
        {
            Hole(F, P, Oval(sx * 2.7f, -1, 1.5f, 2.2f, 7));
        }
        for (s32 n = 0; n < 5; ++n) // Kette zum Koerper
        {
            Ring(W, Mix({p.x, p.y + 14}, {f.MX, f.MY - 14}, n / 4.0f), 2.6f, 4, 170 * v);
        }
    }
    v = f.on * (1 - Ease(t, LOS + 10, LOS + 26));
    for (s32 i = 0; v > 0 && i < 24; ++i) // Seelensand rieselt nach oben
    {
        Rnd q(231, i);
        const float speed = q.Range(1.5f, 3), uu = HwMod(o * speed + q.Range(0, 200), 200);
        F.Dot({-100 + q.Range(0, 230), -uu}, 1.2f, 180 * v * (1 - uu / 200));
    }
}

inline void DrawHalloween(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            HwKuerbis(f);
            break;
        case 1:
            HwBlutmond(f);
            break;
        case 2:
            HwKessel(f);
            break;
        case 3:
            HwWolfsrudel(f);
            break;
        case 4:
            HwSpuk(f);
            break;
        default:
            HwSeelenuhr(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
