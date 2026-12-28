#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "../Types.hpp"

// windows.h macht aus diesen Namen Makros
#undef min
#undef max
#undef near
#undef far

// COOP: Chant-Effekte als Lichtebenen, die auf das fertige Bild addiert werden. Header-only und engine-frei.
// Nur Anzeige: nichts hiervon geht in die Simulation ein, der Zufall ist eigener (Rnd).
//
// Koordinaten: x = Bildpunkt (0..639), y = doppelte Bildzeile (0..479), also quadratisch. Die Effekte rechnen
// relativ zu Abes Fusspunkt, Blick nach +x, y nach oben negativ; Frame rechnet das auf den Bildschirm um.
namespace Netplay {
namespace Chant {

constexpr s32 kW = 640;
constexpr s32 kH = 240;

// Zeitachse in Spieltakten, wie Abe::Motion_150_Chant_42FD50: sammeln, Flug, Flackern des Opfers
constexpr float kRelease = 70.0f;
constexpr float kHit = 100.0f;
constexpr float kEnd = 160.0f;
constexpr float kAmbient = 26.0f; // so weit laedt es sich ohne Opfer in der Naehe auf

constexpr float kPi = 3.14159265f;

struct Vec
{
    float x = 0, y = 0;
};

struct Color
{
    float r, g, b;
};

inline float Ease(float t, float a, float b)
{
    const float x = std::min(1.0f, std::max(0.0f, (t - a) / (b - a)));
    return x * x * (3.0f - 2.0f * x);
}

inline Vec Mix(Vec a, Vec b, float k)
{
    return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k};
}

inline Vec Bezier(Vec p, Vec c, Vec d, Vec q, float k)
{
    const float n = 1.0f - k;
    const float a = n * n * n, b = 3 * k * n * n, e = 3 * k * k * n, f = k * k * k;
    return {a * p.x + b * c.x + e * d.x + f * q.x, a * p.y + b * c.y + e * d.y + f * q.y};
}

// Eigener Zufall: gleiche Zahlen fuer gleiche Schluessel, damit nichts zwischen den Bildern springt.
class Rnd final
{
public:
    Rnd(s32 a, s32 b, s32 c = 0)
        : mState(static_cast<u32>(a) * 2654435761u ^ static_cast<u32>(b) * 2246822519u ^ static_cast<u32>(c) * 3266489917u)
    {
        Next();
        Next();
    }

    float Range(float lo, float hi)
    {
        return lo + (hi - lo) * static_cast<float>(Next() >> 8) / 16777216.0f;
    }

private:
    u32 Next()
    {
        mState += 0x9E3779B9u;
        u32 z = mState;
        z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
        z = (z ^ (z >> 13)) * 0xC2B2AE35u;
        return z ^ (z >> 16);
    }

    u32 mState;
};

// Wohin gezeichnet wird: Abes Fusspunkt auf dem Bildschirm, Groesse und Blickrichtung (1 oder -1).
struct Frame
{
    Vec foot;
    float scale = 1.0f;
    float dir = 1.0f;

    Vec ToScreen(Vec p) const
    {
        return {foot.x + dir * scale * p.x, foot.y + scale * p.y};
    }

    Vec ToLocal(Vec p) const
    {
        return {dir * (p.x - foot.x) / scale, (p.y - foot.y) / scale};
    }
};

// Eine Lichtebene: scharfer Kern plus weicher Schein.
class Light final
{
public:
    Light()
        : mPx(kW * kH, 0)
        , mBlur(kBw * kBh, 0.0f)
        , mTmp(kBw * kBh, 0.0f)
    { }

    // reach: Reichweite des Scheins in Zellen zu 4 Punkten
    void Begin(const Frame& frame, float fade, Color core, Color glow, s32 reach, float gain)
    {
        if (mX1 >= mX0)
        {
            for (s32 y = mY0; y <= mY1; ++y)
            {
                std::memset(&mPx[y * kW + mX0], 0, static_cast<size_t>(mX1 - mX0 + 1));
            }
        }
        mX0 = kW;
        mY0 = kH;
        mX1 = mY1 = -1;
        mFrame = frame;
        mFade = fade;
        mCore = core;
        mGlow = glow;
        mReach = reach;
        mGain = gain;
        mOver = false;
    }

    // true: Zeichnen ersetzt, was auf dieser Ebene liegt (0 schneidet Loecher), statt das Hellere zu behalten
    void Over(bool on)
    {
        mOver = on;
    }

    bool Empty() const
    {
        return mX1 < mX0;
    }

    void Dot(Vec p, float r, float v = 255.0f)
    {
        p = mFrame.ToScreen(p);
        Capsule(p, p, std::max(0.75f, r * mFrame.scale), v);
    }

    void Line(Vec a, Vec b, float v = 255.0f, float w = 1.0f)
    {
        a = mFrame.ToScreen(a);
        b = mFrame.ToScreen(b);
        w *= mFrame.scale;
        if (w < 1.75f)
        {
            Thin(a, b, v);
        }
        else
        {
            Capsule(a, b, w * 0.5f, v);
        }
    }

    void Path(const Vec* p, s32 count, float v = 255.0f, float w = 1.0f)
    {
        for (s32 i = 0; i + 1 < count; ++i)
        {
            Line(p[i], p[i + 1], v, w);
        }
    }

    void Path(std::initializer_list<Vec> p, float v = 255.0f, float w = 1.0f)
    {
        Path(p.begin(), static_cast<s32>(p.size()), v, w);
    }

    void Poly(std::initializer_list<Vec> points, float v = 255.0f)
    {
        Poly(points.begin(), static_cast<s32>(points.size()), v);
    }

    // Gefuelltes Vieleck (gerade-ungerade), hoechstens 64 Ecken
    void Poly(const Vec* points, s32 count, float v = 255.0f)
    {
        constexpr s32 kMax = 64;
        Vec p[kMax];
        const s32 n = std::min(kMax, count);
        float top = 1e9f, bottom = -1e9f;
        for (s32 i = 0; i < n; ++i)
        {
            p[i] = mFrame.ToScreen(points[i]);
            top = std::min(top, p[i].y);
            bottom = std::max(bottom, p[i].y);
        }
        const s32 y1 = std::min(kH - 1, Floor(bottom / 2));
        for (s32 y = std::max(0, Floor(top / 2)); y <= y1; ++y)
        {
            const float yy = 2.0f * y + 1.0f;
            float cut[kMax];
            s32 cuts = 0;
            for (s32 i = 0; i < n; ++i)
            {
                const Vec a = p[i], b = p[(i + 1) % n];
                if ((a.y <= yy) != (b.y <= yy))
                {
                    cut[cuts++] = a.x + (b.x - a.x) * (yy - a.y) / (b.y - a.y);
                }
            }
            std::sort(cut, cut + cuts);
            for (s32 i = 0; i + 1 < cuts; i += 2)
            {
                Span(y, Floor(cut[i] + 0.5f), Floor(cut[i + 1]), v);
            }
        }
        for (s32 i = 0; i < n; ++i) // Rand, damit schmale Formen nicht verschwinden
        {
            Thin(p[i], p[(i + 1) % n], v);
        }
    }

    void Ring(Vec c, float r, float v, float w, float a0, float a1, float rough = 0.0f, s32 seed = 0)
    {
        constexpr s32 kSteps = 40;
        Rnd rnd(seed, 5);
        Vec last;
        for (s32 i = 0; i <= kSteps; ++i)
        {
            const float a = a0 + (a1 - a0) * i / kSteps;
            const float rr = r + rnd.Range(-1.7f, 1.7f) * rough;
            const Vec p{c.x + rr * std::cos(a), c.y + rr * std::sin(a)};
            if (i > 0)
            {
                Line(last, p, v, w);
            }
            last = p;
        }
    }

    // Einzelner Bildpunkt in Bildschirmkoordinaten
    void Plot(s32 x, s32 y, float v)
    {
        Span(y, x, x, v);
    }

    const Frame& Where() const
    {
        return mFrame;
    }

    // Weichzeichnen und den Bereich melden, den die Ebene beleuchtet. false: nichts zu sehen.
    bool Finish(s32& x0, s32& y0, s32& x1, s32& y1)
    {
        if (Empty())
        {
            return false;
        }
        const s32 pad = 3 * mReach + 1;
        mBx0 = std::max(0, mX0 / 4 - pad);
        mBx1 = std::min(kBw - 1, mX1 / 4 + pad);
        mBy0 = std::max(0, mY0 / 2 - pad);
        mBy1 = std::min(kBh - 1, mY1 / 2 + pad);
        if (mReach > 0)
        {
            float* blur = mBlur.data();
            for (s32 by = mBy0; by <= mBy1; ++by)
            {
                const u8* row = &mPx[by * 2 * kW];
                for (s32 bx = mBx0; bx <= mBx1; ++bx)
                {
                    const u8* a = row + bx * 4;
                    const u8* b = a + kW;
                    blur[by * kBw + bx] = static_cast<float>(a[0] + a[1] + a[2] + a[3] + b[0] + b[1] + b[2] + b[3]) * (mGain / 8.0f);
                }
            }
            for (s32 pass = 0; pass < 3; ++pass)
            {
                Box(mBx0, mBx1, mBy0, mBy1, 1, kBw);
                Box(mBy0, mBy1, mBx0, mBx1, kBw, 1);
            }
        }
        x0 = std::min(x0, mBx0 * 4);
        x1 = std::max(x1, mBx1 * 4 + 3);
        y0 = std::min(y0, mBy0 * 2);
        y1 = std::max(y1, mBy1 * 2 + 1);
        return true;
    }

    // Zeile y auf rgb (kW * 3 Werte, 0..255) addieren. Nach Finish.
    void AddRow(s32 y, s32* rgb) const
    {
        if (Empty() || y < mBy0 * 2 || y > mBy1 * 2 + 1)
        {
            return;
        }
        const u8* px = &mPx[y * kW];
        if (y >= mY0 && y <= mY1)
        {
            const s32 r = static_cast<s32>(mCore.r * 256.0f / 255.0f), g = static_cast<s32>(mCore.g * 256.0f / 255.0f), b = static_cast<s32>(mCore.b * 256.0f / 255.0f);
            for (s32 x = mX0; x <= mX1; ++x)
            {
                const s32 v = px[x];
                if (v)
                {
                    rgb[x * 3] += v * r >> 8;
                    rgb[x * 3 + 1] += v * g >> 8;
                    rgb[x * 3 + 2] += v * b >> 8;
                }
            }
        }
        if (mReach == 0)
        {
            return;
        }
        // Schein zwischen den Zellen linear verlaufen lassen
        const float fy = std::max(0.0f, (y - 0.5f) / 2.0f);
        const s32 by = std::min(static_cast<s32>(fy), kBh - 2);
        const float ky = std::min(1.0f, fy - by);
        const float* a = &mBlur[by * kBw];
        const float* b = a + kBw;
        const bool useA = by >= mBy0 && by <= mBy1;
        const bool useB = by + 1 >= mBy0 && by + 1 <= mBy1;
        const auto cell = [&](s32 bx) {
            const float v = (useA ? a[bx] * (1.0f - ky) : 0.0f) + (useB ? b[bx] * ky : 0.0f);
            return std::min(255.0f, v);
        };
        float left = cell(mBx0);
        for (s32 bx = mBx0; bx <= mBx1; ++bx)
        {
            const float right = bx < mBx1 ? cell(bx + 1) : 0.0f;
            if (left > 0.5f || right > 0.5f)
            {
                for (s32 i = 0; i < 4; ++i)
                {
                    const float v = (left + (right - left) * (i * 0.25f + 0.125f)) * (1.0f / 255.0f);
                    s32* out = rgb + (bx * 4 + i) * 3;
                    out[0] += static_cast<s32>(v * mGlow.r);
                    out[1] += static_cast<s32>(v * mGlow.g);
                    out[2] += static_cast<s32>(v * mGlow.b);
                }
            }
            left = right;
        }
    }

private:
    static constexpr s32 kBw = kW / 4;
    static constexpr s32 kBh = kH / 2;

    static s32 Floor(float v)
    {
        return static_cast<s32>(std::floor(std::min(1e6f, std::max(-1e6f, v))));
    }

    void Span(s32 y, s32 x0, s32 x1, float v)
    {
        x0 = std::max(x0, 0);
        x1 = std::min(x1, kW - 1);
        const s32 level = static_cast<s32>(std::min(255.0f, v * mFade));
        if (y < 0 || y >= kH || x0 > x1 || (level < 4 && !mOver))
        {
            return;
        }
        u8* row = &mPx[y * kW];
        if (mOver)
        {
            std::memset(row + x0, level < 4 ? 0 : level, static_cast<size_t>(x1 - x0 + 1));
            if (level < 4)
            {
                return;
            }
        }
        for (s32 x = x0; x <= x1; ++x)
        {
            row[x] = std::max(row[x], static_cast<u8>(level));
        }
        mX0 = std::min(mX0, x0);
        mX1 = std::max(mX1, x1);
        mY0 = std::min(mY0, y);
        mY1 = std::max(mY1, y);
    }

    void Thin(Vec a, Vec b, float v)
    {
        const float dx = b.x - a.x, dy = (b.y - a.y) / 2;
        const s32 steps = std::min(2000, static_cast<s32>(std::max(std::fabs(dx), std::fabs(dy))) + 1);
        for (s32 i = 0; i <= steps; ++i)
        {
            const float k = static_cast<float>(i) / steps;
            const s32 x = Floor(a.x + dx * k);
            Span(Floor(a.y / 2 + dy * k), x, x, v);
        }
    }

    // Alles, was naeher als r an der Strecke liegt
    void Capsule(Vec a, Vec b, float r, float v)
    {
        const float dx = b.x - a.x, dy = b.y - a.y;
        const float len2 = dx * dx + dy * dy;
        const s32 y1 = std::min(kH - 1, Floor((std::max(a.y, b.y) + r) / 2));
        const s32 x0 = std::max(0, Floor(std::min(a.x, b.x) - r)), x1 = std::min(kW - 1, Floor(std::max(a.x, b.x) + r));
        for (s32 y = std::max(0, Floor((std::min(a.y, b.y) - r) / 2)); y <= y1; ++y)
        {
            const float py = 2.0f * y + 1.0f - a.y;
            s32 from = kW, to = -1;
            for (s32 x = x0; x <= x1; ++x)
            {
                const float px = x + 0.5f - a.x;
                const float k = len2 > 0 ? std::min(1.0f, std::max(0.0f, (px * dx + py * dy) / len2)) : 0.0f;
                const float ex = px - dx * k, ey = py - dy * k;
                if (ex * ex + ey * ey <= r * r + 0.5f)
                {
                    from = std::min(from, x);
                    to = x;
                }
            }
            Span(y, from, to, v);
        }
    }

    // Gleitender Mittelwert entlang einer Richtung (step), fuer jede Zeile quer dazu (cross)
    void Box(s32 lo, s32 hi, s32 from, s32 to, s32 step, s32 cross)
    {
        const float norm = 1.0f / (2 * mReach + 1);
        const float* src = mBlur.data();
        float* dst = mTmp.data();
        for (s32 n = from; n <= to; ++n)
        {
            const s32 base = n * cross;
            float sum = 0.0f;
            for (s32 i = lo; i <= std::min(hi, lo + mReach); ++i)
            {
                sum += src[base + i * step];
            }
            for (s32 i = lo; i <= hi; ++i)
            {
                dst[base + i * step] = sum * norm;
                if (i + mReach + 1 <= hi)
                {
                    sum += src[base + (i + mReach + 1) * step];
                }
                if (i - mReach >= lo)
                {
                    sum -= src[base + (i - mReach) * step];
                }
            }
        }
        mBlur.swap(mTmp);
    }

    std::vector<u8> mPx;
    std::vector<float> mBlur, mTmp; // 160x120 Zellen zu 4x2 Bildpunkten
    Frame mFrame;
    float mFade = 1.0f;
    Color mCore = {}, mGlow = {};
    s32 mReach = 0;
    float mGain = 1.0f;
    bool mOver = false;
    s32 mX0 = kW, mY0 = kH, mX1 = -1, mY1 = -1;
    s32 mBx0 = 0, mBy0 = 0, mBx1 = -1, mBy1 = -1;
};

// Ein Bild des Shrykulls: Helligkeit 0..255 je Punkt, 0 = durchsichtig. x, y = Versatz zum Fusspunkt in Bildpunkten.
struct Ghost
{
    s32 w = 0, h = 0, x = 0, y = 0;
    std::vector<u8> light;
};

struct State
{
    float t = 0;    // Zeitachse: 0..kRelease sammeln, ..kHit Flug, ..kEnd Nachwirkung
    float osc = 0;  // laufende Uhr fuer Schwingungen, halb so schnell wie die Spieltakte
    float fade = 1; // Ausblenden nach Abbruch
    Frame abe;
    Vec victim;            // Fusspunkt des Opfers auf dem Bildschirm; nur nach kRelease benutzt
    float victimDir = -1;  // Blickrichtung des Opfers auf dem Bildschirm
    bool behind = false;   // Opfer hinter Abe: die Buehne steht dann gespiegelt (nur Stage)
};

// Was ein Effekt ueber die Lichtebenen hinaus will
struct Look
{
    float dark = 0;          // Hintergrund abdunkeln, 0..1
    float flash = 0;         // Aufblitzen des ganzen Bilds, 0..1
    float jerkX = 0, jerkY = 0; // Zappeln des Opfers in Bildpunkten
};

} // namespace Chant
} // namespace Netplay
