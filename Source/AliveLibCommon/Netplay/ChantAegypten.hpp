#pragma once

#include "ChantStage.hpp"

// COOP: Chant-Effekte des Themes Aegypten. Vorlage: sprite-tool/chant_themes.py und chant_themes_mehr.py.
namespace Netplay {
namespace Chant {

// ---- Helfer ----

// Boden unter x. Vor LOS ist das Opfer unbekannt; danach gleitet der Boden in die Schraege, statt zu springen.
inline float AegyptBoden(const Stage& f, float x)
{
    return f.t < LOS ? 0.0f : f.Floor(x) * Ease(f.t, LOS, LOS + 8);
}

inline float AegyptBlick(const Stage& f)
{
    return f.skopf.x < f.MX ? -1.0f : 1.0f;
}

inline Vec AegyptPolar(Vec c, float r, float a)
{
    return {c.x + r * std::cos(a), c.y + r * std::sin(a)};
}

// Anfang eines Linienzugs, k = gezeichneter Anteil
inline Shape AegyptTeil(const Shape& p, float k)
{
    Shape q;
    const float end = k * (p.size() - 1);
    for (size_t i = 0; i < p.size(); ++i)
    {
        const float n = static_cast<float>(i);
        if (n > end)
        {
            q.push_back(Mix(p[i - 1], p[i], end - (n - 1)));
            break;
        }
        q.push_back(p[i]);
    }
    return q;
}

// Kranz aus kurzen Strahlen
inline void AegyptKranz(Light& l, Vec c, s32 n, float r0, float r1, float turn, float v, float w)
{
    for (s32 i = 0; i < n; ++i)
    {
        const float a = i * 2 * PI / n + turn;
        l.Line(AegyptPolar(c, r0, a), AegyptPolar(c, r1, a), v, w);
    }
}

// Kleine Hieroglyphen: Ankh, Wasser, Vogel, Auge, Feder, Sonne
inline void AegyptGlyphe(Light& l, Vec p, s32 i, float s, float v)
{
    const Tf P{p, s};
    switch (i % 6)
    {
        case 0:
            Ring(l, P(0, -4), 2.6f * s, 3.4f * s, v);
            l.Line(P(0, -1), P(0, 7), v, 2);
            l.Line(P(-4, 1), P(4, 1), v, 2);
            break;
        case 1:
            for (s32 y = -3; y <= 5; y += 4)
            {
                Shape q;
                for (s32 n = 0; n < 7; ++n)
                {
                    q.push_back(P(-6 + 2.0f * n, y + (n % 2 ? 1.5f : -1.5f)));
                }
                Line(l, q, v);
            }
            break;
        case 2:
            l.Poly({P(-5, 3), P(-2, -2), P(2, -5), P(4, -5), P(6, -3), P(3, -2), P(3, 2), P(-1, 4)}, v);
            l.Path({P(0, 4), P(0, 7), P(3, 7)}, v);
            break;
        case 3:
            l.Path({P(-6, 0), P(0, -4), P(6, 0), P(0, 3), P(-6, 0)}, v);
            l.Dot(P(0, -0.5f), 1.6f * s, v);
            break;
        case 4:
            l.Path({P(0, 7), P(-1, -3), P(1, -7), P(4, -5), P(3, 1), P(0, 3)}, v);
            break;
        default:
            Ring(l, p, 4.5f * s, 4.5f * s, v);
            l.Dot(p, 1.5f * s, v);
            break;
    }
}

// ---- 0: Horus. Auge aus Licht, Sandhose, Skarabaeen, Lichtpyramide ----

inline void AegyptSkarabaeus(Light& l, Vec p, float phase, float s, float v)
{
    const Tf P{p, s};
    Poly(l, Map(P, Oval(0, 0, 5.5f, 3.6f, 12)), v);
    l.Dot(P(6, 0.5f), 1.9f * s, v);
    for (s32 n = 0; n < 3; ++n)
    {
        const float x = -3 + 3.0f * n;
        l.Line(P(x, 2), P(x + 1 + 2 * std::sin(phase * 1.6f + n * 2.1f), 6), v);
    }
    l.Line(P(7, -1), P(9.5f, -3), v);
}

inline void AegyptHorus(Stage& f)
{
    const float t = f.t, o = f.o;
    const bool los = t >= LOS;
    Light& Z = f.Custom(100, {150, 112, 60}, {50, 32, 10}, 4, 1.2f, false);
    Light& B = f.Custom(101, {190, 130, 36}, {80, 42, 4}, 6, 1.6f, los);
    Light& F = f.Custom(102, {255, 214, 110}, {150, 88, 10}, 7, 1.8f, true);
    Light& T = f.Custom(103, {90, 220, 230}, {10, 80, 110}, 6, 1.8f, true);
    f.look.dark = 0.4f * Ease(t, START, LOS - 14) * (1 - Ease(t, DRIN + 20, DRIN + 46));
    const Vec eye{18, f.Sky(-176, 50)};
    const float stay = 1 - Ease(t, DRIN + 4, DRIN + 22);

    // Sandhose um Abe
    const float on = Ease(t, START, START + 30) * (1 - Ease(t, LOS + 4, LOS + 18));
    for (s32 i = 0; on > 0 && i < 120; ++i)
    {
        Rnd r(101, i);
        const float h = std::fmod(r.Range(0, 130) + o * r.Range(1.2f, 2.4f), 130.0f);
        const float a = r.Range(0, 6.28f) + o * r.Range(0.2f, 0.3f);
        const float w = 34 + h * 0.52f;
        const Vec p{14 + w * std::cos(a), -h + w * 0.13f * std::sin(a)};
        const Vec q{14 + w * std::cos(a - 0.16f), -h + w * 0.13f * std::sin(a - 0.16f)};
        (std::sin(a) < 0 ? Z : B).Line(q, p, 215 * on * (1 - h / 150));
    }
    // Kreis aus Hieroglyphen um das Auge
    for (s32 i = 0; i < 12; ++i)
    {
        const float a = i * PI / 6 + o * 0.025f;
        const float v = Ease(t, START + 1.6f * i, START + 1.6f * i + 10) * stay;
        if (v > 0)
        {
            AegyptGlyphe(B, {eye.x + 84 * std::cos(a), eye.y + 4 + 62 * std::sin(a)}, i, 0.95f, 235 * v * (0.7f + 0.3f * std::sin(o * 0.3f - i)));
        }
    }
    const float band = Ease(t, START + 10, START + 40) * stay;
    for (const float r : {70.0f, 98.0f})
    {
        if (band > 0)
        {
            Ring(B, {eye.x, eye.y + 4}, r, r * 0.74f, 130 * band, 1, 0, 2 * PI * band);
        }
    }
    // Das Auge wird Strich fuer Strich gezeichnet
    Shape curl{{6, 12}, {12, 24}, {22, 33}, {34, 36}};
    for (s32 i = 0; i < 22; ++i)
    {
        const float a = 2.1f * PI * i / 21;
        curl.push_back({37 + (9 - 0.9f * a) * std::cos(1.6f - a), 28 + (8 - 0.8f * a) * std::sin(1.6f - a)});
    }
    const Shape strokes[] = {
        {{-34, 2}, {-20, -9}, {-4, -14}, {12, -11}, {26, -3}, {36, 3}},
        {{-34, 2}, {-18, 9}, {0, 12}, {16, 9}, {36, 3}},
        {{-38, -11}, {-22, -22}, {-2, -27}, {20, -23}, {42, -12}},
        {{-6, 12}, {-8, 22}, {-12, 34}},
        curl,
    };
    constexpr float width[] = {3, 2, 4, 3, 2};
    for (s32 n = 0; n < 5; ++n)
    {
        const float k = Ease(t, START + 4 + 9 * n, START + 19 + 9 * n);
        if (k > 0 && stay > 0)
        {
            Line(F, Map(Tf{eye}, AegyptTeil(strokes[n], k)), 255 * stay, width[n]);
        }
    }
    const Vec pupil{eye.x + 1 + 7 * Ease(t, LOS - 6, LOS + 4), eye.y - 1};
    const float open = Ease(t, START + 48, START + 62) * stay;
    if (open > 0)
    {
        T.Dot(pupil, 8 + 1.5f * std::sin(o * 0.4f) + 3 * Ease(t, LOS, LOS + 8), 255 * open);
    }
    if (!los)
    {
        return;
    }
    // Los: Strahl aus dem Auge, wandert ueber den Boden zum Opfer
    const float beam = Ease(t, LOS + 4, LOS + 10) * (1 - Ease(t, DRIN, DRIN + 10));
    if (beam > 0)
    {
        const float k = Ease(t, LOS + 6, DRIN - 4), x = std::min(70.0f, f.MX * 0.5f);
        const Vec goal = Mix({x, f.Floor(x)}, {f.MX, f.MY + 6}, k);
        const float d = std::atan2(goal.y - pupil.y, goal.x - pupil.x), w = 9 + 13 * k;
        const auto Side = [&](float s) { return Vec{goal.x - std::sin(d) * w * s, goal.y + std::cos(d) * w * s}; };
        B.Poly({pupil, Side(1), Side(-1)}, 85 * beam);
        T.Line(pupil, Side(-0.8f), 120 * beam);
        T.Line(pupil, Side(0.8f), 120 * beam);
        T.Line(pupil, goal, 230 * beam, 3);
        T.Dot(goal, 7 + 2 * std::sin(o * 1.7f), 220 * beam);
    }
    // Skarabaeen krabbeln in Scharen hinterher
    for (s32 i = 0; i < 18; ++i)
    {
        const float k = (t - LOS - i * 0.8f) / 21;
        if (k >= 0 && k < 1)
        {
            const float x = 30 + (f.MX - 48) * k;
            AegyptSkarabaeus(F, {x, AegyptBoden(f, x) - 4 - (i % 3) * 5 - std::fabs(3 * std::sin(o * 0.8f + i))}, o + i, 0.95f, 245 * Ease(k, 0, 0.1f));
        }
    }
    // Lichtpyramide schliesst sich um das Opfer
    const float k = Ease(t, DRIN - 8, DRIN + 6);
    const float v = k * (1 - Ease(t, ENDE - 22, ENDE - 6));
    const float spitze = f.Sky(f.MY - 92, 14);
    if (v > 0)
    {
        const Vec top{f.MX, spitze}, l{f.MX - 74, f.FV + 2}, r{f.MX + 66, f.FV + 2}, m{f.MX + 26, f.FV + 5};
        B.Poly({l, top, m}, 62 * v);
        B.Poly({m, top, r}, 26 * v);
        for (const Vec& a : {l, m, r})
        {
            F.Line(a, Mix(a, top, k), 235 * v, 2);
        }
        F.Path({l, m, r}, 200 * v);
        for (s32 n = 1; n < 7; ++n) // Steinlagen
        {
            const float h = n / 7.0f;
            if (h < k)
            {
                B.Path({Mix(l, top, h), Mix(m, top, h), Mix(r, top, h)}, 105 * v);
            }
        }
        const Vec c{top.x, top.y + 5};
        T.Dot(c, 4 + 1.5f * std::sin(o * 0.6f), 255 * v);
        AegyptKranz(T, c, 8, 9, 17, o * 0.05f, 190 * v, 1);
    }
    // Sand rieselt am Ende herunter
    for (s32 i = 0; i < 60; ++i)
    {
        Rnd r(103, i);
        const float u = t - (ENDE - 26) - r.Range(0, 8);
        if (u > 0)
        {
            const float h = r.Range(0, 1), x = f.MX + r.Range(-70, 62) * (1 - h);
            const float y = std::min(f.FV + 2, spitze + 2 + (1 - h) * (f.FV - spitze) + 0.4f * u * u);
            B.Dot({x, y}, 1, 230 * (1 - Ease(u, 8, 18)));
        }
    }
}

// ---- 1: Seelenwaage. Herz gegen Feder, Urteil als Lichtsaeule, Schakale ----

inline void AegyptSeelenwaage(Stage& f)
{
    const float t = f.t, o = f.o;
    const bool los = t >= LOS;
    f.Finster(0.5f);
    Light &G = f.L(Hue::Gold), &Y = f.L(Hue::Gelb, 5), &R = f.L(Hue::Rot), &T = f.L(Hue::Tuerkis), &W = f.L(Hue::Weiss, 5), &D = f.B(Hue::Gold, 7);
    const float k = Ease(t, LOS, DRIN - 8);
    Vec c{40, f.Sky(-178, 44)};
    if (los)
    {
        c = Mix(c, {f.MX - 2, f.Sky(f.FV - 176, 44)}, k);
    }
    const float tip = 0.34f * std::sin(o * 0.13f) * (1 - Ease(t, LOS - 14, LOS)) + 0.42f * Ease(t, DRIN - 6, DRIN + 2);
    const float v = f.on * f.out;
    if (v > 0)
    {
        const float grow = Ease(t, START, START + 24), len = 62 * grow;
        const Vec e[] = {{c.x - len * std::cos(tip), c.y - len * std::sin(tip)}, {c.x + len * std::cos(tip), c.y + len * std::sin(tip)}};
        G.Line({c.x, c.y - 14}, {c.x, c.y + 78 * grow * (1 - k)}, 230 * v, 4);
        Y.Line(e[0], e[1], 255 * v, 4);
        // Schakalkopf als Kroenung
        Fill(G, {{c.x, c.y - 20}, 1.5f}, {{-5, 4}, {-5, -4}, {-6, -14}, {-2, -7}, {1, -14}, {3, -5}, {12, -1}, {12, 1}, {3, 4}}, 245 * v);
        const float w = Ease(t, START + 12, START + 26) * v;
        for (s32 i = 0; i < 2; ++i)
        {
            const Vec q{e[i].x, e[i].y + 34};
            G.Line(e[i], {q.x - 17, q.y}, 200 * v);
            G.Line(e[i], {q.x + 17, q.y}, 200 * v);
            Fill(Y, {q}, Oval(0, 0, 19, 8, 12, 0, PI), 225 * v);
            if (i == 0) // Feder der Maat
            {
                const Tf P{{q.x, q.y - 13}, 1.3f, 0.12f * std::sin(o * 0.1f)};
                Fill(T, P, {{0, 10}, {-5, 2}, {-4, -7}, {1, -13}, {5, -7}, {4, 3}}, 225 * w);
                W.Line(P(0, 11), P(1, -11), 255 * w);
            }
            else // Herz
            {
                const float beat = std::max(0.0f, std::sin(o * 0.5f));
                Fill(R, {{q.x, q.y - 9}, 1.15f * (1 + 0.2f * beat * beat * beat)}, {{0, 8}, {-8, 0}, {-8, -5}, {-4, -8}, {0, -4}, {4, -8}, {8, -5}, {8, 0}}, 250 * w);
            }
        }
    }
    // Hieroglyphenband: acht bei Abe, der Rest laeuft am Boden zum Opfer
    const float weg = 1 - Ease(t, DRIN + 14, DRIN + 30);
    for (s32 i = 0; i < 8; ++i)
    {
        const float x = -70 + 28.0f * i;
        AegyptGlyphe(los ? G : D, {x, AegyptBoden(f, x) - 9}, i * 5 + 1, 1, 235 * weg * Ease(t, START + 14 + 2 * i, START + 20 + 2 * i));
    }
    if (!los)
    {
        return;
    }
    const float rest = f.MX + 13 - 126;
    const s32 count = std::max(0, static_cast<s32>(rest / 28 + 0.5f));
    for (s32 i = 1; i <= count; ++i)
    {
        const float x = 126 + rest * i / count, t0 = LOS + 17.0f * (i - 1) / count;
        AegyptGlyphe(G, {x, AegyptBoden(f, x) - 9}, (i + 7) * 5 + 1, 1, 235 * weg * Ease(t, t0, t0 + 5));
    }
    // Urteil: Lichtsaeule, Schatten-Schakale erheben sich links und rechts
    const float b = Ease(t, DRIN - 3, DRIN + 4) * (1 - Ease(t, DRIN + 24, DRIN + 40));
    if (b > 0)
    {
        const float top = f.top, high = std::max(40.0f, f.FV - top - 34);
        Y.Poly({{f.MX - 24, top}, {f.MX + 20, top}, {f.MX + 42, f.FV + 3}, {f.MX - 46, f.FV + 3}}, 70 * b);
        for (s32 n = 0; n < 14; ++n)
        {
            Rnd q(401, n);
            const float u = std::fmod(o * q.Range(3, 6) + q.Range(0, 300), high), x = f.MX - 2 + q.Range(-30, 30);
            Y.Line({x, top + 10 + u}, {x, top + 26 + u}, 235 * b, 2);
        }
    }
    const float s = Ease(t, DRIN + 2, DRIN + 14) * f.out;
    for (const float side : {1.0f, -1.0f})
    {
        if (s > 0)
        {
            const Tf P{{f.MX - 2 - side * 62, f.FV + 3}, 1.6f, 0, side};
            Fill(f.L(Hue::Tief), P, {{-9, 0}, {-10, -22}, {-5, -32}, {-7, -48}, {-2, -39}, {1, -48}, {4, -36}, {16, -30}, {15, -27}, {5, -25}, {8, -14}, {8, 0}}, 210 * s, 235 * s, &G);
            Y.Dot(P(4, -33), 1.8f, 255 * s);
        }
    }
}

// ---- 2: Bandagen. Sarkophag, Stoffbaender, Mumie ----

// Stoffband: verdrehte Flaeche mit Webkante
inline void AegyptBand(Light& l, Light& edge, const Shape& p, float w, float v, float twist)
{
    for (size_t j = 0; j + 1 < p.size(); ++j)
    {
        const Vec a = p[j], b = p[j + 1];
        const float d = std::atan2(b.y - a.y, b.x - a.x), c = std::fabs(std::cos(j * 0.33f + twist));
        const float ww = w * (0.45f + 0.55f * c);
        const Vec n{-std::sin(d) * ww, std::cos(d) * ww};
        l.Poly({{a.x + n.x, a.y + n.y}, {b.x + n.x, b.y + n.y}, {b.x - n.x, b.y - n.y}, {a.x - n.x, a.y - n.y}}, v * (0.5f + 0.3f * c));
        edge.Line({a.x + n.x, a.y + n.y}, {b.x + n.x, b.y + n.y}, v * 0.85f);
    }
}

inline void AegyptBandagen(Stage& f)
{
    const float t = f.t, o = f.o;
    const bool los = t >= LOS;
    Light &L = f.L(Hue::Haut, 5), &H = f.L(Hue::Weiss, 4), &G = f.L(Hue::Gruen), &S = f.B(Hue::Gold, 5);
    // Sarkophag steht hinter Abe, Deckel gleitet auf
    const float v = f.on * (1 - Ease(t, LOS + 14, LOS + 28));
    const Vec c{16, -78};
    if (v > 0)
    {
        const float y = c.y + 60 * (1 - f.on);
        const Shape form{{-15, 78}, {-26, 20}, {-34, -26}, {-26, -44}, {-17, -50}, {-18, -66}, {-9, -78}, {9, -78}, {18, -66}, {17, -50}, {26, -44}, {34, -26}, {26, 20}, {15, 78}};
        const Tf P{{c.x, y}, 1.08f};
        Fill(f.B(Hue::Moos, 9), P, form, 170 * v * Ease(t, START + 26, LOS - 10));
        Closed(S, Map(P, form), 230 * v, 2);
        const Tf Q{{c.x - 46 * Ease(t, START + 28, LOS - 6), y}, 1.08f};
        const float d = v * (1 - Ease(t, LOS + 2, LOS + 12));
        if (d > 0)
        {
            Fill(S, Q, form, 80 * d, 235 * d);
            for (s32 n = 0; n < 5; ++n)
            {
                S.Line(Q(-20.0f + n, -8 + 15.0f * n), Q(20.0f - n, -8 + 15.0f * n), 200 * d, 2);
            }
            S.Line(Q(-3, -64), Q(-8, -64), 255 * d, 3);
            S.Line(Q(3, -64), Q(8, -64), 255 * d, 3);
            S.Line(Q(-18, -30), Q(12, -14), 220 * d, 3);
            S.Line(Q(18, -30), Q(-12, -14), 220 * d, 3);
        }
    }
    // Baender schlaengeln aus dem Sarg, dann schiessen sie los
    for (s32 i = 0; i < 6; ++i)
    {
        const float on = Ease(t, START + 30 + 3 * i, LOS - 4), k = Ease(t, LOS + 1.5f * i, LOS + 17 + 1.5f * i);
        const float fade = 1 - Ease(t, DRIN + 6 + i, DRIN + 16 + i);
        if (on * fade > 0)
        {
            const Vec q{c.x + 6, c.y - 50 + 22 * i};
            const float a = i * 0.9f + o * 0.06f;
            Vec tip{q.x + 90 * std::cos(a) * on, q.y - 34 * on + 26 * std::sin(a * 1.3f)};
            if (los)
            {
                tip = Mix(tip, {f.MX - 6, f.MY - 34 + 13 * i}, k);
            }
            const float sag = 40 * std::sin(o * 0.15f + i * 1.6f) * (1 - 0.8f * Ease(t, DRIN - 6, DRIN));
            AegyptBand(L, H, Curve(q, {Mix(q, tip, 0.35f).x, q.y - sag}, {Mix(q, tip, 0.7f).x, tip.y + sag}, tip, 26), 5.5f, 235 * fade, o * 0.08f + i);
        }
    }
    // Gruener Grabstaub
    const float dust = f.on * (1 - Ease(t, LOS + 10, LOS + 26));
    for (s32 i = 0; dust > 0 && i < 24; ++i)
    {
        Rnd q(411, i);
        const float u = std::fmod(o * q.Range(0.5f, 1.2f) + q.Range(0, 90), 90.0f);
        G.Dot({-60 + q.Range(0, 160) + 9 * std::sin(u * 0.1f + i), -u}, 1.4f, 190 * dust * (1 - u / 90));
    }
    if (!los)
    {
        return;
    }
    // Wicklung legt sich Runde um Runde um das Opfer
    constexpr float radius[] = {20, 24, 27, 31, 35, 37, 36, 32, 27, 21, 13};
    const float turns = 11 * Ease(t, DRIN - 6, DRIN + 22), un = Ease(t, ENDE - 30, ENDE - 6), vd = AegyptBlick(f);
    for (s32 i = 0; i < 11 && i < turns; ++i)
    {
        const float side = i % 2 ? 1.0f : -1.0f, end = std::min(1.0f, turns - i);
        const float x = f.MX + vd * (3 + i * 1.5f) + side * un * 70, y = f.FV - 6 - i * 8.2f;
        Shape p;
        for (s32 n = 0; n < 12; ++n)
        {
            const float b = PI * end * n / 11;
            p.push_back({x + radius[i] * std::cos(b), y + side * 5 * std::cos(b) + 6 * std::sin(b)});
        }
        AegyptBand(L, H, p, 6.5f, 255 * (1 - un), 0);
    }
    const float glow = Ease(turns, 10.5f, 11) * (1 - un / 0.3f);
    if (glow > 0)
    {
        for (const float s : {-9.0f, 5.0f})
        {
            // Schlitz im Stoff, sonst geht das Gruen im Weiss unter
            const Vec p{f.MX + vd * (22 - s), f.MY - 38};
            Hole(L, {p}, Oval(0, 0, 5.5f, 4.5f, 12));
            Hole(H, {p}, Oval(0, 0, 5.5f, 4.5f, 12));
            G.Dot(p, 3.2f + 0.8f * std::sin(o * 0.5f), 255 * glow);
        }
    }
}

// ---- 3: Katzen. Augen im Dunkel, Rudel, Tatzenhiebe, Bastet ----

inline void AegyptKatze(Light& l, Light& eyes, Vec p, float s, float phase, float v, float dir, bool sitz = false, float blink = 0)
{
    const Tf P{p, s, 0, dir};
    if (sitz)
    {
        const float g = 3 * std::sin(phase);
        Fill(l, P, {{-9, 0}, {-11, -10}, {-7, -20}, {-1, -26}, {6, -24}, {9, -12}, {9, 0}}, v);
        Fill(l, P, {{-3, -24}, {-4, -35}, {-3, -43}, {2, -37}, {6, -37}, {11, -43}, {11, -33}, {9, -25}, {3, -22}}, v);
        l.Path({P(-9, -2), P(-17, -3), P(-20, -12 + g), P(-15, -19 + g)}, v, 3 * s);
        for (const float x : {1.0f, 7.0f})
        {
            Hole(l, P, Oval(x, -32, 2, 2, 8));
            eyes.Dot(P(x, -32), 1.5f * s, (1 - blink) * v);
        }
        eyes.Line(P(-3, -23), P(9, -23), v, 2);
        return;
    }
    const float g = std::sin(phase);
    Fill(l, P, {{-18, -12 + 2 * g}, {-4, -15 - g}, {10, -14}, {15, -9}, {8, -5}, {-12, -5}}, v);
    Fill(l, P, {{11, -13}, {12, -20}, {11, -27}, {16, -22}, {19, -22}, {23, -26}, {23, -17}, {18, -10}}, v);
    l.Path({P(-17, -11), P(-26, -17 - 3 * g), P(-34, -14 - 5 * g)}, v, 2.6f * s);
    constexpr float leg[] = {-15, -11, 8, 12};
    for (s32 n = 0; n < 4; ++n)
    {
        const float x = leg[n], a = n == 0 || n == 3 ? g : -g;
        l.Path({P(x, -7), P(x + 6 * a, 0), P(x + 9 * a, 5)}, v, 2.6f * s);
    }
    eyes.Dot(P(19.5f, -17), 1.4f * s, v);
}

inline void AegyptKatzen(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &L = f.L(Hue::Tuerkis), &H = f.L(Hue::Gelb, 5), &Y = f.L(Hue::Gold), &W = f.L(Hue::Weiss, 5), &BL = f.B(Hue::Tuerkis, 9), &BH = f.B(Hue::Gelb, 6);
    // Riesige Katzenaugen schlagen im Dunkel auf
    const float e = Ease(t, START, START + 20) * (1 - Ease(t, LOS + 12, LOS + 24));
    if (e > 0)
    {
        const float lid = 1 - 0.95f * std::max(0.0f, 1 - std::fabs(t - LOS + 22) / 3);
        for (const float s : {-1.0f, 1.0f})
        {
            const Vec c{30 + s * 52, f.Sky(-158, 22)};
            Shape p{{-34, 3}, {-16, -14}, {6, -17}, {32, -6}, {18, 10}, {-8, 14}};
            for (Vec& q : p)
            {
                q.y = q.y * lid - s * q.x * 0.16f;
            }
            Fill(BL, {c}, p, 170 * e);
            Fill(BH, {{c.x + 7 * Ease(t, LOS - 10, LOS), c.y}}, Oval(0, -2 * lid, 5 + 3 * std::sin(o * 0.1f), 14 * lid), 255 * e);
        }
    }
    // Katzen erscheinen, sitzen im Halbkreis, rennen los
    constexpr float seat[] = {-98, -62, 56, 88, 120, -30, 152};
    for (s32 i = 0; i < 7; ++i)
    {
        const float x0 = seat[i], t0 = LOS + (6 - i) * 1.4f + 1;
        if (t < t0)
        {
            const float on = Ease(t, START + 3 + 6 * i, START + 13 + 6 * i);
            if (on > 0)
            {
                const float blink = std::max(0.0f, 1 - std::fabs(std::fmod(o + 17 * i, 60.0f) - 30) / 2);
                AegyptKatze(L, H, {x0, AegyptBoden(f, x0) + 2}, 1.05f + 0.1f * (i % 3), o * 0.15f + i, 215 * on, 1, true, blink);
            }
            continue;
        }
        const float k = (t - t0) / 18;
        if (k < 1)
        {
            const float way = f.MX - 8 - x0, x = x0 + way * k;
            const float jump = std::max(k > 0.7f ? 58 * std::sin(PI * Ease(k, 0.7f, 1.15f)) : 0.0f, 5 * std::fabs(std::sin(o * 0.5f)));
            AegyptKatze(L, H, {x, AegyptBoden(f, x) - 4 - jump}, 1.25f, o * 0.9f + i, 240, way < 0 ? -1.0f : 1.0f);
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Tatzenhiebe: je drei goldene Streifen
    for (s32 i = 0; i < 4; ++i)
    {
        const float side = i % 2 ? -1.0f : 1.0f, u = t - (DRIN - 6 + 5 * i);
        if (u < 0 || u >= 18)
        {
            continue;
        }
        for (s32 n = 0; n < 3; ++n)
        {
            const Vec p{f.MX + side * (-30 + 15 * n), f.MY - 40 + 6 * i};
            Line(H, Curve(p, {p.x + side * 14, p.y + 14}, {p.x + side * 22, p.y + 30}, {p.x + side * 20, p.y + 52}, 9, Ease(u, 0, 4)), 255 * (1 - Ease(u, 6, 18)), u < 5 ? 4.0f : 2.0f);
        }
    }
    // Bastet-Statue aus Licht thront ueber dem Opfer, Katzen streichen herum
    const float v = Ease(t, DRIN + 10, DRIN + 24) * f.out;
    if (v > 0)
    {
        const float vd = AegyptBlick(f), y = f.Sky(f.MY - 44 - 6 * v, 60);
        AegyptKatze(Y, W, {f.MX - 4, y}, 1.35f, o * 0.15f, 235 * v, vd, true);
        AegyptKranz(H, {f.MX - 4, y - 28}, 12, 40, 48, o * 0.03f, 200 * v, 2);
        for (s32 i = 0; i < 3; ++i)
        {
            const float a = o * 0.08f + i * 2.1f, z = std::sin(a);
            AegyptKatze(L, H, {f.MX + 64 * std::cos(a), f.FV - 4 + 4 * z}, 0.8f + 0.1f * z, o * 0.5f + i, 220 * v, z < 0 ? 1.0f : -1.0f);
        }
    }
}

// ---- 4: Sonnenkugel. Skarabaeus rollt die Sonne zum Opfer ----

inline void AegyptKaefer(Light& l, Light& edge, Vec p, float s, float phase, float v, float turn)
{
    const Tf P{p, s, turn};
    Fill(l, P, Oval(0, 0, 19, 13), v * 0.65f, v, &edge);
    edge.Line(P(-19, 0), P(9, 0), v * 0.8f);
    edge.Path({P(8, -12), P(10, 0), P(8, 12)}, v, 2);
    Fill(l, P, {{12, -9}, {22, -8}, {25, 0}, {22, 8}, {12, 9}}, v * 0.85f);
    for (s32 n = 0; n < 3; ++n)
    {
        edge.Line(P(22, -5 + 5.0f * n), P(28, -7 + 7.0f * n), v, 2);
        for (const float side : {-1.0f, 1.0f})
        {
            const float x = -12 + 12.0f * n, g = 4 * std::sin(phase * 0.8f + n * 2 + side);
            l.Path({P(x, 10 * side), P(x + 3 + g, 19 * side), P(x + 9 + g, 24 * side)}, v, 2.4f * s);
        }
    }
}

// Von der Seite, die Kugel schiebend
inline void AegyptPillendreher(Light& l, Light& edge, Vec p, float s, float phase, float v)
{
    const Tf P{p, s, -0.42f};
    Fill(l, P, {{-17, 6}, {-15, -5}, {-5, -12}, {8, -10}, {15, -2}, {15, 6}}, v * 0.75f, v, &edge);
    edge.Line(P(5, -11), P(4, 6), v);
    for (s32 n = 0; n < 3; ++n)
    {
        const float x = -10 + 10.0f * n, g = 4 * std::sin(phase * 0.9f + n * 2.1f);
        l.Path({P(x, 5), P(x + 5 + g, 12), P(x + 3 + g, 19)}, v, 2.4f * s);
    }
    l.Line(P(14, -2), P(23, -9), v, 3 * s);
    l.Line(P(14, 2), P(24, 2), v, 3 * s);
}

inline void AegyptSonnenkugel(Stage& f)
{
    const float t = f.t, o = f.o;
    const bool los = t >= LOS;
    Light &T = f.L(Hue::Tuerkis), &Y = f.L(Hue::Gelb, 9), &O = f.L(Hue::Orange, 9), &W = f.L(Hue::Weiss, 5), &BG = f.B(Hue::Gold), &BT = f.B(Hue::Tuerkis);
    // Skarabaeus-Siegel ueber Abe mit gespreizten Schwingen
    const float v = f.on * (1 - Ease(t, LOS + 4, LOS + 18));
    if (v > 0)
    {
        const Vec c{24, f.Sky(-172, 64)}, sun{c.x, c.y - 40};
        for (const float side : {-1.0f, 1.0f})
        {
            for (s32 n = 0; n < 8; ++n)
            {
                const float a = 0.38f - 0.17f * n, len = (86 - 5 * n) * Ease(t, START + 10 + 2 * n, START + 26 + 2 * n);
                const Vec p{c.x + side * 16, c.y + 4};
                const Vec q{p.x + side * len * std::cos(a), p.y + len * std::sin(a) - 4 * n + 4 * std::sin(o * 0.12f)};
                (n % 2 ? BG : BT).Path({p, {(p.x + q.x) / 2, (p.y + q.y) / 2 - 6}, q}, 225 * v, 4);
            }
        }
        AegyptKaefer(T, W, c, 1.1f, o, 235 * v, -PI / 2);
        AegyptKranz(Y, sun, 12, 15, 21, o * 0.03f, 220 * v, 2);
        Y.Dot(sun, 11, 220 * v);
    }
    // Kaefer rollt die wachsende Sonnenkugel
    const float g = Ease(t, START + 26, LOS - 2) * (1 - Ease(t, DRIN - 1, DRIN + 3));
    if (g > 0)
    {
        const float grow = Ease(t, START + 26, LOS - 2), k = Ease(t, LOS, DRIN - 1);
        const float r = 8 + 14 * grow + 16 * k, way = los ? (f.MX - 104) * k : 0.0f, x = 78 + 10 * grow + way;
        const Vec p{x, AegyptBoden(f, x) + 3 - r};
        O.Dot(p, r, 190 * g);
        Y.Dot(p, r * 0.72f, 170 * g);
        for (s32 n = 0; n < 5; ++n)
        {
            const float a = x / r + n * 1.26f;
            W.Line(AegyptPolar(p, r * 0.25f, a), AegyptPolar(p, r * 0.85f, a + 0.5f), 170 * g);
        }
        for (s32 n = 0; n < 14; ++n)
        {
            const float a = n * PI / 7 - x / r * 0.4f;
            O.Line(AegyptPolar(p, r + 1, a), AegyptPolar(p, r + 6 + 6 * std::sin(o * 0.6f + n * 2), a), 230 * g, 3);
        }
        const float back = x - r - 17;
        AegyptPillendreher(T, W, {back, AegyptBoden(f, back) - 16}, 1.05f, o * 0.4f + 0.6f * std::max(0.0f, t - LOS), 235 * g);
        for (s32 j = 0; j < 9 && 13 * j < way; ++j) // brennende Spur, nie laenger als der gerollte Weg
        {
            Rnd q(421, j, static_cast<s32>(o / 2));
            const float xx = back - 13 - 13 * j, left = 1 - j / 9.0f;
            O.Dot({xx, AegyptBoden(f, xx) - 2 - q.Range(0, 12) * left}, 5 - 0.45f * j, 200 * left * g);
        }
    }
    if (!los)
    {
        return;
    }
    // Sonnenaufgang ueber dem Opfer
    const float u = t - DRIN + 1;
    if (u >= 0 && u < 12)
    {
        Ring(W, {f.MX, f.MY + 10}, 10 + 11 * u, 10 + 9 * u, 255 * (1 - u / 12), 4);
        W.Dot({f.MX - 6, f.MY + 8}, 42 * (1 - u / 12), 250);
    }
    Spray(O, {f.MX, f.MY + 10}, u, 44, 422, f.FV, 2, 9, -PI, 0, 26, 0.2f, 2.4f);
    const float rise = Ease(t, DRIN + 2, DRIN + 18) * f.out;
    if (rise > 0)
    {
        const Vec c{f.MX - 2, f.Sky(f.MY + 24 - 84 * Ease(t, DRIN + 2, DRIN + 40), 34)};
        O.Dot(c, 27, 105 * rise);
        Ring(O, c, 27, 27, 240 * rise, 3);
        for (s32 n = 0; n < 16; ++n)
        {
            const float a = n * PI / 8 + o * 0.025f;
            const Vec q = AegyptPolar(c, n % 2 ? 58.0f : 44.0f, a);
            if (q.y < f.FV + 4)
            {
                Y.Poly({AegyptPolar(c, 33, a - 0.09f), AegyptPolar(c, 33, a + 0.09f), q}, 200 * rise);
            }
        }
    }
}

// ---- 5: Falke. Aton-Sonne, Lichtfalke, gefluegelte Sonnenscheibe ----

inline void AegyptVogel(Light& l, Light& bright, Light& eye, Vec p, float s, float flap, float turn, float v, bool stoss)
{
    const Tf P{p, s, turn};
    for (const float side : {-1.0f, 1.0f})
    {
        const float dim = side < 0 ? 1.0f : 0.6f;
        if (stoss) // Fluegel angelegt
        {
            Fill(l, P, {{8, 3 * side}, {-6, 9 * side}, {-34, 15 * side}, {-22, 6 * side}, {-10, 2 * side}}, v * dim);
            continue;
        }
        const float up = side < 0 ? flap : flap * 0.82f;
        for (s32 n = 0; n < 9; ++n) // Schwungfedern
        {
            const float u = n / 8.0f;
            const Vec tip{4 - 46.8f * std::pow(u, 0.8f) - 6 * (1 - u), -46 * up * (0.45f + 0.65f * u) - 2 + 7 * u};
            const Vec base{8 - 11 * u, -1 - 14 * up * u};
            (n % 3 == 0 ? bright : l).Path({P(base), P((base.x + tip.x) / 2 + 3, (base.y + tip.y) / 2 - 3 * up), P(tip)}, v * dim * (n % 2 ? 0.65f : 0.95f), 5 * s);
        }
    }
    Fill(l, P, {{18, -1}, {10, -6}, {-6, -5}, {-16, -1}, {-6, 5}, {9, 5}}, v);
    Fill(l, P, {{-14, -3}, {-32, -8}, {-35, 0}, {-32, 8}, {-14, 3}}, v * 0.85f);
    Fill(bright, P, {{14, -5}, {22, -5}, {28, 0}, {25, 3}, {21, 2}, {15, 4}}, v);
    eye.Dot(P(20, -1.6f), 1.5f * s, v);
}

inline void AegyptFalke(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    Light &G = f.L(Hue::Gold), &Y = f.L(Hue::Gelb, 5), &B = f.L(Hue::Blau, 5), &W = f.L(Hue::Weiss, 5), &O = f.B(Hue::Orange, 14), &R = f.B(Hue::Gelb);
    // Sonne steigt hinter Abe auf, Strahlen enden in kleinen Haenden (Aton)
    const float up = Ease(t, START, START + 44), shine = up * (1 - Ease(t, DRIN + 10, DRIN + 30));
    const Vec s{40, f.Sky(-60 - 112 * up, 46)};
    if (shine > 0)
    {
        O.Dot(s, 40, 130 * shine);
        Ring(R, s, 40, 40, 235 * shine, 3);
        for (s32 n = 0; n < 11; ++n)
        {
            const float a = PI * 0.02f + n * PI * 0.096f;
            const float len = std::max(46.0f, (62 + 46 * Ease(t, START + 26 + 2 * n, START + 40 + 2 * n)) * up + 3 * std::sin(o * 0.15f + n * 1.3f));
            const Vec q = AegyptPolar(s, len, a);
            R.Line(AegyptPolar(s, 45, a), q, 170 * shine, 2);
            for (const float d : {-0.5f, 0.0f, 0.5f})
            {
                R.Line(q, AegyptPolar(q, 7, a + d), 190 * shine);
            }
        }
    }
    // Lichtfalke loest sich aus der Sonne, kreist, stoesst herab
    const float b = Ease(t, START + 14, START + 32), flap = 0.5f * std::sin(o * 0.42f);
    const Vec kreis{s.x + 26 + 62 * std::sin(o * 0.07f), s.y - 2 + 10 * std::sin(o * 0.11f)};
    if (t < LOS)
    {
        if (b > 0)
        {
            AegyptVogel(G, Y, W, Mix(s, kreis, b), 1.15f * b, 0.55f + flap, -0.06f, 235 * b, false);
        }
        return;
    }
    if (t < DRIN + 3)
    {
        const float k = Ease(t, LOS, DRIN - 1), peak = std::min(-244.0f, f.MY - 200);
        const auto Way = [&](float u) {
            return Bezier(kreis, {f.MX * 0.52f, f.Sky(peak, 30)}, {f.MX * 0.67f, f.Sky(peak - 20, 30)}, {f.MX - 4, f.MY - 8}, std::max(0.0f, u));
        };
        const Vec p = Way(k), q = Way(k - 0.03f);
        const float turn = k > 0.001f ? std::atan2(p.y - q.y, p.x - q.x) * Ease(k, 0, 0.15f) : 0.0f;
        AegyptVogel(G, Y, W, p, 1.25f, 0.5f + flap, turn, 245, k > 0.5f);
        for (s32 j = 0; j < 12; ++j)
        {
            const Vec z = Way(k - 0.022f * j);
            Y.Dot({z.x + 4 * std::sin(j * 2 + o), z.y + 4 * std::cos(j * 3.0f)}, 3.4f - 0.25f * j, 170 * (1 - j / 12.0f) * Ease(k, 0, 0.1f));
        }
    }
    // Einschlag: Lichtkranz und Federregen
    const float u = t - DRIN + 1;
    if (u >= 0 && u < 14)
    {
        AegyptKranz(Y, {f.MX - 4, f.MY - 6}, 18, 5 * u, 22 + 7 * u, 0, 255 * (1 - u / 14), 3);
    }
    for (s32 i = 0; i < 20; ++i)
    {
        const float w = u - i * 0.5f;
        if (w < 0 || w >= 56)
        {
            continue;
        }
        Rnd q(431, i);
        const float a = q.Range(-PI, 0), far = q.Range(22, 80) * (1 - std::exp(-w / 5)), swing = std::sin(w * 0.2f + i);
        const Tf P{{f.MX - 4 + far * std::cos(a) + 8 * swing, std::min(f.FV - 1, f.MY - 10 + far * std::sin(a) + w * 1.5f)}, 1, 0.8f * swing};
        Fill(i % 3 == 0 ? G : (i % 3 == 1 ? B : Y), P, {{-9, 0}, {-3, -3}, {7, -2}, {11, 0}, {6, 2}, {-3, 2.4f}}, 235 * (1 - Ease(w, 38, 56)) * (1 - Ease(t, ENDE - 14, ENDE - 2)));
    }
    // Gefluegelte Sonnenscheibe bleibt ueber dem Opfer
    const float v = Ease(t, DRIN + 10, DRIN + 26) * f.out;
    if (v > 0)
    {
        const Vec c{f.MX - 2, f.Sky(f.MY - 70, 16) + 2 * std::sin(o * 0.2f)};
        for (const float side : {-1.0f, 1.0f})
        {
            for (s32 n = 0; n < 7; ++n)
            {
                const float len = (62 - 6 * n) * v;
                (n % 2 ? G : B).Path({{c.x + side * 9, c.y + 2 * n - 3}, {c.x + side * (9 + len * 0.6f), c.y - 7 + 3.2f * n}, {c.x + side * (9 + len), c.y - 2 + 4 * n}}, 230 * v, 3);
            }
        }
        f.L(Hue::Orange).Dot(c, 11, 235 * v);
        Ring(Y, c, 11, 11, 255 * v, 2);
    }
}

inline void DrawAegypten(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            AegyptHorus(f);
            break;
        case 1:
            AegyptSeelenwaage(f);
            break;
        case 2:
            AegyptBandagen(f);
            break;
        case 3:
            AegyptKatzen(f);
            break;
        case 4:
            AegyptSonnenkugel(f);
            break;
        default:
            AegyptFalke(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
