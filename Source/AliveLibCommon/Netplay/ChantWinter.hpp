#pragma once

#include "ChantStage.hpp"

// COOP: Chant-Effekte des Themes Winter. Vorlage: sprite-tool/chant_themes.py und chant_themes_mehr.py.
namespace Netplay {
namespace Chant {

inline float WinterMod(float a, float b)
{
    return a - b * std::floor(a / b);
}

// Wechselndes Vorzeichen: 1, -1, 1, ...
inline float WinterSign(s32 i)
{
    return i % 2 ? -1.0f : 1.0f;
}

// Schneefall ueber den ganzen Bildschirm, unabhaengig davon, wohin die Buehne schaut
inline void WinterSnow(const Stage& f, Light& l, s32 n, s32 seed, float v)
{
    for (s32 i = 0; i < n; ++i)
    {
        Rnd q(seed, i);
        const float x = q.Range(0, 640) + 9 * std::sin(f.o * 0.08f + i);
        const float y = q.Range(0, 480);
        l.Dot(l.Where().ToLocal({x, WinterMod(y + f.o * q.Range(1, 2.2f), 480)}), 1, v);
    }
}

// ---- 0: Eiszeit ----

inline void WinterFlake(Light& l, Vec p, float r, float a, float v, float w = 1)
{
    Shape core;
    for (s32 n = 0; n < 6; ++n)
    {
        const float b = a + n * PI / 3;
        const Vec e{p.x + r * std::cos(b), p.y + r * std::sin(b)};
        l.Line(p, e, v, w);
        for (s32 m = 0; m < 2; ++m)
        {
            const Vec q = Mix(p, e, m ? 0.72f : 0.45f);
            const float len = r * (m ? 0.24f : 0.3f);
            for (const float s : {-0.95f, 0.95f})
            {
                l.Line(q, {q.x + len * std::cos(b + s), q.y + len * std::sin(b + s)}, v * 0.9f, w);
            }
        }
        core.push_back({p.x + r * 0.2f * std::cos(b + PI / 6), p.y + r * 0.2f * std::sin(b + PI / 6)});
    }
    Closed(l, core, v, w);
}

// Eiskristall aus dem Boden: gefuellte Facetten plus helle Kanten
inline void WinterCrystal(Light& face, Light& edge, Vec foot, float h, float w, float lean, float v, float fill = 1)
{
    const float y = foot.y + 3;
    const Vec top{foot.x + lean * h, y - h}, l{foot.x - w, y}, r{foot.x + w, y}, m{foot.x + w * 0.2f, y};
    const Vec sl = Mix(l, {top.x - w, top.y}, 0.72f), sr = Mix(r, {top.x + w, top.y}, 0.66f), sm = Mix(m, top, 0.62f);
    face.Poly({l, sl, top, sm, m}, v * 0.62f * fill);
    face.Poly({m, sm, top, sr, r}, v * 0.3f * fill);
    edge.Path({l, sl, top, sr, r}, v);
    edge.Path({m, sm, top}, v);
}

inline void WinterEiszeit(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& back = f.Custom(100, {44, 110, 170}, {10, 40, 86}, 7, 1.5f, false);
    Light& inner = f.Custom(101, {70, 140, 190}, {14, 46, 90}, 6, 1.3f, true);
    Light& face = f.Custom(102, {120, 200, 250}, {24, 80, 140}, 7, 1.6f, true);
    Light& edge = f.Custom(103, {235, 250, 255}, {60, 130, 190}, 4, 1.6f, true);

    // Grosse Schneekristalle drehen sich um Abe, jeder in eigener Groesse
    const float gone = Ease(t, LOS, LOS + 10);
    for (s32 i = 0; i < 7; ++i)
    {
        const float on = Ease(t, START + 6 * i, START + 6 * i + 14) * (1 - gone);
        if (on > 0)
        {
            const float a = i * 2 * PI / 7 - o * 0.045f, z = std::sin(a);
            const Vec p{14 + (100 - 60 * gone) * std::cos(a), f.Sky(-84 + 34 * z + 5 * std::sin(o * 0.15f + i), 16)};
            const float r = 13 + Rnd(71, i).Range(0, 7) + 4 * z;
            WinterFlake(z < -0.1f ? back : edge, p, r * (gone > 0 ? 1 : on), o * 0.05f * WinterSign(i) + i, 245 * on);
        }
    }
    // Ein Riesenkristall waechst hinter Abe
    const float giant = Ease(t, START + 26, LOS - 6) * (1 - Ease(t, LOS + 2, LOS + 14));
    if (giant > 0)
    {
        WinterFlake(back, {12, -84}, 98 * Ease(t, START + 26, LOS - 4), -o * 0.012f, 210 * giant, 2);
    }
    // Schneetreiben, wird beim Flug zum Sturm in Richtung Opfer
    const float storm = Ease(t, LOS, LOS + 12) * (1 - Ease(t, DRIN + 6, DRIN + 30));
    const float gust = 230 * Ease(t, LOS, DRIN + 24) * edge.Where().dir;
    const float snow = Ease(t, START, START + 24) * (1 - Ease(t, ENDE - 30, ENDE - 8));
    for (s32 i = 0; i < 100; ++i)
    {
        Rnd r(72, i);
        const float x = r.Range(0, 660) + o * r.Range(0.4f, 1.2f) + gust * r.Range(0.8f, 1.4f) + 5 * std::sin(o * 0.15f + i);
        const float y = r.Range(0, 480) + o * r.Range(1.6f, 3.4f);
        const Vec p = edge.Where().ToLocal({WinterMod(x, 660) - 10, WinterMod(y, 480)});
        const float w = 14 * storm;
        edge.Line({p.x - w, p.y - w * 0.15f}, {p.x + 1.5f, p.y}, r.Range(120, 230) * snow, i % 3 ? 1.0f : 2.0f);
    }
    // Reif kriecht ueber den Boden
    const float reach = Ease(t, START, LOS) * 90;
    for (s32 i = 0; i < 34 && i * 2.8f < reach; ++i)
    {
        Rnd r(73, i);
        const float x = 10 + WinterSign(i) * i * 2.8f, h = r.Range(3, 10);
        edge.Line({x, 2}, {x + r.Range(-0.5f, 0.5f) * h, 2 - h}, 190 * (1 - Ease(t, DRIN, DRIN + 24)));
    }
    // Eisiger Atem aus dem Mund
    const float breath = Ease(t, LOS - 26, LOS - 20) * (1 - Ease(t, LOS + 10, LOS + 16));
    for (s32 n = 0; n < 10 && breath > 0; ++n)
    {
        const float u = WinterMod(o + n * 3, 30);
        back.Dot({f.mund.x + 6 + 3.4f * u, f.mund.y + 6 * std::sin(n * 2.1f) * u / 30}, 2 + u * 0.28f, 80 * breath * (1 - u / 30));
    }
    if (t < LOS)
    {
        return;
    }
    // Los: Kristalle schiessen als Welle aus dem Boden, der letzte dicht vor dem Opfer
    const float from = std::min(46.0f, f.MX * 0.4f), way = std::max(0.0f, f.MX - 18 - from);
    const s32 count = std::min(26, std::max(4, static_cast<s32>(way / 21.5f) + 1));
    for (s32 i = 0; i < count; ++i)
    {
        Rnd r(74, i);
        const float k = static_cast<float>(i) / (count - 1);
        const float x = from + way * k, t0 = LOS + 2 + 20.3f * k;
        const float up = Ease(t, t0, t0 + 3) * (1 - Ease(t, t0 + 9, t0 + 20));
        if (up > 0)
        {
            const float h = r.Range(24, 46) + (i % 3 == 0 ? 10 : 0);
            WinterCrystal(face, edge, {x, f.Floor(x)}, h * up, r.Range(7, 9), r.Range(0.3f, 0.5f), 235 * std::min(1.0f, up * 1.4f));
        }
    }
    // Das Opfer friert ein, zittert im Eisblock, dann zerspringt er
    constexpr float kBurst = ENDE - 34;
    const float grow = Ease(t, LOS + 22, DRIN + 2);
    if (grow > 0 && t < kBurst)
    {
        constexpr float kSpikes[6][3] = {{-44, 74, -0.12f}, {-30, 104, -0.05f}, {-14, 122, 0.02f}, {3, 116, 0.05f}, {19, 94, 0.1f}, {34, 66, 0.2f}};
        const float crack = Ease(t, kBurst - 16, kBurst);
        const float shake = 1.5f * std::sin(o * 2.4f) * crack;
        for (s32 i = 0; i < 6; ++i)
        {
            const float* s = kSpikes[i];
            WinterCrystal(i % 2 ? inner : face, edge, {f.MX + 4 + s[0] + shake, f.FV}, s[1] * grow, 13, s[2], (165 + 40 * std::sin(o * 0.4f + i)) * grow, 0.42f);
        }
        for (s32 n = 0; n < static_cast<s32>(9 * crack); ++n) // Risse
        {
            Rnd r(75, n);
            Vec p{f.MX + r.Range(-30, 30), f.MY + r.Range(-40, 30)};
            for (s32 j = 0; j < 3; ++j)
            {
                const Vec q{p.x + r.Range(-15, 15), p.y + r.Range(-15, 15)};
                edge.Line(p, q);
                p = q;
            }
        }
    }
    const float u = t - kBurst;
    const float shard = 240 * (1 - Ease(u, 10, 26));
    for (s32 i = 0; i < 34 && u >= 0 && shard > 0; ++i)
    {
        Rnd r(76, i);
        const float a = r.Range(-PI, 0), sp = r.Range(2, 7), s = r.Range(3, 9);
        const float x = f.MX + r.Range(-28, 28) + sp * std::cos(a) * u, y = f.MY + r.Range(-34, 24) + sp * std::sin(a) * u + 0.34f * u * u;
        if (y < f.FV + 4)
        {
            const float turn = u * r.Range(-0.4f, 0.4f) + i;
            const Shape tri = Oval(x, y, s, s, 3, turn, turn + 2 * PI);
            Poly(face, tri, shard * 0.6f);
            Closed(edge, tri, shard);
        }
    }
}

// ---- 1: Schneeball ----

inline void WinterBall(Light& fill, Light& edge, Vec p, float r, float a, float v = 255)
{
    fill.Dot(p, r, v * 0.72f);
    Ring(edge, p, r, r, v, r < 12 ? 1.0f : 2.0f);
    for (s32 n = 0; n < 3; ++n)
    {
        const float b = a + n * 2.1f;
        Ring(edge, {p.x + r * 0.4f * std::cos(b), p.y + r * 0.4f * std::sin(b)}, r * 0.35f, r * 0.35f, v * 0.6f, 1, b, b + 1.8f);
    }
}

inline void WinterSchneeball(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& L = f.L(Hue::Blau, 7);
    Light& W = f.L(Hue::Weiss);
    for (s32 i = 0; i < 8; ++i) // jonglierte Schneebaelle
    {
        const float on = Ease(t, START + 5 * i, START + 5 * i + 10);
        const float fl = LOS + i * 1.5f, a = o * 0.11f + i * PI / 4;
        const Vec home{30 + 56 * std::cos(a), f.Sky(-74 - 50 * std::fabs(std::sin(a)), 8)};
        if (t < fl)
        {
            if (on > 0.1f)
            {
                WinterBall(L, W, home, 7 * on, o * 0.3f, 245 * on);
            }
            continue;
        }
        const Vec goal{f.MX - 6, f.MY - 24 + 8 * (i % 4)};
        if (t < fl + 11)
        {
            const Vec p = Bezier(home, {home.x + std::min(90.0f, f.MX * 0.25f), f.Sky(home.y - 60, 10)}, {f.MX - 70, f.Sky(f.MY - 70, 10)}, goal, (t - fl) / 11);
            WinterBall(L, W, p, 7, o * 0.6f);
        }
        else
        {
            Spray(W, {goal.x - 2, goal.y}, t - fl - 11, 9, 240 + i, f.FV, 1.5f, 5, -PI * 1.2f, 0.2f, 14, 0.35f, 2);
        }
    }
    // Riesenschneeball rollt heran und waechst
    const float k = Ease(t, LOS + 4, DRIN);
    if (k > 0 && t < DRIN + 2)
    {
        const float r = 13 + 32 * k, from = std::min(46.0f, f.MX * 0.4f), x = from + (f.MX - from) * k;
        WinterBall(L, W, {x, f.Floor(x) + 3 - r}, r, x / r);
        for (s32 j = 0; j < 5; ++j)
        {
            const float back = x - r - 6 * j;
            W.Dot({back, f.Floor(back) - 2 - WinterMod(j * 7 + o * 3, 14)}, 2.4f, 180);
        }
    }
    if (t >= DRIN)
    {
        Spray(W, {f.MX, f.MY + 10}, t - DRIN - 1, 60, 251, f.FV, 2, 9, -PI, 0, 26, 0.35f, 2.6f);
    }
    // Das Opfer steckt im Schneemann
    const float v = Ease(t, DRIN, DRIN + 5) * (1 - Ease(t, ENDE - 22, ENDE - 8));
    if (v > 0)
    {
        Light& nose = f.L(Hue::Orange, 4);
        Light& scarf = f.L(Hue::Gruen, 4);
        const float wob = 2 * std::sin(o * 0.7f) * (1 - Ease(t, DRIN + 8, DRIN + 30));
        constexpr float kBalls[3][2] = {{24, 29}, {66, 21}, {98, 15}}; // Hoehe, Radius
        for (const auto& b : kBalls)
        {
            const Vec p{f.MX + wob * b[0] / 60, f.FV - b[0]};
            L.Dot(p, b[1], 135 * v);
            Ring(W, p, b[1], b[1], 240 * v, 2);
        }
        const Tf P{{f.MX + wob * 1.6f, f.FV - 98}};
        Fill(nose, P, {{-3, 0}, {-20, 3}, {-3, 5}}, 255 * v);
        for (const Vec e : {Vec{-7, -5}, Vec{2, -5}, Vec{-9, 7}, Vec{-5, 9}, Vec{0, 9}})
        {
            Hole(W, P, Oval(e.x, e.y, 2, 2, 8));
            Hole(L, P, Oval(e.x, e.y, 2, 2, 8));
        }
        W.Line(P(-18, -14), P(16, -14), 255 * v, 3);
        Fill(L, P, {{-11, -15}, {-10, -36}, {9, -36}, {10, -15}}, 200 * v, 255 * v, &W);
        scarf.Line(P(-15, 14), P(15, 14), 255 * v, 5);
        scarf.Line(P(9, 15), P(13, 32), 255 * v, 4);
    }
    WinterSnow(f, W, 58, 252, 170 * f.on * f.out);
}

// ---- 2: Schlitten ----

// Kreist als Sternschnuppe ueber Abe und zieht ab LOS aus der Kreisbahn heraus ueber das Opfer. d: so viele Takte frueher
inline Vec WinterSleigh(const Stage& f, float d)
{
    constexpr float kTurn = 0.09f, kFlight = 62;
    const float t = f.t - d, o = f.o - d;
    const float a = -2.44f - kTurn * (o - std::max(0.0f, t - LOS));
    const Vec p{70 + 135 * std::cos(a), f.Sky(-182, 80) + 42 * std::sin(a)};
    if (t < LOS)
    {
        return p;
    }
    const Vec c{p.x + 135 * kTurn * std::sin(a) * kFlight * 0.2f, p.y - 42 * kTurn * std::cos(a) * kFlight * 0.2f};
    const Vec q = Bezier(p, c, {f.MX - 40, f.FV - 250}, {f.MX + 380, f.FV - 170}, std::min(1.0f, (t - LOS) / kFlight));
    return {q.x, f.Sky(q.y, 38)};
}

inline void WinterSchlitten(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& G = f.L(Hue::Gelb);
    Light& R = f.L(Hue::Rot);
    Light& W = f.L(Hue::Weiss, 4);
    Light& Gr = f.L(Hue::Gruen);
    float v = Ease(t, START + 1, START + 18) * (1 - Ease(t, DRIN + 20, DRIN + 34));
    if (v > 0)
    {
        const Vec p = WinterSleigh(f, 0), q = WinterSleigh(f, 1.5f);
        const float d = std::atan2(p.y - q.y, p.x - q.x), fl = std::cos(d) >= 0 ? 1.0f : -1.0f;
        const Tf P{p, 1.12f, fl > 0 ? d : d + PI, fl};
        Fill(R, P, {{-22, -2}, {-20, -14}, {-14, -12}, {-12, -4}, {4, -4}, {9, -12}, {12, -6}, {6, 6}, {-18, 6}}, 225 * v);
        G.Path({P(-24, 11), P(8, 11), P(15, 7), P(16, 1)}, 255 * v, 2);
        G.Line(P(-14, 6), P(-14, 11), 255 * v);
        G.Line(P(2, 6), P(2, 11), 255 * v);
        Fill(Gr, P, {{-20, -14}, {-16, -25}, {-8, -26}, {-6, -10}}, 210 * v);
        R.Dot(P(0, -11), 5.5f, 250 * v);
        W.Dot(P(1, -17), 3.6f, 250 * v);
        Fill(R, P, {{-3, -19}, {5, -19}, {-4, -27}}, 255 * v);
        W.Dot(P(-4, -27), 1.8f, 255 * v);
        for (s32 n = 0; n < 3; ++n) // Rentiergespann
        {
            const float g = std::sin(o * 0.9f + n * 1.7f), x = 32.0f + n * 25, y = 2 * g;
            Fill(G, P, {{x - 8, -4 + y}, {x + 6, -5 + y}, {x + 9, -12 + y}, {x + 16, -11 + y}, {x + 12, -7 + y}, {x + 8, 2 + y}, {x - 8, 3 + y}}, 215 * v);
            G.Line(P(x - 6, 2 + y), P(x - 6 + 5 * g, 11 + y), 215 * v, 2);
            G.Line(P(x + 5, 2 + y), P(x + 5 - 5 * g, 11 + y), 215 * v, 2);
            G.Path({P(x + 11, -12 + y), P(x + 9, -20 + y), P(x + 14, -22 + y)}, 215 * v);
            G.Line(P(x + 9, -17 + y), P(x + 5, -21 + y), 215 * v);
            if (n == 2)
            {
                R.Dot(P(x + 17, -10 + y), 2.8f, 255 * v);
            }
        }
        W.Line(P(8, -5), P(82, -6), 150 * v);
        for (s32 j = 0; j < 26; ++j) // Sternenstaub
        {
            const Vec s = WinterSleigh(f, j * 0.9f);
            Rnd g(261, static_cast<s32>(std::floor(o)) - j, j);
            const float wide = 5 + j * 0.4f;
            const float x = (g.Range(-1.2f, 1.2f) + g.Range(-1.2f, 1.2f)) * wide, y = g.Range(-5, 5) + g.Range(-5, 5);
            (j % 3 == 0 ? W : G).Dot({s.x + x - 20 * fl, s.y + 9 + y + j * 0.7f}, 1.7f, 230 * v * (1 - j / 26.0f));
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Geschenke fallen am Schirm auf das Opfer
    const float high = f.Sky(f.FV - 244, 14);
    for (s32 i = 0; i < 6; ++i)
    {
        const float u = t - (LOS + 14 + 3.2f * i);
        if (u < 0)
        {
            continue;
        }
        const float x = f.MX - 56 + i * 21, end = f.MY - 20 + 10 * (i % 3);
        const float y = std::min(high, end - 30) + u * 8 + 0.1f * u * u;
        if (y < end)
        {
            Light& box = i % 3 == 0 ? R : (i % 3 == 1 ? Gr : f.L(Hue::Blau));
            const Tf P{{x + (f.MX - x) * Ease(u, 6, 20) * 0.5f, y}, 1, 0.3f * std::sin(o * 0.4f + i)};
            Fill(box, P, {{-8, -7}, {8, -7}, {8, 7}, {-8, 7}}, 220);
            G.Line(P(0, -7), P(0, 7), 255, 2);
            G.Line(P(-8, 0), P(8, 0), 255, 2);
            G.Path({P(-5, -11), P(0, -7), P(5, -11)}, 255, 2);
        }
        else
        {
            const float fall = (std::sqrt(64 + 0.4f * (end - std::min(high, end - 30))) - 8) / 0.2f; // Takte bis zum Aufschlag
            Light& dust = i % 4 == 0 ? G : (i % 4 == 1 ? R : (i % 4 == 2 ? Gr : W));
            Spray(dust, {f.MX + (x - f.MX) * 0.5f, end}, std::max(0.0f, u - fall), 16, 262 + i, f.FV, 1.5f, 6, -PI, 0.2f, 24, 0.22f, 2);
        }
    }
    v = Ease(t, DRIN + 8, DRIN + 20) * f.out; // Lichterkette und Stern ueber ihm
    if (v > 0)
    {
        const Tf P{{f.MX - 2, f.MY - 74}, 1.5f, 0.1f * std::sin(o * 0.4f)};
        Shape star;
        for (s32 n = 0; n < 10; ++n)
        {
            const float r = n % 2 ? 4.6f : 11.0f;
            star.push_back(P(r * std::sin(n * PI / 5), -r * std::cos(n * PI / 5)));
        }
        Poly(G, star, 255 * v * (0.8f + 0.2f * std::sin(o * 0.8f)));
        Line(Gr, Oval(f.MX, f.MY - 29, 38, 30, 13, 0, PI), 150 * v);
        const s32 beat = static_cast<s32>(std::floor(o / 5));
        for (s32 n = 0; n < 7; ++n)
        {
            const float a = PI * n / 6;
            Light& lamp = n % 3 == 0 ? R : (n % 3 == 1 ? G : Gr);
            lamp.Dot({f.MX + 38 * std::cos(a), f.MY - 29 + 30 * std::sin(a)}, 2.6f, 255 * v * ((beat + n) % 2 ? 1 : 0.45f));
        }
    }
}

// ---- 3: Polarlicht ----

inline void WinterStag(Light& l, Light& horn, Vec p, float s, float phase, float v)
{
    const Tf P{p, s};
    const float g = std::sin(phase);
    Fill(l, P, {{-15, -8}, {6, -10}, {12, -17}, {17, -18}, {15, -8}, {10, 0}, {-12, 1}, {-16, -3}}, v);
    Fill(l, P, {{12, -17}, {15, -26}, {26, -22}, {25, -19}, {17, -17}}, v);
    constexpr float kLegs[4][2] = {{-13, 1}, {-9, -1}, {7, -1}, {11, 1}};
    for (const auto& leg : kLegs)
    {
        const float x = leg[0], a = leg[1] * g;
        l.Path({P(x, -2), P(x + 6 * a, 6), P(x + 11 * a, 14)}, v, 2.4f * s);
    }
    for (const float o : {0.0f, 4.0f}) // Geweih
    {
        horn.Path({P(15 + o, -25), P(11 + o, -34), P(14 + o, -43)}, v, 2);
        horn.Line(P(12 + o, -33), P(5 + o, -38), v, 2);
        horn.Line(P(12.5f + o, -37), P(20 + o, -41), v);
    }
    horn.Dot(P(26, -21), 2 * s, v);
}

inline void WinterBand(Light& l, float x0, float x1, float y, float h, float o, float phase, float v)
{
    const s32 n = std::max(2, static_cast<s32>((x1 - x0) / 4));
    for (s32 i = 0; i < n; ++i)
    {
        const float u = static_cast<float>(i) / n, x = x0 + (x1 - x0) * u;
        const float yy = y + 18 * std::sin(x * 0.017f + o * 0.05f + phase) + 8 * std::sin(x * 0.041f - o * 0.08f + phase);
        const float hh = h * (0.6f + 0.4f * std::sin(x * 0.06f + o * 0.11f + phase));
        const float a = v * std::sqrt(std::max(0.0f, std::sin(PI * u))) * (0.65f + 0.35f * std::sin(x * 0.11f - o * 0.16f));
        l.Line({x, yy}, {x + 5, yy - hh}, a, 4);
    }
}

inline void WinterPolarlicht(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    float v = f.on * (1 - Ease(t, DRIN + 22, DRIN + 46));
    if (v > 0)
    {
        float x0 = -170, x1 = 170;
        if (t >= LOS)
        {
            x0 += (f.MX - 65) * Ease(t, DRIN - 10, DRIN + 16);
            x1 += (f.MX - 45) * Ease(t, LOS, DRIN);
        }
        const float y = f.Sky(-176, 104);
        WinterBand(f.B(Hue::Gruen, 10), x0, x1, y, 74, o, 0, 100 * v);
        WinterBand(f.B(Hue::Tuerkis, 10), x0 + 10, x1 - 14, y - 26, 58, o, 2, 85 * v);
        WinterBand(f.B(Hue::Lila, 10), x0 + 24, x1 - 30, y - 50, 54, o, 4, 95 * v);
    }
    Light& H = f.L(Hue::Tuerkis);
    Light& W = f.L(Hue::Weiss, 5);
    // Ein Geisterhirsch entsteht und springt in Boegen zum Opfer
    const float on = Ease(t, START + 26, START + 50);
    if (on > 0 && t < DRIN + 4)
    {
        const bool run = t >= LOS;
        const float u = Ease(t, LOS, DRIN + 2);
        Vec p{66, -18};
        if (run)
        {
            p.x += (f.MX - 60) * u;
            p.y += f.Floor(p.x) * std::min(1.0f, u * 4) - 76 * std::fabs(std::sin(u * PI * 1.5f));
        }
        WinterStag(H, W, p, 1.5f, 0.4f + std::max(0.0f, t - LOS) * 0.5f, 225 * on * (1 - Ease(t, DRIN, DRIN + 4)));
        for (s32 j = 0; j < 12 && run; ++j)
        {
            Rnd g(271, j, static_cast<s32>(std::floor(o)));
            H.Dot({p.x - 26 - 7 * j + g.Range(-5, 5), p.y - 8 + g.Range(-6, 6) + g.Range(-6, 6)}, 2, 200 * (1 - j / 12.0f) * Ease(t, LOS, LOS + 5));
        }
    }
    if (t < LOS)
    {
        return;
    }
    for (s32 i = 0; i < 5; ++i) // Hufspuren leuchten
    {
        const float x = f.MX * (0.25f + 0.19f * i), t0 = LOS + 4 + 5 * i;
        const float a = Ease(t, t0, t0 + 3) * (1 - Ease(t, t0 + 14, t0 + 28));
        Ring(W, {x, f.Floor(x)}, 9, 3, 230 * a, 2);
    }
    // Lichtvorhang huellt das Opfer ein
    const float c = Ease(t, DRIN - 2, DRIN + 10) * f.out;
    for (s32 n = 0; n < 18 && c > 0; ++n)
    {
        const float a = n * 2 * PI / 18 + o * 0.07f;
        const float x = f.MX + 44 * std::cos(a), y = f.FV + 2 + 6 * std::sin(a), h = 88 + 18 * std::sin(n * 1.9f + o * 0.14f);
        Light& l = n % 3 == 0 ? f.L(Hue::Gruen, 9) : (n % 3 == 1 ? H : f.L(Hue::Lila, 9));
        for (s32 s = 0; s < 5; ++s)
        {
            l.Line({x + 1.2f * s, y - h * s / 5}, {x + 1.2f * s + 2, y - h * (s + 1) / 5}, 200 * c * (1 - s / 5.5f), 5);
        }
    }
}

// ---- 4: Lawine ----

inline void WinterLawine(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& W = f.L(Hue::Weiss, 7);
    Light& L = f.L(Hue::Blau, 9);
    // Abe trommelt: Schockringe am Boden, Eisbrocken heben ab
    const float drum = std::min(1.0f, f.on * 2) * (1 - Ease(t, LOS - 4, LOS + 4));
    for (s32 n = 0; n < 2; ++n)
    {
        const float u = WinterMod(o, 12) + 12 * n;
        if (u < 16)
        {
            Ring(W, {14, 0}, 8 + 7.5f * u, 2 + 1.4f * u, 230 * drum * (1 - u / 16), 2);
        }
    }
    // Statt des Bebens der Vorlage: Schnee huepft auf dem Boden
    const float shake = Ease(t, START + 20, LOS) * (1 - Ease(t, LOS, LOS + 10));
    for (s32 i = 0; i < 26 && shake > 0; ++i)
    {
        Rnd q(285, i);
        const float x = q.Range(-90, 118), h = q.Range(4, 13) * shake;
        W.Dot({x, 1 - h * std::fabs(std::sin(o * 0.65f + q.Range(-0.8f, 0.8f)))}, 1.3f, 200 * shake);
    }
    for (s32 i = 0; i < 12; ++i)
    {
        Rnd q(281, i);
        const float up = Ease(t, START + 5 * i, START + 5 * i + 20) * (1 - Ease(t, LOS, LOS + 6));
        if (up > 0)
        {
            const Vec p{-80.0f + 17 * i, -q.Range(26, 96) * up + 3 * std::sin(o * 0.25f + i)};
            const float s = q.Range(5, 11), a = o * q.Range(-0.06f, 0.06f) + i;
            Shape rock;
            for (s32 n = 0; n < 5; ++n)
            {
                rock.push_back({p.x + s * q.Range(0.7f, 1.2f) * std::cos(a + n * 1.26f), p.y + s * std::sin(a + n * 1.26f)});
            }
            Poly(L, rock, 170 * up);
            Closed(W, rock, 235 * up);
        }
    }
    // Yeti-Schatten steht hinter Abe
    const float y = Ease(t, START + 24, LOS - 8) * (1 - Ease(t, LOS + 4, LOS + 16));
    if (y > 0)
    {
        const Tf P{{6, -8}, std::min(1.9f, std::max(0.9f, (-20 - f.top) / 92)) + 0.1f * std::sin(o * 0.3f)};
        Fill(f.B(Hue::Grau, 8), P, {{-34, 0}, {-38, -34}, {-30, -58}, {-14, -70}, {-10, -86}, {0, -92}, {12, -86}, {16, -70}, {32, -60}, {40, -34}, {34, 0}, {24, -20}, {18, 0}, {-16, 0}, {-22, -20}}, 120 * y);
        f.B(Hue::Rot, 4).Dot(P(-4, -80), 4, 255 * y);
        f.B(Hue::Rot, 4).Dot(P(6, -80), 4, 255 * y);
    }
    if (t < LOS)
    {
        return;
    }
    // Lawine: Wolkenfront waelzt sich zum Opfer
    const float go = Ease(t, LOS, DRIN + 2), fade = 1 - Ease(t, DRIN + 8, DRIN + 34);
    if (go > 0 && fade > 0)
    {
        const float head = -70 + (f.MX + 120) * go;
        for (s32 i = 0; i < 46; ++i)
        {
            Rnd q(282, i);
            const float back = std::pow(q.Range(0, 1), 1.4f) * 190;
            const float x = head - back + 6 * std::sin(o * 0.5f + i);
            const float h = 64 * (1 - back / 230) * q.Range(0.4f, 1), r = q.Range(9, 20) * (1.1f - back / 300);
            if (x > -80)
            {
                (i % 3 ? W : L).Dot({x, f.Floor(x) - 4 - h * std::fabs(std::sin(o * 0.22f + i))}, r, (i % 3 ? 105 : 150) * fade);
            }
        }
        for (s32 i = 0; i < 22 && t < DRIN + 4; ++i)
        {
            Rnd q(283, i, static_cast<s32>(std::floor(o / 2)));
            const float x = head + q.Range(-14, 26);
            W.Dot({x, f.Floor(x) - q.Range(4, 96)}, 1.9f, 240 * fade);
        }
    }
    // Schneehuegel, aus dem es dampft und rieselt
    const float v = Ease(t, DRIN - 2, DRIN + 6) * (1 - Ease(t, ENDE - 20, ENDE - 6));
    if (v > 0)
    {
        const Shape hill = Map({{f.MX, f.FV}}, {{-78, 4}, {-56, -20}, {-34, -44}, {-8, -56}, {18, -48}, {44, -24}, {68, 4}});
        Poly(L, hill, 140 * v);
        Line(W, hill, 235 * v, 2);
        for (s32 i = 0; i < 10; ++i)
        {
            const float x = WinterSign(i) * WinterMod(o * 1.2f + i * 7, 40) * 1.5f;
            W.Dot({f.MX - 8 + x, f.FV - 54 + std::fabs(x) * 0.92f}, 2, 210 * v);
        }
    }
}

// ---- 5: Schwerter ----

inline void WinterSword(Light& l, Light& w, Vec p, float a, float s, float v)
{
    const Tf P{p, s, a}; // Spitze zeigt nach +x
    Fill(l, P, {{-8, -2.6f}, {22, -2.2f}, {30, 0}, {22, 2.2f}, {-8, 2.6f}}, v * 0.7f, v, &w);
    w.Line(P(-6, 0), P(26, 0), v);
    w.Line(P(-9, -7), P(-9, 7), v, 3 * s);
    l.Line(P(-9, 0), P(-18, 0), v, 3 * s);
    w.Dot(P(-19, 0), 2.4f * s, v);
}

inline void WinterSchwerter(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& L = f.L(Hue::Blau);
    Light& W = f.L(Hue::Weiss, 5);
    // Thron aus Eiszacken waechst hinter ihm, ein Glitzern wandert darueber
    const float throne = Ease(t, START, START + 34) * (1 - Ease(t, LOS + 10, LOS + 26));
    if (throne > 0)
    {
        Light& ice = f.B(Hue::Tief, 9);
        Light& rim = f.B(Hue::Tuerkis);
        for (s32 i = 0; i < 9; ++i)
        {
            const float x = -44.0f + 13 * i, h = (70 + 74 * std::sin(PI * i / 8) + 14 * (i % 2)) * throne;
            const Vec tip{x + (i - 4) * 1.6f, -h};
            const Shape spike{{x - 8, 3}, {x - 6, -h * 0.75f}, tip, {x + 6, -h * 0.7f}, {x + 8, 3}};
            Poly(ice, spike, 150 * throne);
            Line(rim, spike, 150 * throne);
            const float glint = std::max(0.0f, std::sin(o * 0.13f - i * 0.7f) * 4 - 3) * throne;
            rim.Line({tip.x - 7 * glint, tip.y}, {tip.x + 7 * glint, tip.y}, 255 * glint);
            rim.Line({tip.x, tip.y - 9 * glint}, {tip.x, tip.y + 9 * glint}, 255 * glint);
        }
    }
    // Zehn Eisschwerter faechern sich auf, richten sich nach vorn, zielen ab LOS und schiessen los
    for (s32 i = 0; i < 10; ++i)
    {
        const float on = Ease(t, START + 14 + 4 * i, START + 24 + 4 * i);
        if (on <= 0)
        {
            continue;
        }
        const float a0 = -PI + 0.32f * i + 0.06f, t0 = LOS + 3 + 1.8f * i;
        const Vec home{8 + 98 * std::cos(a0), f.Sky(-76 + 84 * std::sin(a0), 14 + 5.0f * (i % 3))};
        Vec goal;
        float aim = 0.1f, turn = Ease(t, LOS - 14 + i, LOS - 4 + i);
        if (t >= LOS)
        {
            goal = {f.MX - 8 + 5 * ((i * 7) % 5 - 2), f.MY - 26 + 6 * ((i * 3) % 9)};
            const float to = std::atan2(goal.y - home.y, goal.x - home.x);
            aim += (to - aim) * Ease(t, LOS, t0);
        }
        const float a = a0 + (aim - a0) * turn;
        const Vec wait{home.x - 10 * turn * std::cos(aim), home.y - 10 * turn * std::sin(aim)};
        const float k = (t - t0) / 7;
        if (k < 0)
        {
            WinterSword(L, W, {wait.x, wait.y + 2 * std::sin(o * 0.2f + i)}, a, 1.15f * on, 235 * on);
        }
        else if (k < 1)
        {
            const Vec p = Mix(wait, goal, k);
            WinterSword(L, W, p, aim, 1.2f, 255);
            W.Line(Mix(wait, goal, std::max(0.0f, k - 0.35f)), p, 160, 2);
        }
        else
        {
            Spray(W, goal, t - t0 - 7, 8, 290 + i, f.FV, 2, 6, PI * 0.7f, PI * 1.4f, 12, 0.2f, 1.8f);
            const float v = 1 - Ease(t, DRIN + 14, DRIN + 24); // steckt fest
            if (v > 0)
            {
                WinterSword(L, W, {goal.x - 24 * std::cos(aim), goal.y - 24 * std::sin(aim)}, aim + 0.05f * std::sin(o * 2.4f) * (1 - Ease(t - t0, 7, 18)), 1.1f, 225 * v);
            }
        }
    }
    // Frostsiegel: Krone ueber dem Opfer, Eisring am Boden
    const float v = Ease(t, DRIN + 14, DRIN + 26) * f.out;
    if (v > 0)
    {
        const Tf P{{f.MX - 2, f.MY - 66 + 3 * std::sin(o * 0.2f)}, 1.6f};
        Fill(L, P, {{-12, 5}, {-13, -7}, {-7, -1}, {-4, -11}, {0, -2}, {4, -11}, {7, -1}, {13, -7}, {12, 5}}, 200 * v, 255 * v, &W);
        for (s32 n = 0; n < 12; ++n)
        {
            const float a = n * PI / 6 + o * 0.03f;
            const Vec p{f.MX + 56 * std::cos(a), f.FV + 9 * std::sin(a)};
            W.Line(p, {p.x + 4 * std::cos(a), p.y - 12 - 5 * (n % 2)}, 220 * v, 2);
        }
        Ring(W, {f.MX, f.FV}, 56, 9, 190 * v);
    }
}

// n = 0: Effekt aus chant_themes.py, 1..5: aus chant_themes_mehr.py
inline void DrawWinter(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            WinterEiszeit(f);
            break;
        case 1:
            WinterSchneeball(f);
            break;
        case 2:
            WinterSchlitten(f);
            break;
        case 3:
            WinterPolarlicht(f);
            break;
        case 4:
            WinterLawine(f);
            break;
        case 5:
            WinterSchwerter(f);
            break;
        default:
            break;
    }
}

} // namespace Chant
} // namespace Netplay
