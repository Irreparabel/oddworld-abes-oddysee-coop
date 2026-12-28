#pragma once

#include <cstdlib>

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Griechische Sagen. Vorlage: sprite-tool/chant_themes_6.py.
namespace Netplay {
namespace Chant {

// ---- 0: Schlangennest ----

inline void GriechenlandSchlange(Stage& f, Light& l, Light& kante, Vec fuss, float lang, float biege, float phase, float v, float s)
{
    const float o = f.o;
    constexpr s32 n = 20;
    Vec p[n + 1];
    for (s32 j = 0; j <= n; ++j)
    {
        const float u = static_cast<float>(j) / n;
        p[j] = {fuss.x + biege * std::pow(u, 1.5f) + 13 * s * std::sin(j * 0.5f + phase + o * 0.13f) * (0.3f + u), fuss.y - lang * u};
    }
    for (s32 j = 0; j < n; ++j)
    {
        l.Line(p[j], p[j + 1], v * 0.85f, s * (10 - 4.5f * j / n));
        if (j % 3 == 0)
        {
            kante.Line({p[j].x - 3 * s, p[j].y}, {p[j].x + 3 * s, p[j].y - 2}, v, 2);
        }
    }
    const Tf P{p[n], 1.1f * s, 0.2f * std::sin(o * 0.15f + phase), biege + std::sin(phase + o * 0.05f) > 0 ? 1.0f : -1.0f};
    Fill(l, P, {{-6, 3}, {-5, -6}, {4, -8}, {15, -3}, {15, 1}, {4, 5}}, v, v, &kante);
    f.L(Hue::Gelb, 4).Dot(P(5, -3.5f), 1.7f * s, v);
    if (Mod(o + std::floor(phase * 9), 22) < 9) // zuengelt
    {
        Light& R = f.L(Hue::Rot, 4);
        R.Line(P(15, -1), P(23, -1), v);
        R.Line(P(23, -1), P(27, -4), v);
        R.Line(P(23, -1), P(27, 2), v);
    }
}

inline void GriechenlandSchlangennest(Stage& f)
{
    const float t = f.t;
    f.Finster(0.6f);
    Light &G = f.L(Hue::Gruen, 6), &H = f.L(Hue::Schleim, 4), &Bk = f.B(Hue::Moos, 6), &BH = f.B(Hue::Gruen, 4), &W = f.L(Hue::Weiss, 5), &Y = f.B(Hue::Gelb, 9);
    for (s32 i = 0; i < 9; ++i)
    {
        const float k = Ease(t, START + 3 * i, START + 26 + 3 * i) * (1 - Ease(t, LOS + 6 + i, LOS + 20 + i));
        if (k > 0)
        {
            const bool vorn = i % 2 == 0;
            GriechenlandSchlange(f, vorn ? G : Bk, vorn ? H : BH, {-98.0f + 28 * i, 5}, (72.0f + 40 * ((i * 2) % 3)) * k, vorn ? 14.0f : -14.0f, i * 1.7f, 225 * k, 1.15f);
        }
    }
    // Medusas Augen und der versteinernde Blick
    const float e = Ease(t, START + 34, START + 48) * (1 - Ease(t, DRIN + 2, DRIN + 14));
    const float blitz = std::max(0.0f, 1 - std::fabs(t - LOS - 14) / 12), auf = 1 - 0.95f * std::max(0.0f, 1 - std::fabs(t - 62) / 3);
    for (const float sx : {-1.0f, 1.0f})
    {
        if (e <= 0)
        {
            break;
        }
        const Vec m{62 + 48 * sx, f.Sky(-186, 24)};
        const Tf P{m, 1.5f};
        Fill(Y, P, {{-22, -3 * sx * auf}, {-8, -12 * auf}, {10, -11 * auf}, {22, 3 * sx * auf}, {6, 10 * auf}, {-10, 10 * auf}}, 235 * e);
        PolyOver(Y, Oval(m.x, m.y, 5, 15 * auf), 0);
        if (t > LOS)
        {
            const float k = Ease(t, LOS, LOS + 24);
            W.Poly({m, Mix(m, {f.MX - 34, f.MY - 40}, k), Mix(m, {f.MX + 24, f.MY + 46}, k)}, (34 + 50 * blitz) * e);
            f.L(Hue::Gelb, 6).Line(m, Mix(m, {f.MX - 4, f.MY}, k), 235 * e, 3);
        }
    }
    // Steinschicht kriecht am Opfer hoch, bekommt Risse, platzt ab
    const float s = Ease(t, DRIN - 2, DRIN + 18), weg = Ease(t, ENDE - 20, ENDE - 8);
    if (s > 0 && weg < 1)
    {
        Light& S = f.L(Hue::Stein, 4);
        for (s32 i = 0; i < 34; ++i)
        {
            Rnd q(751, i);
            const float y = q.Range(0, 1);
            if (y < s)
            {
                const float x0 = f.MX - 2 + q.Range(-34, 30) * (1 - 0.3f * y), a = q.Range(0, 6);
                const Vec p{x0 + 120 * weg * q.Range(-1, 1), f.FV - 4 - 88 * y - 40 * weg + 90 * weg * weg};
                Fill(S, {p, 1, a + 3 * weg}, {{-9, -5}, {2, -9}, {10, -2}, {5, 8}, {-7, 6}}, 85 * (1 - weg), 180 * (1 - weg));
            }
        }
        for (s32 i = 0; i < 5; ++i) // Schlangen halten es
        {
            GriechenlandSchlange(f, G, H, {f.MX - 52 + 25 * i, f.FV + 5}, 54 * s * (1 - weg), 10.0f * (2 - i), i * 2.1f, 225 * (1 - weg), 0.9f);
        }
    }
    const float u = t - DRIN;
    if (u >= 0 && u < 14)
    {
        Stern(W, {f.MX, f.MY}, 90 * (1 - u / 14), 255 * (1 - u / 14));
    }
    if (t >= ENDE - 34 && t < ENDE - 20)
    {
        f.look.jerkX = 1.5f * std::sin(f.o * 2.4f);
    }
}

// ---- 1: Labyrinth ----

inline void GriechenlandLabyrinth(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.55f);
    Light &B = f.L(Hue::Eis, 5), &E = f.L(Hue::Blau, 7), &R = f.L(Hue::Rot, 6), &O = f.L(Hue::Orange, 6), &W = f.L(Hue::Weiss, 4), &BB = f.B(Hue::Blau, 6), &BE = f.B(Hue::Eis, 3);
    const float v = 1 - Ease(t, DRIN + 8, DRIN + 28);
    // Irrgarten als leuchtender Grundriss. Ab LOS zieht er sich so zurecht, dass der Weg beim Opfer endet.
    static constexpr s32 kWeg[13][2] = {{0, 5}, {0, 3}, {2, 3}, {2, 1}, {4, 1}, {4, 4}, {6, 4}, {6, 2}, {8, 2}, {8, 5}, {10, 5}, {10, 4}, {11, 4}};
    static constexpr s32 kExtra[15][2] = {{1, 1}, {0, 1}, {3, 4}, {3, 5}, {5, 2}, {6, 1}, {7, 5}, {9, 1}, {9, 2}, {10, 2}, {2, 5}, {1, 5}, {8, 0}, {4, 0}, {6, 5}};
    const float passt = Ease(t, LOS, LOS + 12);
    const float zx = 36 + (std::max(8.0f, (f.MX + 49) / 11.5f) - 36) * passt;
    const auto ecke = [&](float a, float b) {
        const float x = -60 + a * zx;
        return Vec{x, -252 + b * 36 + (passt > 0 ? f.Floor(x) * passt : 0)};
    };
    if (v > 0)
    {
        bool gang[16][10] = {}; // Zelle (a, b) liegt auf [a + 2][b + 2]
        for (s32 i = 0; i < 12; ++i)
        {
            const s32 dx = kWeg[i + 1][0] - kWeg[i][0], dy = kWeg[i + 1][1] - kWeg[i][1], n = std::max(std::abs(dx), std::abs(dy));
            for (s32 j = 0; j <= n; ++j)
            {
                gang[kWeg[i][0] + dx * j / n + 2][kWeg[i][1] + dy * j / n + 2] = true;
            }
        }
        for (const auto& c : kExtra)
        {
            gang[c[0] + 2][c[1] + 2] = true;
        }
        for (s32 a = -1; a < 13; ++a)
        {
            for (s32 b = -1; b < 7; ++b)
            {
                if (gang[a + 2][b + 2])
                {
                    continue;
                }
                const float k = Ease(t, START + 2.4f * a + 1.5f * b, START + 16 + 2.4f * a + 1.5f * b), hell = v * k * (0.85f + 0.15f * std::sin(o * 0.2f - a * 0.6f - b * 0.5f));
                const auto wand = [&](s32 da, s32 db, s32 pa, s32 pb, s32 qa, s32 qb) {
                    if (gang[a + da + 2][b + db + 2] && b + pb >= 0)
                    {
                        const Vec p = ecke(static_cast<float>(a + pa), static_cast<float>(b + pb)), q = ecke(static_cast<float>(a + qa), static_cast<float>(b + qb)), m = Mix(p, q, 0.5f);
                        BB.Line(Mix(m, p, k), Mix(m, q, k), 235 * hell, 4);
                        BE.Line(Mix(m, p, k), Mix(m, q, k), 170 * hell);
                    }
                };
                wand(1, 0, 1, 0, 1, 1);
                wand(-1, 0, 0, 0, 0, 1);
                wand(0, 1, 0, 1, 1, 1);
                wand(0, -1, 0, 0, 1, 0);
            }
        }
        // Roter Faden, dann der Stier
        Vec P[13];
        float l[13] = {};
        for (s32 i = 0; i < 12; ++i)
        {
            P[i] = ecke(kWeg[i][0] + 0.5f, kWeg[i][1] + 0.5f);
        }
        P[12] = {325, -48};
        if (passt > 0)
        {
            P[12] = Mix(P[12], {f.MX - 40, f.MY - 4}, passt);
        }
        for (s32 i = 0; i < 12; ++i)
        {
            l[i + 1] = l[i] + std::fabs(P[i].x - P[i + 1].x) + std::fabs(P[i].y - P[i + 1].y);
        }
        const auto ort = [&](float u) {
            const float s = std::min(0.9999f, std::max(0.0f, u)) * l[12];
            s32 j = 0;
            while (j < 11 && l[j + 1] <= s)
            {
                ++j;
            }
            return Mix(P[j], P[j + 1], (s - l[j]) / std::max(0.01f, l[j + 1] - l[j]));
        };
        const float faden = Ease(t, START + 6, LOS - 6);
        Vec alt = ort(0);
        for (s32 j = 1; j <= 90; ++j)
        {
            const Vec p = ort(faden * j / 90);
            R.Line(alt, p, 230 * v * f.on, 2);
            alt = p;
        }
        const float knaeuel = f.on * (1 - Ease(t, LOS - 18, LOS - 8)); // Das Knaeuel rollt voraus, Funken laufen nach
        if (knaeuel > 0)
        {
            R.Dot(alt, 6 + std::sin(o * 0.4f), 255 * knaeuel);
            Ring(W, alt, 4, 4, 200 * knaeuel, 1, o * 0.3f, o * 0.3f + 4);
            for (s32 j = 0; j < 3; ++j)
            {
                const float u = Mod(o * 0.02f + j / 3.0f, 1);
                O.Dot(ort(faden * u), 3.5f, 240 * knaeuel * std::sin(PI * u));
            }
        }
        if (t > LOS - 18)
        {
            const float k = std::pow(Ease(t, LOS - 18, DRIN), 0.9f);
            for (s32 j = 0; j < 16; ++j)
            {
                O.Dot(ort(k - 0.012f * j), 12 - 0.7f * j, (150.0f - 9 * j) * v);
            }
            const Vec p = ort(k), q = ort(k - 0.02f);
            const float flip = q.x - p.x > 0.5f ? -1.0f : 1.0f;
            const Tf Q{p, 1.05f + 1.1f * Ease(t, DRIN - 8, DRIN), 0.12f * std::sin(o * 0.9f), flip};
            Fill(R, Q, {{-11, -8}, {-3, -12}, {8, -10}, {13, 0}, {15, 7}, {8, 11}, {-2, 8}, {-11, 7}}, 200 * v, 255 * v, &O);
            for (const float sx : {-1.0f, 1.0f})
            {
                W.Path({Q(-2 + 4 * sx, -10), Q(1 + 11 * sx, -15), Q(5 + 12 * sx, -24)}, 255 * v, 4);
            }
            f.L(Hue::Gelb, 4).Dot(Q(5, -4), 2.6f, 255 * v);
            Ring(W, Q(13, 8), 3.5f, 3.5f, 255 * v, 2);
            for (s32 j = 0; j < 3; ++j)
            {
                const Vec n = Q(17, 6);
                f.L(Hue::Grau, 7).Dot({n.x + 5 * j * flip, n.y + 3 * j}, 3.0f + 2 * j, Mod(o + 2 * j, 12) < 7 ? 110 * v : 0);
            }
        }
    }
    const float u = t - DRIN;
    if (u >= 0 && u < 18)
    {
        Stern(W, {f.MX - 14, f.MY - 4}, 80 * (1 - u / 18), 255 * (1 - u / 18), 0.3f);
    }
    Spray(O, {f.MX - 14, f.MY}, u, 30, 761, f.FV, 3, 8, -1.8f, 0.6f, 26, 0.25f, 2.4f);
    const float g = Ease(t, DRIN + 10, DRIN + 24) * f.out; // Mauern schliessen das Opfer ein
    for (s32 j = 0; j < 3 && g > 0; ++j)
    {
        const float r = 30.0f + 14 * j, sx = j % 2 ? -1.0f : 1.0f;
        Shape mauer;
        for (const Vec c : {Vec{1, 0.3f}, Vec{1, 1}, Vec{-1, 1}, Vec{-1, -1}, Vec{1, -1}, Vec{1, -0.3f}})
        {
            mauer.push_back({f.MX - 2 + sx * r * 1.2f * c.x, f.MY - 2 + r * c.y});
        }
        Line(E, mauer, 230 * g, 5);
        Line(B, mauer, 200 * g);
    }
    const float h = Ease(t, DRIN, DRIN + 5) * (1 - Ease(t, DRIN + 10, DRIN + 28));
    f.look.jerkX = 24 * h * W.Where().dir;
    f.look.jerkY = -16 * h;
}

// ---- 2: Phalanx ----

inline void GriechenlandKrieger(Stage& f, Vec p, float s, float takt, float v, bool vorn, bool geworfen)
{
    Light &G = f.L(Hue::Gold, 5, vorn), &R = f.L(Hue::Rot, 5, vorn), &W = f.L(Hue::Weiss, 4, vorn);
    const Tf P = Figur(R, G, p, s, takt, v, 0.3f, 1, 4.6f, 3);
    Fill(G, P, {{-4, -26}, {-4, -35}, {5, -35}, {6, -31}, {3, -30}, {6, -25}}, v * 0.9f, v);
    R.Path({P(-7, -31), P(-5, -38), P(2, -41), P(7, -38)}, v, 4);
    const Shape schild = Map(P, Oval(6, -17, 8.5f, 9.5f, 16));
    PolyOver(G, schild, v * 0.4f);
    Closed(W, schild, v * 1.4f);
    R.Path({P(2.5f, -12), P(6, -22), P(9.5f, -12)}, v, 2); // Lambda
    if (!geworfen)
    {
        const float a = -0.55f + 0.5f * Ease(f.t, LOS - 20, LOS - 8);
        W.Line(P(-12 * std::cos(a), -26 - 12 * std::sin(a)), P(32 * std::cos(a), -26 + 32 * std::sin(a)), v, 2);
    }
}

inline void GriechenlandPhalanx(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &G = f.L(Hue::Gold, 5), &R = f.L(Hue::Rot, 5), &W = f.L(Hue::Weiss, 4), &O = f.L(Hue::Orange, 6), &Bo = f.B(Hue::Ocker, 6);
    const float weg = 1 - Ease(t, DRIN + 8, DRIN + 28), an = Ease(t, START, LOS - 12);
    const float takt = t < LOS ? o : o - (t - LOS); // beim Wurf stehen sie still
    // Steht das Opfer nah, ruecken die Reihen ab LOS enger zusammen
    const float eng = 1 + (std::min(1.0f, std::max(0.4f, (f.MX - 60) / 216)) - 1) * Ease(t, LOS, LOS + 10);
    const auto platz = [&](s32 i, s32 r) { return (-220.0f + 45 * i + 200 * an - 14 * r + 56 * Ease(t, LOS - 12, LOS)) * eng; };
    for (s32 r = 1; r >= 0 && weg > 0; --r) // zwei Reihen marschieren im Gleichschritt
    {
        for (s32 i = 0; i < 5; ++i)
        {
            const float x = platz(i, r), boden = t < LOS ? 0 : f.Floor(x) * Ease(t, LOS, LOS + 10);
            GriechenlandKrieger(f, {x, boden + 5 - 8 * r}, 1.35f - 0.12f * r, takt, (r == 0 ? 165 : 95) * weg * Ease(x, -170, -126) * std::min(1.0f, f.on * 4), r == 0, t >= LOS + 1.2f * i);
        }
    }
    const float tritt = Ease(t, START + 8, START + 16) * (1 - Ease(t, LOS - 6, LOS + 4));
    for (s32 n = 0; n < 2; ++n) // Marschtritt
    {
        Ringe(Bo, {10, 4}, Mod(o, 10.5f) + 10.5f * n, 14, 200 * tritt, 1, 0.1f, 9);
    }
    for (s32 i = 0; i < 26; ++i) // Speersalve
    {
        Rnd q(771, i);
        const float wurf = LOS + 1.2f * (i % 7) + 3 * (i / 7), k = (t - wurf) / 24, quer = 4.2f * i;
        if (k < 0)
        {
            continue;
        }
        const float weit = std::min(1.0f, f.MX / 365);
        const Vec von{platz(i % 5, 0), f.Floor(platz(i % 5, 0)) - 48 - 8 * (i % 2)};
        const Vec z{f.MX - 54 + quer, f.FV + 2 - (std::fabs(quer - 52) > 30 ? 0 : q.Range(0, 40))};
        if (k < 1)
        {
            const auto bahn = [&](float u) { return Bezier(von, {von.x + 110 * weit, f.Sky(-304, 10)}, {z.x - 90 * weit, f.Sky(-298, 10)}, z, u); };
            const Vec p = bahn(k), h = bahn(std::max(0.0f, k - 0.045f));
            const float a = k > 0 ? std::atan2(p.y - h.y, p.x - h.x) : -1.0f;
            W.Line({p.x - 36 * std::cos(a), p.y - 36 * std::sin(a)}, p, 250, 2);
            G.Dot(p, 2.6f, 255);
            O.Line(bahn(std::max(0.0f, k - 0.12f)), h, 110, 2);
        }
        else if (f.out > 0) // stecken im Boden und zittern nach
        {
            const float a = 1.05f + 0.16f * std::sin((t - wurf) * 1.6f) * std::max(0.0f, 1 - (k - 1) * 2.4f), c = std::cos(a), s = std::sin(a);
            W.Line({z.x - 38 * c, z.y - 38 * s}, z, 225 * f.out, 2);
            R.Line({z.x - 38 * c, z.y - 38 * s}, {z.x - 31 * c, z.y - 31 * s}, 240 * f.out, 4);
            Spray(O, z, t - wurf - 24, 3, 772 + i, f.FV, 1, 4, -PI, 0, 9, 0.3f, 1.5f);
        }
    }
    for (s32 j = 0; j < 7; ++j) // Lorbeerkranz
    {
        const float v = 230 * f.out * Ease(t, DRIN + 16, DRIN + 28) * Ease(t, DRIN + 16 + 2 * j, DRIN + 22 + 2 * j);
        for (const float sx : {-1.0f, 1.0f})
        {
            const float a = PI / 2 + sx * (0.35f + 0.37f * j);
            Fill(G, {Polar({f.MX - 2, f.MY - 70}, 27, 24, a), 0.95f, a + sx * 2.1f}, {{0, 0}, {7, -4}, {14, 0}, {7, 4}}, v);
        }
    }
    if (t >= DRIN - 4 && t < DRIN + 16)
    {
        f.look.jerkX = 4 * std::sin(o * 1.9f);
    }
}

// ---- 3: Olymp ----

inline void GriechenlandBlitz(Stage& f, Vec a, Vec b, s32 seed, float v, float w = 3, float zack = 18)
{
    Rnd q(781, seed, static_cast<s32>(f.o / 2));
    Shape p;
    for (s32 j = 0; j < 12; ++j)
    {
        const Vec m = Mix(a, b, j / 11.0f);
        p.push_back(j == 0 || j == 11 ? m : Vec{m.x + Normal(q, zack), m.y + Normal(q, zack * 0.4f)});
    }
    Light& W = f.L(Hue::Weiss, 5);
    Line(f.L(Hue::Blau, 11), p, v * 0.8f, w * 3);
    Line(f.L(Hue::Gelb, 5), p, v, w * 1.6f);
    Line(W, p, v, w);
    for (const s32 j : {4, 7})
    {
        const Vec e{p[j].x + q.Range(-40, 40), p[j].y + q.Range(14, 44)};
        W.Path({p[j], Mix(p[j], e, 0.5f), {e.x + q.Range(-9, 9), e.y}}, v * 0.8f);
    }
}

inline void GriechenlandOlymp(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &M = f.L(Hue::Marmor, 5), &BM = f.B(Hue::Marmor, 5), &W = f.L(Hue::Weiss, 5), &G = f.L(Hue::Gelb, 5), &E = f.L(Hue::Eis, 6), &Wo = f.B(Hue::Grau, 13);
    const float v = f.on * (1 - Ease(t, DRIN + 24, DRIN + 44)), himmel = f.Sky(-266, 18);
    constexpr float kSaeule[4] = {-104, -52, 78, 132};
    for (s32 i = 0; i < 4; ++i)
    {
        const float h = (112.0f + 12 * (i % 2)) * Ease(t, START + 6 * i, START + 26 + 6 * i);
        const Tf P{{kSaeule[i], 5}};
        Fill(BM, P, {{-11, 0}, {-9, -h}, {9, -h}, {11, 0}}, 95 * v);
        for (s32 d = -10; d <= 10; d += 5)
        {
            BM.Line(P(static_cast<float>(d), -4), P(d * 0.85f, -h), 210 * v);
        }
        BM.Line(P(-16, 0), P(16, 0), 235 * v, 6);
        BM.Line(P(-15, -h), P(15, -h), 235 * v, 7);
        for (const float sx : {-1.0f, 1.0f})
        {
            Ring(BM, P(14 * sx, -h + 6), 5, 5, 235 * v, 2);
        }
    }
    const float zug = t < LOS ? 0 : 170 * f.MX / 365 * Ease(t, LOS, DRIN);
    for (s32 i = 0; i < 34; ++i) // Wolken
    {
        Rnd q(782, i);
        const float k = Ease(t, START + 4 + 0.7f * i, START + 28 + 0.7f * i), x = q.Range(-180, 310) + zug * q.Range(0.6f, 1.2f) + 8 * std::sin(o * 0.05f + i), y = himmel + q.Range(-14, 34);
        Wo.Dot({x, y}, q.Range(17, 34) * k, (70 + 60 * std::max(0.0f, std::sin(o * 0.5f + i))) * v * std::min(1.0f, k * 3));
    }
    // Wetterleuchten: beim Warten in Dauerschleife, dann dreimal kurz hintereinander
    const float ruhe = Ease(t, START + 14, START + 22) * (1 - Ease(t, START + 26, START + 28)), r = Mod(o, 34);
    if (r < 6 && ruhe > 0)
    {
        const s32 n = static_cast<s32>(Mod(std::floor(o / 34), 3));
        const float x = -60.0f + 80 * n;
        GriechenlandBlitz(f, {x, himmel + 14}, {x + 24, -118.0f + 10 * n}, 40 + n, 190 * ruhe * (1 - r / 6), 2, 9);
    }
    for (s32 n = 0; n < 3; ++n)
    {
        const float u = t - (START + 28 + 13 * n), x = -60.0f + 80 * n;
        if (u >= 0 && u < 6)
        {
            GriechenlandBlitz(f, {x, himmel + 14}, {x + 24, -118.0f + 10 * n}, n, 190 * (1 - u / 6), 2, 9);
        }
    }
    // Hand mit Donnerkeil: laedt ueber Abe, zieht ab LOS vor das Opfer und wirft
    const float h = Ease(t, LOS - 24, LOS - 6) * (1 - Ease(t, DRIN + 4, DRIN + 16)), holt = Ease(t, LOS + 12, LOS + 20);
    Vec z{120, f.Sky(-182, 50)};
    if (t >= LOS)
    {
        z = Mix(z, {f.MX - 128, f.Sky(f.FV - 182, 50)}, Ease(t, LOS, LOS + 13));
        z.x += 26 * holt;
    }
    if (h > 0)
    {
        const Tf P{{z.x, z.y - 100 * (1 - h)}, 1.7f, -0.5f * Ease(t, LOS - 8, LOS + 8) + 1.2f * holt};
        Fill(M, P, {{-10, -280}, {8, -280}, {10, -18}, {-11, -18}}, 100 * h, 235 * h, &W);
        Fill(M, P, {{-13, -20}, {12, -20}, {16, -6}, {13, 8}, {-10, 8}, {-15, -6}}, 130 * h, 245 * h, &W);
        for (const float x : {-5.0f, 1.0f, 7.0f})
        {
            M.Line(P(x, -4), P(x, 8), 250 * h, 2);
        }
        if (t < LOS + 19)
        {
            Fill(G, P, {{-34, 4}, {-8, -5}, {-10, 3}, {12, -4}, {9, 4}, {36, -3}, {8, 11}, {11, 3}, {-12, 10}, {-8, 2}}, 250 * h * (0.8f + 0.3f * std::sin(o * 1.7f)));
        }
    }
    const float u = t - LOS - 19; // Der grosse Einschlag, dann Nachblitze
    if (u >= 0 && u < 22)
    {
        GriechenlandBlitz(f, {z.x + 6, z.y + 2}, {f.MX - 4, f.MY - 20}, 9, 255 * (1 - Ease(u, 12, 22)), 5);
    }
    for (s32 n = 0; n < 4; ++n)
    {
        const float w = t - DRIN - 6 - 8 * n;
        if (w >= 0 && w < 7)
        {
            GriechenlandBlitz(f, {f.MX - 50 + 34 * n, himmel - 2}, {f.MX - 6 + 4 * n, f.MY - 30}, 20 + n, 240 * (1 - w / 7), 3, 13);
        }
    }
    const float w = t - DRIN + 8;
    if (w >= 0 && w < 12)
    {
        Stern(W, {f.MX - 4, f.MY - 6}, 110 * (1 - w / 12), 255);
    }
    Ringe(E, {f.MX, f.FV + 1}, t - DRIN + 6, 22, 250, 3, 0.16f, 7);
    const float e = Ease(t, DRIN, DRIN + 6) * f.out; // Elektrisiert
    for (s32 j = 0; j < 6 && e > 0; ++j)
    {
        Rnd q(783, j, static_cast<s32>(o / 3));
        const float a = q.Range(0, 2 * PI);
        Shape p;
        for (s32 i = 0; i < 5; ++i)
        {
            const float rx = 30 + 5 * i + q.Range(-7, 7), ry = 38 + q.Range(-7, 7);
            p.push_back(Polar({f.MX - 2, f.MY}, rx, ry, a + 0.22f * i));
        }
        Line(j % 2 ? G : E, p, 240 * e, 2);
    }
    if (t >= DRIN - 7 && t < DRIN + 30)
    {
        f.look.jerkX = 6 * std::sin(o * 2.3f);
        f.look.jerkY = -4;
    }
}

// ---- 4: Sonnenflug ----

inline void GriechenlandFeder(Light& l, Light& kiel, Vec p, float s, float a, float v)
{
    const Tf P{p, s, a};
    Fill(l, P, {{-12, 0}, {-5, -4}, {8, -3}, {13, 0}, {7, 4}, {-6, 3}}, v * 0.7f);
    kiel.Line(P(-15, 0), P(12, 0), v);
}

inline void GriechenlandSonnenflug(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &W = f.L(Hue::Weiss, 5), &G = f.L(Hue::Gelb, 6), &O = f.L(Hue::Feuer, 7), &BO = f.B(Hue::Orange, 18), &BG = f.B(Hue::Gelb, 10), &C = f.L(Hue::Creme, 4), &BC = f.B(Hue::Creme, 4), &BW = f.B(Hue::Weiss, 3);
    // Sonne wandert von Abe zum Opfer
    const float v = f.on * f.out, k = Ease(t, LOS, DRIN - 4);
    Vec s{60, f.Sky(-222, 62)};
    if (t >= LOS)
    {
        s = Mix(s, {f.MX - 2, f.Sky(f.FV - 222, 62)}, k);
        s.y -= 14 * std::sin(PI * k);
    }
    const float r = 34 * Ease(t, START, START + 30) * (1 + 0.22f * k);
    BO.Dot(s, r + 20, 120 * v);
    BG.Dot(s, r, 205 * v);
    for (s32 j = 0; j < 14; ++j)
    {
        const float a = j * PI / 7 + o * 0.02f, l = r + 12 + 9 * (j % 2) + 4 * std::sin(o * 0.3f + j);
        BG.Poly({Polar(s, r + 5, r + 5, a - 0.1f), Polar(s, l, l, a), Polar(s, r + 5, r + 5, a + 0.1f)}, 215 * v);
    }
    const float w = Ease(t, START + 6, START + 34) * (1 - Ease(t, LOS + 2, LOS + 20)); // Riesige Fluegel oeffnen sich an Abe
    if (w > 0)
    {
        const float schlag = 0.28f * std::sin(o * 0.16f);
        for (const float sx : {-1.0f, 1.0f})
        {
            for (s32 n = 0; n < 3; ++n)
            {
                for (s32 j = 0; j < 9; ++j)
                {
                    const float a = -PI / 2 + sx * (0.18f + 0.19f * j * w + schlag), l = (54 + 62 * std::sin(PI * (j + 2) / 11)) * w * (1 - 0.27f * n);
                    GriechenlandFeder(BC, BW, Polar({-2 + 6 * sx, -58}, l, l, a), 1.35f - 0.2f * n, a, 170 * w);
                }
            }
        }
    }
    for (s32 i = 0; i < 34; ++i) // Federn loesen sich, wirbeln zur Sonne
    {
        Rnd q(791, i);
        const float u = (t - LOS + 16 - 0.8f * i) / 34;
        if (u >= 0 && u < 1)
        {
            const Vec von{q.Range(-100, 100), -q.Range(60, 150)};
            const float a = u * 7 + i, d = 46 * (1 - u) * std::sin(PI * u);
            const Vec p = Polar(Mix(von, s, Ease(u, 0, 1)), d, d * 0.5f, a);
            GriechenlandFeder(C, W, p, 1 - 0.5f * u, a, 235 * (1 - Ease(u, 0.8f, 1)));
            if (u > 0.75f)
            {
                O.Dot(p, 5, 200);
            }
        }
    }
    const float d = Ease(t, DRIN - 10, DRIN) * (1 - Ease(t, ENDE - 30, ENDE - 18)); // Gluehendes Wachs tropft
    for (s32 i = 0; i < 24 && d > 0; ++i)
    {
        Rnd q(792, i);
        const float u = Mod(o + q.Range(0, 17), 17) / 17, x = s.x + q.Range(-34, 34), y = s.y + r + std::max(0.0f, f.FV - 30 - s.y - r) * u * u;
        O.Line({x, y - 9 * u - 4}, {x, y}, 235 * d, 4);
        G.Dot({x, y}, 4, 245 * d);
    }
    const float g = Ease(t, DRIN, DRIN + 20) * f.out; // und umhuellt das Opfer
    for (s32 i = 0; i < 13 && g > 0; ++i)
    {
        const float x = f.MX - 44 + 7 * i, y = f.MY - 42 + 6.6f * std::abs(i - 6), l = (24 + 42 * std::fabs(std::sin(i * 1.9f))) * g;
        O.Line({x, y}, {x, y + l}, 120 * g, 8);
        G.Dot({x, y + l}, 4, 210 * g);
    }
    for (s32 i = 0; i < 12; ++i) // letzte Federn sinken herab
    {
        Rnd q(793, i);
        const float u = t - DRIN - 8 - 3 * i;
        if (u >= 0 && u < 60)
        {
            const float x = f.MX + q.Range(-90, 80) + 15 * std::sin(u * 0.12f + i);
            GriechenlandFeder(C, W, {x, f.Sky(f.FV - 194) + 3.2f * u}, 0.9f, 0.6f * std::sin(u * 0.12f + i), 225 * (1 - u / 60) * f.out);
        }
    }
    if (t >= DRIN && t < DRIN + 26)
    {
        f.look.jerkX = 2.5f * std::sin(o * 1.4f);
        f.look.jerkY = 2;
    }
}

inline void DrawGriechenland(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            GriechenlandSchlangennest(f);
            break;
        case 1:
            GriechenlandLabyrinth(f);
            break;
        case 2:
            GriechenlandPhalanx(f);
            break;
        case 3:
            GriechenlandOlymp(f);
            break;
        default:
            GriechenlandSonnenflug(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
