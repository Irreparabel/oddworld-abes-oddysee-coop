#pragma once

#include <memory>
#include <vector>

#include "ChantLight.hpp"

// COOP: Buehne fuer die Theme-Effekte: dieselbe Kurzsprache wie sprite-tool/chant_themes_mehr.py, damit die
// Vorlagen fast Zeile fuer Zeile uebertragbar sind. Header-only, engine-frei, nur Anzeige.
//
// Abes Fusspunkt ist (0, 0), das Opfer steht immer rechts (+x); steht es hinter Abe, wird die Buehne gespiegelt.
namespace Netplay {
namespace Chant {

// Zeitachse der Vorlagen: 6 Takte Vorlauf vor dem Chant
constexpr float START = 6;
constexpr float LOS = kRelease + START;
constexpr float DRIN = kHit + START;
constexpr float ENDE = kEnd + START;
constexpr float PI = kPi;

enum class Hue : u8
{
    Rot,
    Blut,
    Orange,
    Gelb,
    Gold,
    Gruen,
    Moos,
    Tuerkis,
    See,
    Blau,
    Tief,
    Lila,
    Dunkel,
    Pink,
    Weiss,
    Grau,
    Braun,
    Haut,
    Eis,
    Feuer,
    Schleim,
    Rosa,
    Creme,
    Ocker,
    Stein,
    Marmor,
    Knochen
};

using Shape = std::vector<Vec>;

inline Vec operator+(Vec a, Vec b)
{
    return {a.x + b.x, a.y + b.y};
}

// Gegenstueck zu tf(): lokale Zeichenkoordinaten -> Buehne (Lage, Groesse, Drehung, Spiegelung)
struct Tf
{
    Vec p;
    float s = 1, a = 0, flip = 1;

    Vec operator()(float x, float y) const
    {
        x *= flip;
        const float c = std::cos(a), n = std::sin(a);
        return {p.x + s * (x * c - y * n), p.y + s * (x * n + y * c)};
    }

    Vec operator()(Vec v) const
    {
        return (*this)(v.x, v.y);
    }
};

inline Shape Oval(float cx, float cy, float rx, float ry, s32 n = 20, float a0 = 0, float a1 = 2 * PI)
{
    Shape out;
    const s32 count = n + (std::fabs(a1 - a0) < 6.2f ? 1 : 0);
    for (s32 i = 0; i < count; ++i)
    {
        const float a = a0 + (a1 - a0) * i / n;
        out.push_back({cx + rx * std::cos(a), cy + ry * std::sin(a)});
    }
    return out;
}

inline Shape Curve(Vec p, Vec c, Vec d, Vec q, s32 n, float upTo = 1.0f)
{
    Shape out;
    for (s32 i = 0; i <= n; ++i)
    {
        out.push_back(Bezier(p, c, d, q, upTo * i / n));
    }
    return out;
}

class Stage final
{
public:
    // t: Zeitachse der Vorlagen (START..ENDE), bleibt stehen, solange die Simulation wartet. Fuer Ablaeufe (Ease).
    // o: Uhr in Spieltakten, laeuft immer weiter. Fuer alles, was schwingt, kreist oder flackert.
    float t = 0, o = 0;
    float on = 0, k = 0, hit = 0, out = 0; // sammeln, Flug, Treffer, Ausklang (1 -> 0), wie in Fx.draw

    float MX = 0, MY = 0;  // Mitte des Opfers (SMITTE)
    float FV = 0;          // Boden unter dem Opfer; Abes Boden ist 0
    Vec skopf;             // Kopf des Opfers (SKOPF)
    Vec hand{24, -54}, mund{18, -66}, kopf{12, -76}; // HAND, MUND, KOPF
    float left = 0, right = 0, top = 0;     // sichtbarer Bereich

    Look look;

    void Begin(const State& s)
    {
        mUsed.clear();
        look = {};
        mFade = s.fade;
        mFrame = s.abe;
        t = s.t + START;
        o = s.osc * 2;
        Vec v = mFrame.ToLocal(s.victim);
        if (s.behind)
        {
            mFrame.dir = -mFrame.dir;
            v = mFrame.ToLocal(s.victim);
        }
        const float vd = s.victimDir * mFrame.dir;
        MX = v.x + 2 * vd;
        FV = v.y;
        MY = v.y - 44;
        skopf = {v.x + 22 * vd, v.y - 62};
        const float a = mFrame.ToLocal({0, 0}).x, b = mFrame.ToLocal({static_cast<float>(kW), 0}).x;
        left = std::min(a, b);
        right = std::max(a, b);
        top = (4.0f - mFrame.foot.y) / mFrame.scale;
        on = Ease(t, START, START + 26);
        k = Ease(t, LOS + 2, DRIN - 2);
        hit = Ease(t, DRIN - 3, DRIN + 5);
        out = 1 - Ease(t, ENDE - 24, ENDE - 5);
    }

    // Boden zwischen Abe und Opfer (stehen sie verschieden hoch, laeuft er schraeg)
    float Floor(float x) const
    {
        return FV * std::min(1.0f, std::max(0.0f, x / std::max(1.0f, MX)));
    }

    // y nicht ueber den oberen Bildrand hinaus
    float Sky(float y, float margin = 0) const
    {
        return std::max(y, top + margin);
    }

    // Lichtebene vorn bzw. dahinter; gleiche Farbe = gleiche Ebene. blur wie in der Vorlage (Punkte).
    Light& L(Hue hue, float blur = 6, bool front = true, float gain = 1.7f)
    {
        struct Pair
        {
            Color core, glow;
        };
        static constexpr Pair kHues[] = {
            {{255, 60, 50}, {140, 8, 10}},
            {{150, 14, 22}, {70, 2, 6}},
            {{255, 140, 40}, {140, 50, 4}},
            {{255, 226, 110}, {160, 90, 8}},
            {{240, 180, 60}, {120, 66, 6}},
            {{90, 255, 90}, {12, 110, 20}},
            {{50, 130, 50}, {10, 54, 14}},
            {{80, 240, 220}, {8, 100, 100}},
            {{40, 130, 150}, {6, 50, 70}},
            {{90, 170, 255}, {14, 60, 150}},
            {{34, 66, 150}, {8, 20, 70}},
            {{190, 100, 255}, {70, 14, 130}},
            {{84, 40, 130}, {34, 8, 64}},
            {{255, 80, 190}, {130, 10, 90}},
            {{250, 252, 255}, {90, 110, 150}},
            {{130, 140, 160}, {36, 42, 56}},
            {{150, 92, 44}, {60, 30, 8}},
            {{225, 170, 120}, {90, 50, 20}},
            {{150, 230, 255}, {30, 90, 170}},
            {{255, 170, 60}, {190, 50, 4}},
            {{120, 235, 60}, {30, 110, 10}},
            {{255, 150, 210}, {150, 40, 100}},
            {{255, 236, 200}, {120, 80, 40}},
            {{220, 120, 50}, {90, 36, 8}},
            {{150, 165, 150}, {40, 56, 44}},
            {{225, 225, 215}, {70, 80, 100}},
            {{240, 230, 200}, {90, 70, 40}},
        };
        const Pair& p = kHues[static_cast<s32>(hue)];
        return Custom(static_cast<s32>(hue) * 2 + (front ? 1 : 0), p.core, p.glow, blur, gain, front);
    }

    Light& B(Hue hue, float blur = 6)
    {
        return L(hue, blur, false, 1.5f);
    }

    // Eigene Farben (Layer(...) der ersten fuenf Vorlagen). id: je Effekt frei waehlbar ab 100, je Ebene eine.
    Light& Custom(s32 id, Color core, Color glow, float blur, float gain, bool front)
    {
        for (const Used& u : mUsed)
        {
            if (u.id == id)
            {
                return *u.light;
            }
        }
        if (mUsed.size() == mPool.size())
        {
            mPool.push_back(std::make_unique<Light>());
        }
        Light& l = *mPool[mUsed.size()];
        l.Begin(mFrame, mFade, core, glow, blur <= 0 ? 0 : (blur <= 7 ? 1 : (blur <= 11 ? 2 : 3)), gain);
        mUsed.push_back({id, front, &l});
        return l;
    }

    std::vector<Light*> Lights(bool front) const
    {
        std::vector<Light*> list;
        for (const Used& u : mUsed)
        {
            if (u.front == front)
            {
                list.push_back(u.light);
            }
        }
        return list;
    }

    // Wie dark() der Vorlage Fx
    void Finster(float strength)
    {
        look.dark = strength * Ease(t, START, LOS - 20) * (1 - Ease(t, DRIN + 20, DRIN + 46));
    }

private:
    struct Used
    {
        s32 id;
        bool front;
        Light* light;
    };

    std::vector<std::unique_ptr<Light>> mPool;
    std::vector<Used> mUsed;
    Frame mFrame;
    float mFade = 1;
};

// ---- Zeichenhelfer, Namen und Reihenfolge der Argumente wie in der Vorlage ----

inline void Line(Light& l, const Shape& p, float v = 255, float w = 1)
{
    l.Path(p.data(), static_cast<s32>(p.size()), v, w);
}

inline void Closed(Light& l, Shape p, float v = 255, float w = 1)
{
    if (!p.empty())
    {
        p.push_back(p.front());
        Line(l, p, v, w);
    }
}

inline void Poly(Light& l, const Shape& p, float v = 255)
{
    l.Poly(p.data(), static_cast<s32>(p.size()), v);
}

inline Shape Map(const Tf& P, const Shape& p)
{
    Shape q;
    for (const Vec& a : p)
    {
        q.push_back(P(a));
    }
    return q;
}

// shape(): Form fuellen, auf Wunsch mit heller Kante auf edge (sonst auf derselben Ebene)
inline void Fill(Light& l, const Tf& P, const Shape& p, float v, float rand = 0, Light* edge = nullptr)
{
    const Shape q = Map(P, p);
    Poly(l, q, v);
    if (rand > 0)
    {
        Closed(edge ? *edge : l, q, rand, 1);
    }
}

// hole(): Loch in genau dieser Ebene
inline void Hole(Light& l, const Tf& P, const Shape& p)
{
    l.Over(true);
    Poly(l, Map(P, p), 0);
    l.Over(false);
}

// Ersetzend zeichnen (PIL ueberschreibt immer): z. B. dunklere Krater auf einem Mond
inline void PolyOver(Light& l, const Shape& p, float v)
{
    l.Over(true);
    Poly(l, p, v);
    l.Over(false);
}

// ring(): Ellipse oder Bogen
inline void Ring(Light& l, Vec p, float rx, float ry, float v = 255, float w = 1, float a0 = 0, float a1 = 2 * PI)
{
    constexpr s32 n = 48;
    Shape q;
    for (s32 i = 0; i <= n; ++i)
    {
        const float a = a0 + (a1 - a0) * i / n;
        q.push_back({p.x + rx * std::cos(a), p.y + ry * std::sin(a)});
    }
    Line(l, q, v, w);
}

inline void Rect(Light& l, float x, float y, float w, float h, float v)
{
    l.Poly({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, v);
}

// spray(): Teilchen fliegen ab t = 0 von from weg; floor = Boden, unter dem sie verschwinden
inline void Spray(Light& l, Vec from, float t, s32 n, s32 seed, float floor, float speed0 = 2, float speed1 = 6, float ang0 = -PI, float ang1 = 0, float life = 24, float g = 0.25f, float r = 1.6f, float v = 240)
{
    if (t < 0 || t >= life)
    {
        return;
    }
    for (s32 i = 0; i < n; ++i)
    {
        Rnd q(seed, i);
        const float a = q.Range(ang0, ang1), sp = q.Range(speed0, speed1);
        const Vec p{from.x + sp * std::cos(a) * t, from.y + sp * std::sin(a) * t + g * t * t};
        if (p.y < floor + 4)
        {
            l.Dot(p, r * q.Range(0.6f, 1.3f), v * (1 - t / life));
        }
    }
}

} // namespace Chant
} // namespace Netplay
