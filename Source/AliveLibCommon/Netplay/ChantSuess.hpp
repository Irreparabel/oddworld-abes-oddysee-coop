#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Suessigkeiten. Vorlage: sprite-tool/chant_themes_5.py.
namespace Netplay {
namespace Chant {

// Weiss-roter Strich entlang pts. Vierecke statt Line: deren runde Enden wuerden die Streifen verwischen.
inline void SuessZuckerstange(Light& l, Light& rot, const Shape& pts, float v, float w)
{
    for (size_t j = 0; j + 1 < pts.size(); ++j)
    {
        const Vec a = pts[j], b = pts[j + 1];
        const float k = 0.5f * w / std::max(0.1f, std::hypot(b.x - a.x, b.y - a.y)), x = -(b.y - a.y) * k, y = (b.x - a.x) * k;
        (j % 2 ? rot : l).Poly({{a.x + x, a.y + y}, {b.x + x, b.y + y}, {b.x - x, b.y - y}, {a.x - x, a.y - y}}, j % 2 ? v : v * 0.8f);
    }
}

// ---- 0: Hexenhaus ----

inline void SuessHexenhaus(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &B = f.B(Hue::Ocker, 6), &Z = f.B(Hue::Weiss, 4), &R = f.B(Hue::Rot, 5), &G = f.B(Hue::Gelb, 7), &Gr = f.B(Hue::Gruen, 5);
    Light &W = f.L(Hue::Weiss, 4), &FR = f.L(Hue::Rot, 5), &FG = f.L(Hue::Gelb, 5), &FP = f.L(Hue::Rosa, 6), &FT = f.L(Hue::Tuerkis, 5);
    const float v = f.on * (1 - Ease(t, DRIN + 28, DRIN + 46));
    const Tf P{{58, 5}, 1.5f};
    if (v > 0)
    {
        float h[5];
        for (s32 j = 0; j < 5; ++j)
        {
            h[j] = Ease(t, START + 5 * j, START + 13 + 5 * j);
        }
        Fill(B, P, {{-46, 0}, {-46, -58 * h[0]}, {46, -58 * h[0]}, {46, 0}}, 135 * v * h[0], 230 * v * h[0]);
        if (h[1] > 0) // Dach mit Zuckerguss
        {
            const float y = -58 - 90 * (1 - h[1]);
            Fill(B, P, {{-60, y + 4}, {0, y - 52}, {60, y + 4}}, 165 * v * h[1], 240 * v * h[1]);
            for (const float sx : {-1.0f, 1.0f})
            {
                Shape guss;
                for (s32 j = 0; j <= 20; ++j)
                {
                    const float u = 3.0f * j;
                    guss.push_back(P(sx * u, y - 52 + 56 * u / 60 + 3 * std::fabs(std::sin(u * 0.4f))));
                }
                Line(Z, guss, 245 * v * h[1], 6);
            }
            constexpr Vec kBonbon[6] = {{-24, 22}, {0, 40}, {24, 22}, {0, 14}, {-40, 6}, {40, 6}};
            Light* const bunt[3] = {&R, &G, &Gr};
            for (s32 j = 0; j < 6; ++j)
            {
                bunt[j % 3]->Dot(P(kBonbon[j].x, y + 4 - kBonbon[j].y), 7, 245 * v * h[1]);
            }
        }
        const Shape tuer{{-12, 0}, {-12, -30}, {-6, -38}, {6, -38}, {12, -30}, {12, 0}};
        for (const float sx : {-1.0f, 1.0f}) // Fenster, Zuckerstangen am Eingang
        {
            Fill(G, P, {{sx * 20, -46}, {sx * 38, -46}, {sx * 38, -28}, {sx * 20, -28}}, (150 + 60 * std::sin(o * 0.3f + sx)) * v * h[2]);
            Z.Line(P(sx * 29, -46), P(sx * 29, -28), 240 * v * h[2], 2);
            Z.Line(P(sx * 20, -37), P(sx * 38, -37), 240 * v * h[2], 2);
            Shape stange;
            for (s32 y = 0; y <= static_cast<s32>(60 * h[3]); y += 5)
            {
                stange.push_back(P(sx * 48, static_cast<float>(-y)));
            }
            SuessZuckerstange(Z, R, stange, 245 * v, 7);
        }
        Closed(Z, Map(P, tuer), 235 * v * h[2]);
        Fill(G, P, tuer, 235 * v * Ease(t, LOS - 12, LOS));
        for (s32 i = 0; i < 5; ++i) // Rauch aus dem Schornstein
        {
            const float u = Mod(o * 0.03f + i / 5.0f, 1);
            f.B(Hue::Rosa, 10).Dot(P(26 + 8 * std::sin(u * 5), -96 - 50 * u), 7 + 13 * u, 150 * v * h[4] * (1 - u));
        }
    }
    const float zieh = Ease(t, DRIN + 4, DRIN + 14) * (1 - Ease(t, DRIN + 26, DRIN + 40));
    f.look.jerkX = -30 * zieh + 4 * zieh * std::sin(o * 0.8f);
    const float k = Ease(t, LOS, DRIN) * (1 - Ease(t, DRIN + 26, DRIN + 40));
    if (k > 0) // Zuckerstange angelt das Opfer
    {
        const Vec a = P(4, -20), z = Mix(a, {f.MX - 18 + f.look.jerkX, f.MY - 34}, k);
        const s32 n = std::max(2, std::min(70, static_cast<s32>(std::hypot(z.x - a.x, z.y - a.y) / 7)));
        const float bogen = 34 * (1 - Ease(t, DRIN, DRIN + 8));
        Shape stange;
        for (s32 j = 0; j <= n; ++j)
        {
            const float u = static_cast<float>(j) / n;
            const Vec p = Mix(a, z, u);
            stange.push_back({p.x, p.y - bogen * std::sin(PI * u)});
        }
        for (s32 j = 1; j < 13; ++j)
        {
            const float w = PI * 1.15f * j / 12;
            stange.push_back({z.x + 22 * std::sin(w), z.y + 26 - 26 * std::cos(w)});
        }
        SuessZuckerstange(W, FR, stange, 250, 9);
    }
    Light* const farbe[4] = {&FR, &FG, &FP, &FT};
    const float oben = f.Sky(f.FV - 282, -10);
    for (s32 i = 0; i < 30; ++i) // Bonbonregen
    {
        Rnd q(651, i);
        const float u = t - DRIN - i * 1.1f, v1 = 230 * f.out;
        if (u >= 0 && u < 60)
        {
            const float y = std::min(f.FV + 1, oben + 0.5f * u * u);
            const Tf Q{{f.MX + q.Range(-78, 70), y - 3}, 1, y < f.FV ? u * 0.2f + i : 0};
            Light& l = *farbe[i % 4];
            l.Dot(Q.p, 4.5f, v1 + 10 * f.out);
            Fill(l, Q, {{-4, 0}, {-10, -4}, {-10, 4}}, v1);
            Fill(l, Q, {{4, 0}, {10, -4}, {10, 4}}, v1);
        }
    }
}

// ---- 1: Gummiparade ----

inline void SuessBaer(Light& l, Light& hell, Vec p, float s, float v, float a, float quetsch)
{
    if (v < 4 || s <= 0)
    {
        return;
    }
    const Tf P{p, s, a};
    const float bx = 1 + 0.35f * quetsch, by = 1 - 0.35f * quetsch;
    const auto teil = [&](float x, float y, float rx, float ry, s32 n, float k) { // was weiter vorn liegt, verdeckt
        const Shape q = Map(P, Oval(x * bx, y * by, rx * bx, ry * by, n));
        PolyOver(l, q, v * k);
        Closed(l, q, v);
    };
    for (const float sx : {-1.0f, 1.0f})
    {
        teil(sx * 7, -31, 4, 4, 10, 0.75f);
        teil(sx * 6, -3, 5, 4, 10, 0.75f);
        teil(sx * 10, -14, 3.5f, 5, 10, 0.75f);
    }
    teil(0, -12, 10, 11, 16, 0.6f);
    teil(0, -25, 9, 8, 16, 0.7f);
    hell.Dot(P(-3.5f * bx, -26 * by), 1.2f * s, v);
    hell.Dot(P(3.5f * bx, -26 * by), 1.2f * s, v);
    Fill(hell, P, Oval(0, -22 * by, 2.6f * bx, 1.8f * by, 8), v * 0.8f);
    hell.Line(P(-6 * bx, -16 * by), P(-4 * bx, -19 * by), v, 2);
}

inline void SuessGummiparade(Stage& f)
{
    constexpr Hue kFarbe[6] = {Hue::Rot, Hue::Gelb, Hue::Gruen, Hue::Orange, Hue::Tuerkis, Hue::Pink};
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    Light& W = f.L(Hue::Weiss, 3);
    const float weg = Ease(t, ENDE - 24, ENDE - 8);
    for (s32 i = 0; i < 10; ++i) // Huepfen im Takt um Abe, dann in Reihe zum Opfer
    {
        const float da = Ease(t, START + 2 * i, START + 10 + 2 * i);
        if (da <= 0)
        {
            continue;
        }
        const float h = std::fabs(std::sin((o + 2 * i) * 0.21f)), start = LOS + 1.8f * (9 - i);
        const Vec heim{-116.0f + 27 * i + (i > 4 ? 14 : 0), 4};
        const float k = std::min(1.0f, std::max(0.0f, (t - start) / 25));
        Vec p{heim.x, heim.y - 26 * h * da};
        float q = std::max(0.0f, 0.5f - h), a = 0;
        if (k > 0) // Endplatz im Stapel: 4, 3, 2, 1
        {
            constexpr s32 kErster[4] = {0, 4, 7, 9};
            const s32 n = 9 - i, reihe = n < 4 ? 0 : (n < 7 ? 1 : (n < 9 ? 2 : 3));
            const Vec ziel{f.MX - 2 + (n - kErster[reihe] - (3 - reihe) / 2.0f) * 27, f.FV + 4 - 36 * reihe};
            if (k < 1)
            {
                const float spruenge = std::floor(std::min(5.0f, std::max(2.0f, std::fabs(ziel.x - heim.x) / 120 + 0.5f)));
                const float s = std::fabs(std::sin(PI * k * spruenge)), rest = 1 - Ease(k, 0, 0.12f);
                p = {heim.x + (ziel.x - heim.x) * k, 4 + f.FV * k - 60 * s - 36 * reihe * Ease(k, 0.66f, 1) - 26 * h * rest};
                q = std::max(0.0f, 0.4f - s) * (1 - rest);
            }
            else
            {
                q = 0.45f * std::max(0.0f, 1 - (t - start - 25) / 7) + 0.06f * std::sin(o * 0.4f);
                p = {ziel.x + 1.6f * (1 + 0.5f * reihe) * std::sin(o * 0.22f), ziel.y};
            }
        }
        if (weg > 0)
        {
            Rnd r(661, i);
            p.x += r.Range(-90, 90) * weg;
            p.y += -90 * std::sin(PI * weg) + 20 * weg;
            a = r.Range(-4, 4) * weg;
        }
        SuessBaer(f.L(kFarbe[i % 6], 6), W, p, 1.12f * da, 235 * da * (1 - weg), a, q);
    }
    for (s32 i = 0; i < 24; ++i) // Zuckerkristalle
    {
        Rnd q(662, i);
        const float x = q.Range(f.left + 20, f.right - 20);
        Stern(W, {x, q.Range(f.Sky(-264, 8), 0)}, 5 * std::max(0.0f, std::sin(o * 0.17f + i * 1.9f)), 220 * f.on * f.out);
    }
    Ringe(f.L(Hue::Pink, 6), {f.MX, f.FV}, t - DRIN, 18, 220, 1, 0.2f, 6);
    f.look.jerkY = 5 * Ease(t, DRIN - 4, DRIN + 4) * (1 - Ease(t, ENDE - 24, ENDE - 14));
}

// ---- 2: Softeis ----

inline void SuessSofteis(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    Light &C = f.L(Hue::Creme, 6), &Ro = f.L(Hue::Rosa, 6), &S = f.L(Hue::Braun, 6), &W = f.L(Hue::Weiss, 4), &R = f.L(Hue::Rot, 5), &O = f.L(Hue::Ocker, 4);
    Light &BC = f.B(Hue::Creme, 5), &BO = f.B(Hue::Ocker, 4);
    const float v = f.on * (1 - Ease(t, LOS + 14, LOS + 30));
    for (s32 i = 0; i < 6 && v > 0; ++i) // Eistueten kreisen um Abe
    {
        const float a = o * 0.06f + i * PI / 3, d = Ease(t, START + 2 * i, START + 16 + 2 * i);
        if (d <= 0)
        {
            continue;
        }
        const bool vorn = std::sin(a) > 0;
        const Tf P{{20 + 104 * d * std::cos(a), -104 + 26 * std::sin(a) - 26 * (i % 2)}, (vorn ? 1.3f : 1.0f) * d, 0.15f * std::sin(o * 0.1f + i)};
        Light& tuete = vorn ? O : BO;
        Fill(tuete, P, {{-8, 0}, {8, 0}, {0, 24}}, 170 * v, 250 * v);
        for (const float k : {-4.0f, 0.0f, 4.0f})
        {
            tuete.Line(P(k - 3, 1), P(k * 0.3f + 2, 13), 230 * v);
        }
        Light* const sorte[3] = {&Ro, &C, &S};
        for (s32 j = 0; j < 3; ++j)
        {
            Fill(vorn ? *sorte[i % 3] : BC, P, Oval(0, -3.0f - 6 * j, 9 - 2.6f * j, 5), 210 * v, 250 * v);
        }
    }
    constexpr Hue kStreusel[4] = {Hue::Rot, Hue::Gelb, Hue::Tuerkis, Hue::Pink};
    const float flug = std::max(0.0f, t - LOS);
    for (s32 i = 0; i < 44; ++i) // Streusel
    {
        Rnd q(671, i);
        const float zu = Ease(t, LOS + q.Range(0, 10), DRIN + q.Range(0, 8)), a = q.Range(0, 2 * PI) + o * 0.04f, r = q.Range(40, 150);
        const Vec ziel{f.MX + q.Range(-36, 34), f.FV - q.Range(8, 96)};
        const Vec p = Mix({20 + r * std::cos(a), -110 + 90 * std::sin(a)}, ziel, zu);
        const float b = q.Range(0, 3) + 0.1f * (o - flug + std::min(flug, 18.0f)); // drehen sich, bis sie liegen
        const Vec d{4 * std::cos(b), 4 * std::sin(b)};
        f.L(kStreusel[i % 4], 4).Line({p.x - d.x, p.y - d.y}, {p.x + d.x, p.y + d.y}, 235 * f.on * f.out, 3);
    }
    // Duese oben, Strang windet sich herunter
    const float mx = f.MX - 2, duese = f.Sky(f.FV - 260, 24);
    const float d = Ease(t, LOS, LOS + 12) * (1 - Ease(t, DRIN + 26, DRIN + 38));
    Fill(W, {{mx, duese - 22 * (1 - d)}, 1.6f}, {{-14, -14}, {14, -14}, {8, 6}, {-8, 6}}, 150 * d, 245 * d);
    const float bau = Ease(t, DRIN - 8, DRIN + 28), weg = Ease(t, ENDE - 20, ENDE - 5);
    if (t > LOS + 10 && t < DRIN + 32)
    {
        const float y0 = duese + 8, y1 = std::max(y0 + 1, std::min(f.FV - 104 * bau, y0 + (f.FV - y0 + 30) * Ease(t, LOS + 10, DRIN - 6)));
        Shape strang;
        for (s32 j = 0; j < 26; ++j)
        {
            const float u = j / 25.0f, y = y0 + (y1 - y0) * u;
            strang.push_back({mx + (3 + 22 * (1 - bau)) * std::sin(y * 0.11f + o * 0.5f) * Ease(u, 0, 1), y});
        }
        Line(C, strang, 240 * (1 - Ease(t, DRIN + 26, DRIN + 32)), 13);
    }
    for (s32 j = 0; j < 7; ++j) // Spirale waechst um das Opfer
    {
        const float k = Ease(bau * 7, static_cast<float>(j), j + 1.0f) * (1 - weg);
        if (k > 0)
        {
            const float y = f.FV - 3 - 16 * j, r = (54.0f - 7 * j) * (0.5f + 0.5f * k), ry = 9 - 0.6f * j;
            for (s32 h = 0; h < 2; ++h)
            {
                Shape lage;
                for (s32 i = 0; i < 14; ++i)
                {
                    const float u = i / 13.0f, a = (h + u) * PI;
                    lage.push_back({mx + r * std::cos(a), y - 3 + ry * std::sin(a) - (i < 13 ? 5 * u : 0) * (h ? 1 : -1)});
                }
                Poly((j + h) % 2 ? Ro : C, lage, 95 * k);
            }
            Ring(W, {mx, y - 3}, r, ry, 235 * k, 3, 0.15f, PI - 0.15f);
        }
    }
    const float kk = Ease(t, DRIN + 28, DRIN + 36) * (1 - weg); // Kirsche
    if (kk > 0)
    {
        const float y = f.FV - 130 - 130 * (1 - Ease(t, DRIN + 28, DRIN + 36)) + 60 * weg;
        R.Dot({mx, y}, 11, 250 * (1 - weg));
        W.Dot({mx - 4, y - 4}, 3, 240 * (1 - weg));
        f.L(Hue::Gruen, 4).Path({{mx, y - 10}, {mx + 6, y - 22}, {mx + 16, y - 27}}, 240 * (1 - weg), 2);
    }
    f.look.jerkY = 3 * std::sin(o * 0.5f) * Ease(t, DRIN, DRIN + 6) * f.out;
}

// ---- 3: Donutregen ----

inline void SuessDonut(Stage& f, Vec p, float r, float dreh, float v, s32 n, float flach = 1)
{
    if (r < 1 || v < 4)
    {
        return;
    }
    constexpr Hue kGuss[5] = {Hue::Pink, Hue::Braun, Hue::Tuerkis, Hue::Rosa, Hue::Gelb};
    Light &T = f.L(Hue::Ocker, 5), &G = f.L(kGuss[n % 5], 5), &W = f.L(Hue::Weiss, 3);
    const bool liegt = flach < 1;
    const float d = liegt ? 0.3f : 1.0f; // liegend: duenner Ring
    Ring(T, {p.x, p.y + (liegt ? 5 : 0)}, r * 0.8f, r * 0.8f * flach, v * 0.8f, r * 0.55f * d);
    Shape guss;
    for (s32 i = 0; i < 30; ++i)
    {
        const float a = 2 * PI * i / 29, b = r * (0.74f + 0.06f * std::sin(5 * a + n));
        guss.push_back(Polar(p, b, b * flach, a + dreh));
    }
    Line(G, guss, v, r * 0.36f * d);
    for (s32 j = 0; j < 9; ++j)
    {
        const float a = dreh + j * 2 * PI / 9, b = r * (0.68f + 0.12f * (j % 2));
        const Vec q = Polar(p, b, b * flach, a);
        W.Line(q, Polar(q, 3, 3 * flach, a * 3), v, 2);
    }
}

inline void SuessDonutregen(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    const float v = f.on * (1 - Ease(t, LOS + 10, LOS + 24));
    const float hoch = -66 - f.Sky(-216, 22);
    for (s32 i = 0; i < 7; ++i) // Donuts jonglieren ueber Abe
    {
        const float u = Mod(o * 0.021f + i / 7.0f, 1), d = Ease(t, START + 2 * i, START + 12 + 2 * i);
        SuessDonut(f, {-74 + 196 * u, -66 - hoch * std::sin(PI * u)}, 17 * d, o * 0.16f + i, 235 * v * d, i);
    }
    Ring(f.L(Hue::Weiss, 3), {24, -66}, 104, hoch, 60 * v, 1, PI, 2 * PI);
    for (s32 i = 0; i < 6; ++i) // Rollen los
    {
        const float k = (t - LOS - 3 * i) / 24;
        if (k > 0 && k < 1)
        {
            const float r = 20.0f + 4 * (i % 3), x = -60 + (f.MX + 46) * k, y = f.Floor(x), da = Ease(k, 0, 0.1f);
            SuessDonut(f, {x, y + 3 - r - 16 * std::fabs(std::sin(k * 7 + i))}, r, x / r, 245 * da, i + 2);
            for (s32 j = 0; j < 3; ++j)
            {
                f.L(Hue::Rosa, 5).Line({x - 30 - 10 * j, y - 8 - 10 * j}, {x - 48 - 10 * j, y - 8 - 10 * j}, 170 * da * (1 - k * 0.5f), 2);
            }
        }
    }
    const float weg = Ease(t, ENDE - 20, ENDE - 5);
    float ruck = 0;
    for (s32 j = 0; j < 4; ++j) // Ringe fallen ueber das Opfer
    {
        const float t0 = DRIN - 4 + 6 * j, e = Ease(t, t0, t0 + 7), k = e * e;
        if (k > 0 && weg < 1)
        {
            const float hopp = 5 * std::max(0.0f, 1 - std::fabs(t - t0 - 9) / 3);
            const Vec p{f.MX - 2 + 2 * std::sin(o * 0.3f + j) * j / 3, f.FV - 6 - 21 * j - 240 * (1 - k) - hopp - 40 * weg * j};
            SuessDonut(f, p, 58.0f - 6 * j, o * (j % 2 ? -0.03f : 0.03f), 200 * (1 - weg), j, 0.3f);
        }
        ruck += std::max(0.0f, 1 - std::fabs(t - t0 - 8) / 3);
    }
    f.look.jerkY = 6 * ruck;
    const float g = Ease(t, DRIN + 22, DRIN + 40) * (1 - weg); // Guss fliesst
    if (g > 0)
    {
        Light& P = f.L(Hue::Pink, 5);
        const float y = f.MY - 40;
        for (s32 j = 0; j < 11; ++j)
        {
            const float x = f.MX - 42 + 8 * j, l = (24 + 46 * std::fabs(std::sin(j * 2.1f))) * g;
            P.Line({x, y}, {x, y + l}, 110 * g, 9);
            P.Dot({x, y + l}, 5, 130 * g);
        }
        Poly(P, Oval(f.MX - 2, y - 2, 46 * g, 14 * g), 110 * g);
        f.L(Hue::Weiss, 3).Line({f.MX - 32, y - 6}, {f.MX - 14, y - 11}, 240 * g, 3);
    }
    Spray(f.L(Hue::Rosa, 5), {f.MX, f.FV - 10}, t - DRIN, 22, 681, f.FV, 2, 6, -PI, 0, 22, 0.3f, 2.4f);
}

// ---- 4: Zuckersturm ----

inline void SuessZuckersturm(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &P = f.L(Hue::Rosa, 8), &B = f.L(Hue::Eis, 8), &W = f.L(Hue::Weiss, 4), &Pk = f.L(Hue::Pink, 8), &BP = f.B(Hue::Rosa, 10);
    const float an = Ease(t, START, START + 40), k = Ease(t, LOS, DRIN), ende = Ease(t, DRIN + 14, DRIN + 32); // aus Sturm wird Watte
    const float bogen = std::sin(PI * k), x0 = 18 + (f.MX - 20) * k + 16 * std::sin(o * 0.13f) * bogen, y0 = f.FV * k;
    const float w = an * (1 - ende);
    if (w > 0)
    {
        const float hoch = std::max(140.0f, std::min(262.0f, y0 - f.top - 10)) * an;
        const auto mitte = [&](float u) { return x0 + 15 * std::sin(o * 0.16f + 4 * u) * u - 60 * bogen * std::pow(u, 1.5f); };
        for (s32 j = 0; j < 26; ++j) // Wirbel: Baender auf einem Trichter
        {
            const float u = j / 25.0f, r = (15 + 78 * std::pow(u, 1.35f)) * (1 - 0.32f * bogen), a = o * 0.42f - 5 * u + j;
            const Vec c{mitte(u), y0 + 2 - hoch * u};
            const float v = (150.0f + 60 * (j % 2)) * w;
            Ring(P, c, r, r * 0.2f, v, 5, a, a + 1.9f);
            Ring(j % 3 ? Pk : B, c, r, r * 0.2f, v, 5, a + PI, a + PI + 1.9f);
            Ring(BP, c, r, r * 0.2f, 100 * w, 6, a + 2, a + 5);
        }
        for (s32 i = 0; i < 30; ++i) // Zuckerfaeden und Glitzer
        {
            Rnd q(691, i);
            const float u = Mod(q.Range(0, 1) + o * 0.013f, 1), a = o * 0.33f + i * 2.1f, r = 28 + 94 * std::pow(u, 1.3f);
            const Vec p{mitte(u) + r * std::cos(a), y0 - 0.95f * hoch * u + 0.22f * r * std::sin(a)};
            if (i % 2)
            {
                Stern(W, p, 5, 235 * w, a);
            }
            else
            {
                P.Line(p, {p.x - 15 * std::sin(a), p.y + 4 * std::cos(a)}, 220 * w, 2);
            }
        }
    }
    const float g = ende * (1 - Ease(t, ENDE - 18, ENDE - 4)); // Zuckerwatte am Stiel
    if (g > 0)
    {
        const Vec c{f.MX - 2, f.MY - 26};
        for (s32 i = 0; i < 26; ++i)
        {
            const float a = i * 2.4f + 0.02f * o, r = 6.5f * std::pow(static_cast<float>(i), 0.62f);
            (i % 3 ? P : B).Dot({c.x + 1.25f * r * std::cos(a), c.y + 1.45f * r * std::sin(a) + 2 * std::sin(o * 0.1f + i)}, 17 + 2 * std::sin(o * 0.15f + i), 66 * g);
        }
        for (s32 j = 0; j < 4; ++j)
        {
            Ring(P, c, 18.0f + 9 * j, 20.0f + 11 * j, 215 * g, 2, j + o * 0.03f, j + o * 0.03f + 2.4f);
        }
        Shape stiel;
        for (s32 j = 0; j < 9; ++j)
        {
            stiel.push_back({c.x, f.FV - 18 + 3 * j});
        }
        SuessZuckerstange(W, f.L(Hue::Rot, 4), stiel, 250 * g, 7);
        for (s32 i = 0; i < 7; ++i)
        {
            Stern(W, {c.x + 46 * std::sin(i * 2.3f), c.y + 48 * std::cos(i * 3.1f)}, 8 * std::max(0.0f, std::sin(o * 0.2f + i * 1.4f)), 245 * g);
        }
    }
    Spray(P, {f.MX, f.MY - 20}, t - ENDE + 18, 26, 693, f.FV, 2, 6, -PI, PI, 16, 0.1f, 3.4f);
    const float h = Ease(t, DRIN - 4, DRIN + 4) * (1 - Ease(t, DRIN + 14, DRIN + 30));
    f.look.jerkX = 12 * h * std::sin(o * 0.5f);
    f.look.jerkY = -24 * h - 5 * h * std::sin(o * 0.4f);
}

inline void DrawSuess(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            SuessHexenhaus(f);
            break;
        case 1:
            SuessGummiparade(f);
            break;
        case 2:
            SuessSofteis(f);
            break;
        case 3:
            SuessDonutregen(f);
            break;
        default:
            SuessZuckersturm(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
