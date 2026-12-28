#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Japan. Vorlage: sprite-tool/chant_themes_4.py.
namespace Netplay {
namespace Chant {

// ---- 0: Schattenklone ----

inline void JapanNinja(Stage& f, Vec p, float s, float a, float v, float t, float wurf = 0)
{
    Light &S = f.L(Hue::Tief, 5), &H = f.L(Hue::Lila, 4), &R = f.L(Hue::Rot, 4);
    const Tf P{p, s, a};
    Fill(S, P, {{-7, -12}, {5, -13}, {8, -4}, {6, 5}, {16, 14}, {12, 18}, {1, 9}, {-8, 18}, {-17, 18}, {-6, 5}}, v * 0.85f, v, &H);
    Fill(S, P, Oval(3, -20, 7, 7.5f, 14), v * 0.9f, v, &H);
    f.L(Hue::Weiss, 5).Line(P(3, -21), P(9, -20), v, 2);
    for (s32 j = 0; j < 2; ++j) // Stirnband
    {
        Shape band{P(-3, -23)};
        for (s32 k = 1; k < 5; ++k)
        {
            band.push_back(P(-3.0f - 6 * k, -23 + 2.5f * j + 2.6f * std::sin(t * 0.5f - k + j)));
        }
        Line(R, band, v, 2);
    }
    H.Line(P(3, -9), P(13 + 6 * wurf, -12 - 9 * (1 - wurf)), v, 3);
    H.Line(P(-9, -21), P(-1, -8), v * 0.7f, 2);
}

inline void JapanWurfstern(Light& l, Vec p, float r, float a, float v)
{
    for (s32 j = 0; j < 4; ++j)
    {
        Fill(l, {p, r, a + j * PI / 2}, {{0, 0}, {0.3f, -0.36f}, {1.1f, 0}, {0.36f, 0.1f}}, v);
    }
    PolyOver(l, Oval(p.x, p.y, r * 0.16f, r * 0.16f, 8), 0);
}

inline void JapanPuff(Stage& f, Vec p, float u, s32 n, float r = 1)
{
    if (u < 0 || u >= 18)
    {
        return;
    }
    for (s32 i = 0; i < 9; ++i)
    {
        Rnd q(451, n, i);
        const float a = q.Range(0, 2 * PI);
        f.B(Hue::Grau, 7).Dot({p.x + u * 1.7f * r * std::cos(a), p.y + u * 1.1f * r * std::sin(a) - u * 0.4f}, (6 + 0.6f * u) * r, 190 * (1 - u / 18));
    }
}

inline void JapanSchattenklone(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &W = f.L(Hue::Weiss, 5), &E = f.L(Hue::Eis, 5), &Bk = f.B(Hue::Weiss, 16);
    const float v = f.on * (1 - Ease(t, DRIN + 16, DRIN + 40));
    const Vec m{74, f.Sky(-176, 48)}; // Mondsichel
    Bk.Dot(m, 46, 200 * v);
    PolyOver(Bk, Oval(m.x + 19, m.y - 13, 43, 43, 32), 0);
    const float z = Ease(t, START + 6, START + 20) * (1 - Ease(t, LOS - 8, LOS)); // Handzeichen
    if (z > 0)
    {
        Ring(E, f.hand, 22, 22, 230 * z, 2, o * 0.1f, o * 0.1f + 2 * PI * z);
        for (s32 j = 0; j < 3; ++j)
        {
            const float a = o * 0.1f + j * 2 * PI / 3;
            E.Line(Polar(f.hand, 22, 22, a), Polar(f.hand, -22, -22, a + 0.5f), 150 * z);
        }
    }
    // Fuenf Klone verpuffen ins Bild, springen los und werfen
    constexpr Vec kPlatz[5] = {{-74, -20}, {92, -20}, {-48, -106}, {118, -98}, {34, -152}};
    for (s32 i = 0; i < 5; ++i)
    {
        const Vec p{kPlatz[i].x, std::max(kPlatz[i].y, f.top + 40)};
        const float t0 = START + 20.0f + 8 * i, ab = LOS + 2.0f * i, k = (t - ab) / 21;
        JapanPuff(f, p, t - t0, i);
        if (t0 + 3 <= t && t < ab)
        {
            JapanNinja(f, p, 1.25f, 0, 235 * Ease(t, t0 + 3, t0 + 9), o + 5 * i);
        }
        if (t < LOS)
        {
            continue;
        }
        const Vec ziel{f.MX - 92 + 44 * i, f.FV - 104 - 26 * (i % 2)};
        const float hoch = f.Sky(-264, 30);
        const auto bahn = [&](float u) { return Bezier(p, {p.x + 90, hoch}, {ziel.x - 70, std::min(hoch, ziel.y - 30)}, ziel, u); };
        if (k >= 0 && k < 1)
        {
            for (s32 j = 3; j > 0; --j)
            {
                if (k > 0.06f * j)
                {
                    f.L(Hue::Lila, 4).Dot(bahn(k - 0.06f * j), 9.0f - 2 * j, 80);
                }
            }
            JapanNinja(f, bahn(k), 1.25f, 2 * PI * Ease(k, 0.1f, 0.8f), 240, o, Ease(k, 0.6f, 1));
        }
        JapanPuff(f, ziel, t - ab - 21, i + 10);
    }
    for (s32 i = 0; i < 22 && t >= LOS; ++i) // Wurfsterne von allen Seiten
    {
        Rnd q(452, i);
        const float ab = LOS + 15 + 0.9f * i, u = (t - ab) / 9, a = -PI + PI * q.Range(0.04f, 0.96f);
        const Vec von{f.MX + 190 * std::cos(a), f.MY + 170 * std::sin(a)};
        const Vec nach{f.MX + q.Range(-15, 13), f.MY + q.Range(-30, 28)};
        if (u >= 0 && u < 1)
        {
            const Vec p = Mix(von, nach, u);
            E.Line(Mix(von, nach, std::max(0.0f, u - 0.25f)), p, 130);
            JapanWurfstern(W, p, 9, o * 0.9f + i, 255);
        }
        else if (u >= 1 && t < DRIN + 26)
        {
            Spray(E, nach, t - ab - 9, 4, 453 + i, f.FV, 1, 4, -PI, PI, 8, 0.1f, 1.3f);
        }
    }
    for (s32 n = 0; n < 4; ++n) // grosse Rauchwolke
    {
        JapanPuff(f, {f.MX - 30 + 20 * n, f.MY + 10 - 16 * (n % 2)}, (t - DRIN + 2) * 0.6f, 20 + n, 2);
    }
    const float r = Ease(t, DRIN + 14, DRIN + 24) * f.out;
    for (s32 j = 0; j < 4 && r > 0; ++j)
    {
        const float a = o * 0.14f + j * PI / 2;
        JapanWurfstern(std::sin(a) > 0 ? W : f.B(Hue::Eis), Polar({f.MX - 2, f.MY - 10}, 44, 12, a), 9, o * 0.5f, 245 * r);
    }
}

// ---- 1: Hoellentor ----

inline void JapanKeule(Stage& f, Vec p, float s, float a, float v)
{
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gold, 5), &R = f.L(Hue::Rot, 7);
    const Tf P{p, s, a};
    Fill(R, P, {{-4, 0}, {4, 0}, {13, -62}, {9, -72}, {-9, -72}, {-13, -62}}, v * 0.6f, v, &O);
    for (const float y : {-20.0f, -34.0f, -48.0f, -62.0f})
    {
        for (const float x : {-0.6f, 0.0f, 0.6f})
        {
            G.Dot(P(x * (4 - 9 * y / 62), y), 2.2f * s, v);
        }
    }
    O.Line(P(0, 2), P(0, 24), v, 6 * s);
    Ring(G, P(0, 27), 4 * s, 4 * s, v, 2);
    Fill(R, P, {{-11, 5}, {10, 4}, {13, 12}, {11, 21}, {-9, 22}, {-13, 13}}, v * 0.95f, v, &O); // Faust
    for (const float y : {9.0f, 13.0f, 17.0f})
    {
        O.Line(P(-10, y), P(8, y - 0.5f), v);
    }
}

inline void JapanHoellentor(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.65f);
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gelb, 5), &Bk = f.B(Hue::Feuer, 12), &BG = f.B(Hue::Gelb, 8), &K = f.B(Hue::Rot, 5);
    const float v = Ease(t, START, START + 22) * (1 - Ease(t, LOS + 12, LOS + 32));
    const float cx = 40, auf = Ease(t, START + 22, START + 48);
    if (v > 0) // Torii, dazwischen gluehendes Tor
    {
        const float y = 6 + 60 * (1 - v), d = y + f.Sky(-176, 8);
        for (s32 j = 0; j < 9; ++j)
        {
            Flamme(Bk, BG, {cx - 48 + 12 * j, 2}, (56.0f + 34 * (j % 3)) * auf, 13, o, 130 * v * auf, static_cast<float>(j));
        }
        for (const float sx : {-1.0f, 1.0f})
        {
            K.Line({cx + sx * 58, d + 34}, {cx + sx * 68, y}, 250 * v, 9);
            K.Line({cx + sx * 66, y - 7}, {cx + sx * 70, y}, 250 * v, 14);
        }
        K.Poly({{cx - 96, d - 6}, {cx - 60, d + 5}, {cx + 60, d + 5}, {cx + 96, d - 6}, {cx + 90, d + 13}, {cx + 58, d + 19}, {cx - 58, d + 19}, {cx - 90, d + 13}}, 250 * v);
        K.Line({cx - 74, d + 42}, {cx + 74, d + 42}, 250 * v, 7);
        K.Line({cx, d + 18}, {cx, d + 40}, 250 * v, 8);
        for (s32 j = 0; j < 3; ++j) // Papierzacken am Seil
        {
            const float x = cx - 34 + 34 * j;
            f.B(Hue::Weiss, 3).Path({{x, d + 48}, {x + 7, d + 54}, {x, d + 60}, {x + 7, d + 66}}, 225 * v, 3);
        }
        const float e = Ease(t, START + 40, START + 54); // Fratze im Tor
        if (e > 0)
        {
            const Tf P{{cx + 2, -92}, 1.5f};
            for (const float sx : {-1.0f, 1.0f})
            {
                Fill(G, P, {{sx * 4, 0}, {sx * 17, -8 * e}, {sx * 16, 1}, {sx * 8, 4}}, 250 * v * e);
                Fill(O, P, {{sx * 13, -14}, {sx * 21, -20}, {sx * 23, -36}, {sx * 27, -18}, {sx * 20, -9}}, 190 * v * e, 255 * v * e);
                Fill(G, P, {{sx * 8, 14}, {sx * 11, 14}, {sx * 10, 3 + 5 * (1 - e)}}, 250 * v * e);
            }
            O.Path({P(-15, 14), P(-6, 16), P(6, 16), P(15, 14)}, 235 * v * e, 3);
        }
    }
    for (s32 i = 0; i < 30; ++i) // Glut
    {
        Rnd q(461, i);
        const float u = Mod(o + q.Range(0, 40), 40) / 40;
        O.Dot({q.Range(f.left, f.right) + 12 * std::sin(o * 0.1f + i), -250 * u * q.Range(0.5f, 1)}, 1.6f, 220 * f.on * f.out * (1 - u));
    }
    if (t < LOS)
    {
        return;
    }
    const float x0 = std::min(114.0f, f.MX * 0.3f);
    for (s32 i = 0; i < 17; ++i) // Feuerspur laeuft ueber den Boden
    {
        const float u = t - (LOS + 1.5f * i), x = x0 + (f.MX + 50 - x0) * i / 16;
        if (u >= 0 && u < 22)
        {
            Flamme(O, G, {x, f.Floor(x) + 3}, 40 * Ease(u, 0, 4) * (1 - u / 22), 9, o, 225, static_cast<float>(i));
        }
    }
    // Riesenkeule holt aus und schlaegt dreimal zu
    const float sl = Ease(t, LOS + 8, LOS + 16) * (1 - Ease(t, DRIN + 27, DRIN + 36));
    float a = -1.25f + 0.1f * std::sin(o * 0.2f);
    for (s32 n = 0; n < 3; ++n)
    {
        const float h = DRIN + 10.0f * n, u = t - h;
        if (u >= -5 && u < 5)
        {
            a = -1.25f + 2.55f * (u < 0 ? Ease(u, -5, 0) : 1 - 0.9f * Ease(u, 1, 5));
        }
        if (u >= 0 && u < 6)
        {
            f.look.jerkY = 9 * (1 - u / 6);
        }
        if (u >= 0 && u < 16)
        {
            const float r = std::pow(u, 0.85f), w = 1 - u / 16;
            Ring(O, {f.MX, f.FV - 2}, 9 * r, 2 * r, 250 * w, 4);
            Stern(G, {f.MX - 4, f.MY - 34}, 44 * w, 255 * w, 0.4f * n);
            Spray(O, {f.MX, f.FV - 6}, u, 14, 462 + n, f.FV, 2, 7, -PI, 0, 16, 0.3f, 2);
        }
    }
    if (sl > 0)
    {
        JapanKeule(f, {f.MX - 92, f.MY - 44}, 1.45f, a, 245 * sl);
    }
    const float r = Ease(t, DRIN + 30, DRIN + 38) * f.out;
    for (s32 j = 0; j < 7 && r > 0; ++j)
    {
        Flamme(Bk, BG, {f.MX - 42 + 14 * j, f.FV + 3}, 44 * r, 9, o, 200 * r, static_cast<float>(j));
    }
}

// ---- 2: Fuchsfeuer ----

inline void JapanFuchskopf(Stage& f, Vec p, float s, float a, float maul, float v)
{
    Light &W = f.L(Hue::Eis, 6), &E = f.L(Hue::Weiss, 4), &B = f.L(Hue::Blau, 9), &R = f.L(Hue::Rot, 4);
    const Tf P{p, s, a};
    for (s32 j = 0; j < 7; ++j) // Feuermaehne
    {
        B.Poly({P(-16.0f - 2 * (j % 2), -14.0f + 6 * j), P(-38 - 9 * std::sin(f.o * 0.5f + j), -17.0f + 7 * j), P(-14, -8.0f + 6 * j)}, v * 0.6f);
    }
    Fill(W, P, {{-16, -14}, {-13, -34}, {-4, -17}, {2, -18}, {8, -33}, {11, -13}, {22, -5}, {40, -1}, {40, 2}, {20, 6}, {0, 7}, {-14, 14}}, v * 0.5f, v, &E);
    Fill(W, P, {{-14, 14}, {0, 7 + 9 * maul}, {18, 7 + 15 * maul}, {33, 4 + 20 * maul}, {30, 9 + 22 * maul}, {10, 14 + 15 * maul}, {-10, 20}}, v * 0.5f, v, &E);
    Fill(E, P, {{5, -7}, {15, -4}, {9, -2}}, v);
    E.Dot(P(39, -1), 2.4f * s, v);
    R.Line(P(1, -13), P(5, -10), v, 2);
    R.Line(P(-6, 2), P(4, 3), v, 2);
    R.Line(P(-7, 6), P(3, 6), v, 2);
    for (const float x : {15.0f, 22.0f, 29.0f, 36.0f})
    {
        Fill(E, P, {{x - 2, 4}, {x + 2, 3}, {x + 0.5f, 10}}, v);
        Fill(E, P, {{x - 5, 6 + 16 * maul}, {x - 2, 6 + 17 * maul}, {x - 3, 1 + 14 * maul}}, v * maul);
    }
}

inline void JapanFuchsfeuer(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.65f);
    Light &E = f.L(Hue::Eis, 6), &W = f.L(Hue::Weiss, 4), &B = f.L(Hue::Blau, 9), &Bk = f.B(Hue::Blau, 9), &BW = f.B(Hue::Weiss, 5);
    const float v = f.on * (1 - Ease(t, LOS + 12, LOS + 30));
    for (s32 n = 0; n < 9; ++n) // neun Schweife faechern sich hinter Abe auf
    {
        const float a = -PI / 2 + (n - 4) * 0.33f, lang = 150.0f + 12 * (4 - std::abs(n - 4));
        const float k = Ease(t, START + 4.0f * n, START + 22 + 4.0f * n) * (1 - Ease(t, LOS + 1.0f * n, LOS + 16 + 1.0f * n));
        if (k > 0 && v > 0)
        {
            Vec pts[15];
            for (s32 j = 0; j < 15; ++j)
            {
                const float u = j / 14.0f, b = a + 0.3f * std::sin(o * 0.11f + n * 0.8f - 2.4f * u) * u;
                pts[j] = Polar({-4, -40}, lang * k * u, 0.98f * lang * k * u, b);
            }
            for (s32 j = 0; j < 14; ++j)
            {
                const float u = j / 14.0f;
                (u < 0.74f ? Bk : BW).Line(pts[j], pts[j + 1], (u < 0.74f ? 95.0f + 40 * (n % 2) : 200.0f) * v, 4 + 19 * std::pow(std::max(0.0f, std::sin(PI * std::min(1.0f, u * 1.05f))), 0.8f));
            }
            Flamme(B, E, {pts[14].x, pts[14].y + 6}, 26 * k, 6, o, 235 * v, static_cast<float>(n));
        }
        // von jeder Schweifspitze loest sich ein Fuchsfeuer
        const Vec s = Polar({-4, -46}, lang, lang, a);
        const float w = (t - LOS - 1.7f * n) / 17;
        if (w >= 0 && w < 1)
        {
            const auto bahn = [&](float u) { return Bezier(s, {s.x + 120, s.y - 50 + 24 * n}, {f.MX - 150, f.MY - 200 + 24 * n}, {f.MX - 4, f.MY}, std::max(0.0f, u)); };
            for (s32 j = 0; j < 9; ++j)
            {
                B.Dot(bahn(w - 0.025f * j), 8 - 0.8f * j, 190.0f - 18 * j);
            }
            const Vec p = bahn(w);
            Flamme(B, W, {p.x, p.y + 8}, 24, 8, o, 250, static_cast<float>(n));
        }
    }
    const float g = Ease(t, DRIN - 8, DRIN) * (1 - Ease(t, DRIN + 22, DRIN + 32)); // Fuchskopf schnappt zu
    if (g > 0)
    {
        const float k = Ease(t, DRIN - 6, DRIN + 4);
        const float auf = t < DRIN + 2 ? 1 : 0.15f + (t < DRIN + 18 ? 0.8f * std::max(0.0f, std::sin((t - DRIN - 2) * 0.55f - 1.2f)) : 0);
        JapanFuchskopf(f, Mix({f.MX - 170, f.MY - 60}, {f.MX - 58, f.MY - 12}, k), 2, 0.1f, auf, 240 * g);
    }
    Spray(E, {f.MX, f.MY}, t - DRIN - 2, 30, 471, f.FV, 2, 7, -PI, PI, 24, 0.08f, 2.2f);
    const float r = Ease(t, DRIN + 24, DRIN + 34) * f.out; // Feuerkreis bleibt
    for (s32 j = 0; j < 7 && r > 0; ++j)
    {
        const float a = o * 0.09f + j * 2 * PI / 7;
        const bool vorn = std::sin(a) > 0;
        const Vec p = Polar({f.MX - 2, f.MY - 2}, 48, 15, a);
        Flamme(vorn ? B : Bk, vorn ? W : BW, {p.x, p.y + 8}, 22, 6, o, 240 * r, static_cast<float>(j));
    }
    if (t >= DRIN + 2 && t < DRIN + 20)
    {
        f.look.jerkX = 4 * std::sin(o * 1.4f);
    }
}

// ---- 3: Flussgeist ----

inline void JapanFisch(Light& l, Light& h, Vec p, float s, float a, float v, float t, float flip = 1)
{
    const Tf P{p, s, a, flip};
    const float w = 2.5f * std::sin(t * 0.6f);
    Fill(l, P, {{12, 0}, {6, -5}, {-3, -5}, {-10, -1 + w * 0.4f}, {-18, -7 + w}, {-15, w}, {-18, 6 + w}, {-10, 1 + w * 0.4f}, {-3, 5}, {6, 5}}, v * 0.75f, v, &h);
    Fill(h, P, {{3, -4}, {-3, -5}, {-1, 0}, {4, 1}}, v * 0.7f);
    Hole(h, P, Oval(8, -1, 1.3f, 1.3f, 8));
}

inline void JapanFlussgeist(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &B = f.L(Hue::Blau, 7), &W = f.L(Hue::Weiss, 4), &S = f.L(Hue::See, 8), &Bk = f.B(Hue::See, 9), &G = f.B(Hue::Moos, 5), &O = f.L(Hue::Orange, 5), &R = f.L(Hue::Rot, 5), &BB = f.B(Hue::Blau, 3);
    const float v = f.on * (1 - Ease(t, LOS + 14, LOS + 34));
    for (s32 i = 0; i < 34 && v > 0; ++i) // Regen
    {
        Rnd q(481, i);
        const float u = Mod(o * 1.6f + q.Range(0, 34), 34) / 34, x = q.Range(-130, 230), y = -276 + 270 * u;
        BB.Line({x - 6 * u, y}, {x - 6 * u - 3, y + 14}, 120 * v);
    }
    for (s32 r = 0; r < 2 && v > 0; ++r) // Wasser steigt um Abe
    {
        Shape pts;
        for (s32 j = 0; j < 39; ++j)
        {
            const float x = -124.0f + 8 * j;
            pts.push_back({x, 8 + (7 * r - 18 * v + 3.4f * std::sin(x * 0.07f + o * 0.17f + 7 * r)) * std::pow(std::max(0.0f, std::sin(PI * (x + 124) / 304)), 0.45f)});
        }
        Poly(r ? S : Bk, pts, 130 * v);
        Line(r ? W : BB, pts, 190 * v, 2);
    }
    constexpr float kRose[3] = {-86, 72, 134};
    for (s32 i = 0; i < 3 && v > 0; ++i) // Seerosen
    {
        const Vec p{kRose[i] + 5 * std::sin(o * 0.05f + i), -9 * v + 3 * std::sin(o * 0.17f + i)};
        Fill(G, {p, 1.15f}, Oval(0, 0, 17, 4.5f, 18, 0.3f, 6), 230 * v, 255 * v, &f.B(Hue::Gruen, 4));
        for (s32 j = 0; j < 5 && i != 1; ++j)
        {
            const float x = -9 + 4.5f * j;
            Fill(f.B(Hue::Pink, 5), {p}, {{0, -2}, {x - 2, -11}, {x, -16}, {x + 2, -11}}, 220 * v);
        }
    }
    const float zk = f.on * (1 - Ease(t, LOS - 4, LOS + 6));
    for (s32 n = 0; n < 2 && zk > 0; ++n) // zwei Koi springen im Kreis um Abe
    {
        const float a = o * 0.1f + n * PI;
        const Vec m{16, -78};
        JapanFisch(n ? R : O, W, Polar(m, 76, 48, a), 1.35f, a + PI / 2, 240 * zk, o + 7 * n);
        for (s32 j = 1; j < 9; ++j)
        {
            B.Dot(Polar(m, 76, 48, a - 0.16f * j - 0.2f), 5 - 0.5f * j, 170 * zk * (1 - j / 9.0f));
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Wasserdrache schiesst zum Opfer
    const float k = Ease(t, LOS, DRIN), z = 1 - Ease(t, DRIN, DRIN + 10), start = std::min(60.0f, f.MX * 0.3f);
    if (k > 0 && z > 0)
    {
        const auto bahn = [&](float u) {
            return Vec{start + (f.MX - start) * u, f.FV * u - 60 - 95 * std::sin(PI * u) + 17 * std::sin(9 * u + o * 0.1f) * std::sin(PI * u)};
        };
        Vec pts[30];
        const float schwanz = std::max(0.0f, k - 0.62f);
        for (s32 j = 0; j < 30; ++j)
        {
            pts[j] = bahn(schwanz + (k - schwanz) * j / 29);
        }
        for (s32 j = 0; j < 29; ++j)
        {
            const float w = 19 * std::pow(std::max(0.0f, std::sin(PI * std::min(1.0f, 0.12f + 0.8f * j / 29))), 0.7f);
            S.Line(pts[j], pts[j + 1], 210 * z, w);
            B.Line(pts[j], pts[j + 1], 170 * z, w * 0.55f);
            if (j % 3 == 0 && j)
            {
                const float d = std::atan2(pts[j + 1].y - pts[j].y, pts[j + 1].x - pts[j].x), c = std::cos(d), s = std::sin(d), h = w * 0.5f;
                W.Line({pts[j].x + h * s, pts[j].y - h * c}, {pts[j].x + (h + 8) * s - 5 * c, pts[j].y - (h + 8) * c - 5 * s}, 235 * z, 2);
            }
        }
        const Tf P{pts[29], 1.35f, std::atan2(pts[29].y - pts[27].y, pts[29].x - pts[27].x)};
        Fill(B, P, {{-10, -9}, {4, -9}, {12, -4}, {26, -4}, {27, 0}, {12, 2}, {22, 8}, {18, 11}, {2, 8}, {-10, 9}}, 225 * z, 255 * z, &W);
        for (const float y : {-8.0f, -4.0f})
        {
            W.Path({P(0, y), P(-12, y - 9), P(-22, y - 8)}, 250 * z, 2);
        }
        W.Path({P(24, -3), P(34, -9 + 3 * std::sin(o * 0.5f)), P(44, -4)}, 220 * z);
        Hole(B, P, Oval(7, -5, 2, 2, 8));
        for (s32 i = 0; i < 10; ++i)
        {
            Rnd q(482, static_cast<s32>(o), i);
            W.Dot({pts[29].x - q.Range(0, 80), pts[29].y + q.Range(-20, 26)}, q.Range(1, 2.6f), 200 * z);
        }
    }
    Spray(B, {f.MX, f.MY}, t - DRIN + 1, 34, 483, f.FV, 2, 7, -PI, 0, 22, 0.3f, 2.6f);
    // Wasserkugel hebt das Opfer hoch, Fische schwimmen darin
    const float fall = Ease(t, ENDE - 17, ENDE - 10), h = Ease(t, DRIN + 2, DRIN + 20) * (1 - fall * fall);
    f.look.jerkY = -42 * h + 4 * h * std::sin(o * 0.2f);
    const float g = Ease(t, DRIN - 2, DRIN + 10) * (1 - Ease(t, ENDE - 18, ENDE - 14));
    if (g > 0)
    {
        const Vec c{f.MX - 2, f.MY + f.look.jerkY - 2};
        const float r = 57 * g;
        Shape rand;
        for (s32 j = 0; j < 40; ++j)
        {
            const float a = 2 * PI * j / 40;
            rand.push_back({c.x + (r + 2.4f * std::sin(4 * a + o * 0.3f)) * std::cos(a), c.y + (r + 2.4f * std::sin(3 * a - o * 0.25f)) * std::sin(a)});
        }
        Poly(S, rand, 110 * g);
        Closed(B, rand, 235 * g, 3);
        Ring(W, c, r - 9, r - 9, 220 * g, 3, -2.6f, -1.9f);
        Light* const farbe[3] = {&O, &W, &R};
        for (s32 n = 0; n < 3; ++n)
        {
            const float a = o * (0.075f + 0.02f * n) + 2.1f * n;
            JapanFisch(*farbe[n], W, {c.x + 36 * std::cos(a), c.y - 22 + 20 * n}, 0.8f, 0, 235 * g * Ease(t, DRIN + 8, DRIN + 16), o + 9 * n, std::sin(a) < 0 ? 1.0f : -1.0f);
        }
        for (s32 i = 0; i < 9; ++i)
        {
            Rnd q(484, i);
            const float u = Mod(o + q.Range(0, 26), 26) / 26;
            Ring(W, {c.x + q.Range(-30, 30), c.y + 42 - 84 * u}, 2.4f, 2.4f, 210 * g * std::sin(PI * u));
        }
    }
    const float u = t - (ENDE - 16);
    Spray(B, {f.MX, f.MY - 26}, u, 40, 485, f.FV, 2, 7, -PI, PI, 14, 0.4f, 3);
    if (u >= 0 && u < 14)
    {
        Ring(W, {f.MX, f.FV}, 7 * u, 1.5f * u, 230 * (1 - u / 14), 3);
    }
}

// ---- 4: Laternenfest ----

inline void JapanLaterne(Stage& f, Light& l, Light& kern, Vec p, float s, float v, float seed, float gesicht = 0)
{
    const float o = f.o;
    const Tf P{p, s, 0.1f * std::sin(o * 0.1f + seed)};
    const float leucht = 0.72f + 0.14f * std::sin(o * 0.37f + seed * 2) + 0.1f * std::sin(o * 0.91f + seed);
    Fill(l, P, {{-6, -13}, {6, -13}, {11, -6}, {11, 6}, {6, 13}, {-6, 13}, {-11, 6}, {-11, -6}}, v * 0.55f * leucht, v);
    if (s < 2)
    {
        Fill(kern, P, Oval(0, 1, 4.5f, 7, 12), v * leucht);
    }
    for (const float y : {-7.0f, 0.0f, 7.0f})
    {
        const float x = 10.6f - std::fabs(y) * 0.15f;
        l.Line(P(-x, y), P(x, y), v * 0.85f);
    }
    l.Line(P(-5, -15), P(5, -15), v, 2 * s);
    l.Line(P(-5, 14.5f), P(5, 14.5f), v, 2 * s);
    kern.Line(P(0, 16), P(1.5f * std::sin(o * 0.2f + seed), 22), v * 0.8f, 2);
    if (gesicht > 0)
    {
        Light &W = f.L(Hue::Weiss, 4), &R = f.L(Hue::Rot, 5);
        const float auf = 1 - 0.9f * std::max(0.0f, 1 - std::fabs(Mod(o, 34) - 30) / 3);
        Fill(W, P, Oval(1, -5, 5, 4.4f * auf), v * gesicht);
        Hole(W, P, Oval(1 + 1.5f * std::sin(o * 0.13f), -5, 2, 2.6f * auf, 10));
        Fill(R, P, {{-7, 3}, {8, 2}, {6, 7}, {0, 9}, {-6, 7}}, v * gesicht);
        const Vec z[4] = {{0, 5}, {2, 13}, {6 + 2 * std::sin(o * 0.3f), 19}, {10 + 4 * std::sin(o * 0.3f), 20 + 2 * std::cos(o * 0.3f)}};
        for (s32 j = 0; j < 3; ++j) // Zunge
        {
            R.Line(P(z[j]), P(z[j + 1]), v * gesicht, (5.0f - j) * s);
        }
    }
}

inline void JapanLaternenfest(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.65f);
    Light &O = f.L(Hue::Orange, 8), &G = f.L(Hue::Gelb, 5), &Bk = f.B(Hue::Orange, 9), &BG = f.B(Hue::Gelb, 5), &R = f.L(Hue::Rot, 8), &BR = f.B(Hue::Rot, 8);
    const float v = f.on * (1 - Ease(t, DRIN + 24, DRIN + 46));
    const float decke = f.Sky(-266, 8);
    for (s32 r = 0; r < 2 && v > 0; ++r) // Lichterketten spannen sich durch die Halle
    {
        const s32 n = static_cast<s32>(61 * Ease(t, START + 8.0f * r, START + 40 + 8.0f * r));
        Shape pts;
        for (s32 j = 0; j < n; ++j)
        {
            const float u = j / 60.0f;
            pts.push_back({f.left - 10 + (f.right - f.left + 20) * u, decke + 22 * r + 30 * std::sin(PI * Mod(u * 3, 1)) + 2 * std::sin(o * 0.1f + 9 * u)});
        }
        if (n > 1)
        {
            Line(BG, pts, 90 * v);
        }
        for (s32 j = 5 + 3 * r; j < n; j += 6)
        {
            JapanLaterne(f, (j / 6 + r) % 2 ? Bk : BR, BG, {pts[j].x, pts[j].y + 11}, 0.62f, 215 * v, static_cast<float>(j));
        }
    }
    for (s32 i = 0; i < 16; ++i) // Laternen steigen um Abe auf und ziehen als Strom zum Opfer
    {
        Rnd q(491, i);
        const float t0 = START + 2.6f * i, u = (t - LOS - 1.1f * i) / 22, k = Ease(t, t0, t0 + 34), seed = static_cast<float>(i);
        const float y = -40 - 172 * Mod(i * 0.381f + 0.1f, 1) + 6 * std::sin(o * 0.09f + i);
        const Vec p0{-100 + 236 * Mod(i * 0.618f, 1) + 10 * std::sin(o * 0.06f + 2 * i), 6 + (std::max(y, f.top + 18) - 6) * k};
        const float s = 0.75f + 0.5f * q.Range(0, 1);
        const bool vorn = i % 3 != 0;
        if (u < 0)
        {
            if (k > 0)
            {
                JapanLaterne(f, vorn ? (i % 2 ? O : R) : Bk, vorn ? G : BG, p0, s, 225 * k, seed);
            }
        }
        else if (u < 1)
        {
            const float w = Ease(u, 0, 1);
            const Vec p = Bezier(p0, {p0.x + 110, p0.y - 46}, {f.MX - 130, f.MY - 190 + 14 * (i % 5)}, {f.MX - 2, f.MY - 26}, w);
            JapanLaterne(f, i % 2 ? O : R, G, p, s * (1 - 0.3f * w), 240, seed);
            for (s32 j = 0; j < 4; ++j)
            {
                G.Dot({p.x - 9 * j - 8, p.y + 5 * std::sin(o * 0.4f + j + i)}, 1.6f, 160.0f - 36 * j);
            }
        }
    }
    // Sie verschmelzen zum Laternengeist, der sich ueber das Opfer stuelpt
    const float g = Ease(t, DRIN - 6, DRIN + 8) * (1 - Ease(t, ENDE - 16, ENDE - 4));
    if (g > 0)
    {
        const float hoch = 60 * Ease(t, ENDE - 26, ENDE - 4);
        JapanLaterne(f, O, G, {f.MX - 2, f.MY - 8 - 42 * (1 - Ease(t, DRIN, DRIN + 12)) - hoch}, 4.3f * (0.35f + 0.65f * g), 205 * g, 0, Ease(t, DRIN + 8, DRIN + 16));
    }
    Spray(G, {f.MX, f.MY - 10}, t - DRIN, 30, 492, f.FV, 2, 6, -PI, PI, 26, 0.03f, 1.8f);
    for (s32 i = 0; i < 24; ++i) // Gluehwuermchen
    {
        Rnd q(493, i);
        G.Dot({q.Range(f.left, f.right) + 16 * std::sin(o * 0.05f + i), q.Range(-174, -4) + 9 * std::cos(o * 0.07f + 2 * i)}, 1.4f, 210 * f.on * f.out * std::max(0.0f, std::sin(o * 0.13f + i * 1.9f)));
    }
}

inline void DrawJapan(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            JapanSchattenklone(f);
            break;
        case 1:
            JapanHoellentor(f);
            break;
        case 2:
            JapanFuchsfeuer(f);
            break;
        case 3:
            JapanFlussgeist(f);
            break;
        default:
            JapanLaternenfest(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
