#pragma once

#include "ChantStage.hpp"

// COOP: Zeichenbausteine der zehn neueren Themes. Vorlage: sprite-tool/chant_themes_4.py und chant_themes_5.py.
namespace Netplay {
namespace Chant {

// np.random.normal, grob: Summe aus drei gleichverteilten Zahlen
inline float Normal(Rnd& q, float sigma)
{
    return sigma * (q.Range(-1, 1) + q.Range(-1, 1) + q.Range(-1, 1));
}

// Rest wie in Python: immer 0..n
inline float Mod(float a, float n)
{
    return a - n * std::floor(a / n);
}

inline Vec Polar(Vec c, float rx, float ry, float a)
{
    return {c.x + rx * std::cos(a), c.y + ry * std::sin(a)};
}

// Vierzackiger Funkelstern
inline void Stern(Light& l, Vec p, float r, float v, float a = 0)
{
    if (r > 0.5f && v > 4)
    {
        Fill(l, {p, r, a}, {{0, -1}, {0.18f, -0.18f}, {1, 0}, {0.18f, 0.18f}, {0, 1}, {-0.18f, 0.18f}, {-1, 0}, {-0.18f, -0.18f}}, v);
    }
}

// Zuengelnde Flamme, p = Fusspunkt, kern = heller Kern. h < 0: nach unten.
inline void Flamme(Light& l, Light& kern, Vec p, float h, float w, float t, float v, float seed = 0)
{
    const float s = w * 0.5f * std::sin(t * 0.5f + seed * 1.7f);
    const float q = h * (1 + 0.14f * std::sin(t * 0.8f + seed * 2.3f));
    const auto zunge = [&](Light& m, float k, float b) {
        m.Poly({{p.x - w * k, p.y - q * 0.22f * k}, {p.x - w * 0.75f * k + s * 0.3f, p.y - q * 0.55f * k}, {p.x + s * k, p.y - q * k}, {p.x + w * 0.7f * k + s * 0.3f, p.y - q * 0.5f * k},
                {p.x + w * k, p.y - q * 0.2f * k}, {p.x + w * 0.5f * k, p.y}, {p.x - w * 0.5f * k, p.y}},
               v * b);
    };
    zunge(l, 1, 0.75f);
    zunge(kern, 0.55f, 1);
}

// Galoppierender Vierbeiner, p = Boden unter der Mitte. Liefert die Zeichenkoordinaten; y = Rumpfhoehe.
struct Tier
{
    Tf P;
    float y;
};

inline Tier Vier(Light& l, Light& kante, Vec p, float s, float t, float v, float rx = 20, float ry = 8, float bein = 16, float tempo = 0.5f, float a = 0, float dick = 3, float flip = 1)
{
    const Tf P{{p.x, p.y - 3 * s * std::fabs(std::sin(t * tempo))}, s, a, flip};
    const float y = -bein - ry * 0.5f;
    constexpr float kBein[4][2] = {{-0.75f, 0}, {-0.6f, 0.9f}, {0.62f, 2.6f}, {0.78f, 3.5f}};
    for (s32 j = 0; j < 4; ++j)
    {
        const float x = kBein[j][0] * rx, w = std::sin(t * tempo + kBein[j][1]), hoch = std::max(0.0f, std::cos(t * tempo + kBein[j][1]));
        l.Path({P(x, y), P(x + w * bein * 0.4f, y * 0.5f), P(x + w * bein * 0.8f, -hoch * bein * 0.35f)}, v * (j % 2 ? 0.6f : 0.95f), dick * s);
    }
    Fill(l, P, Oval(0, y, rx, ry), v * 0.6f, v, &kante);
    return {P, y};
}

inline void Vogel(Light& l, Vec p, float s, float t, float v, float a = 0, float flip = 1, float schnabel = 5)
{
    const Tf P{p, s, a, flip};
    const float f = 11 * std::sin(t * 0.7f);
    Fill(l, P, {{-13, 0}, {-4, -3}, {5, -4}, {9, -3}, {9 + schnabel, -1}, {8, 1}, {3, 3}, {-6, 3}, {-15, 5}}, v);
    for (const float k : {1.0f, 0.75f})
    {
        Fill(l, P, {{-5, -2}, {4, -3}, {-1, -f * k - 4}, {-10, -f * k * 1.5f - 5}, {-14, -f * k * 1.3f}, {-8, -f * k * 0.6f}}, v * k);
    }
}

// Kleines Maennchen im Marsch, p = Boden
inline Tf Figur(Light& l, Light& kante, Vec p, float s, float t, float v, float tempo = 0.4f, float flip = 1, float kopf = 5, float dick = 3)
{
    const Tf P{{p.x, p.y - 1.5f * s * std::fabs(std::sin(t * tempo))}, s, 0, flip};
    const float w = 5 * std::sin(t * tempo);
    l.Line(P(0, -12), P(w, 0), v, dick * s);
    l.Line(P(0, -12), P(-w, 0), v * 0.75f, dick * s);
    Fill(l, P, {{-4, -24}, {4, -24}, {5, -11}, {-5, -11}}, v * 0.75f, v, &kante);
    l.Dot(P(1, -24 - kopf), kopf * s, v);
    return P;
}

// Stossringe am Boden, u = Takte seit dem Einschlag
inline void Ringe(Light& l, Vec p, float u, float dauer, float v = 255, s32 n = 2, float flach = 0.25f, float tempo = 6)
{
    for (s32 j = 0; j < n; ++j)
    {
        const float k = u - 5 * j;
        if (k >= 0 && k < dauer)
        {
            Ring(l, p, tempo * k + 4, (tempo * k + 4) * flach, v * (1 - k / dauer), 3);
        }
    }
}

inline void Blatt(Light& l, Light& ader, Vec p, float s, float a, float v)
{
    const Tf P{p, s, a};
    Fill(l, P, {{0, 0}, {9, -7}, {22, -8}, {36, 0}, {22, 7}, {9, 6}}, v * 0.7f);
    ader.Line(P(0, 0), P(34, 0), v);
    for (const float x : {9.0f, 17.0f, 25.0f})
    {
        ader.Line(P(x, 0), P(x + 5, -5), v * 0.7f);
        ader.Line(P(x, 0), P(x + 5, 5), v * 0.7f);
    }
}

} // namespace Chant
} // namespace Netplay
