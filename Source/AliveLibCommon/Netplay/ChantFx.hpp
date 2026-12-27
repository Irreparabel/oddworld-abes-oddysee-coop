#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "../Types.hpp"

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

    // Gefuelltes Vieleck (gerade-ungerade), hoechstens 12 Ecken
    void Poly(std::initializer_list<Vec> points, float v = 255.0f)
    {
        Vec p[12];
        const s32 n = std::min<s32>(12, static_cast<s32>(points.size()));
        float top = 1e9f, bottom = -1e9f;
        for (s32 i = 0; i < n; ++i)
        {
            p[i] = mFrame.ToScreen(points.begin()[i]);
            top = std::min(top, p[i].y);
            bottom = std::max(bottom, p[i].y);
        }
        const s32 y1 = std::min(kH - 1, Floor(bottom / 2));
        for (s32 y = std::max(0, Floor(top / 2)); y <= y1; ++y)
        {
            const float yy = 2.0f * y + 1.0f;
            float cut[12];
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
        if (y < 0 || y >= kH || x0 > x1 || level < 4)
        {
            return;
        }
        u8* row = &mPx[y * kW];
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
};

// Was ein Effekt ueber die Lichtebenen hinaus will
struct Look
{
    float dark = 0;          // Hintergrund abdunkeln, 0..1
    float flash = 0;         // Aufblitzen des ganzen Bilds, 0..1
    float jerkX = 0, jerkY = 0; // Zappeln des Opfers in Bildpunkten
};

// Flackerfarbe von Abe und Opfer (128 = unveraendert)
inline Color Flicker(s32 effect)
{
    constexpr Color k[] = {{128, 255, 255}, {192, 173, 102}, {58, 141, 218}, {218, 134, 64}, {192, 77, 205}, {115, 218, 90}};
    return k[effect >= 0 && effect < 6 ? effect : 0];
}

class Painter final
{
public:
    // Ebenen dahinter: mBack, davor: mFront
    Light mBack[3];
    Light mFront[3];

    // effect wie AbeProfile::chant. ghost nur fuer den Shrykull, darf fehlen.
    Look Draw(s32 effect, const State& s, const Ghost* ghost = nullptr)
    {
        mS = s;
        mO = s.osc;
        const Vec v = s.abe.ToLocal(s.victim);
        mV = v;
        const float vd = s.victimDir * s.abe.dir; // Blick des Opfers, relativ zu Abes Richtung
        mVd = vd;
        mHead = {v.x + 22 * vd, v.y - 62};
        mMid = {v.x + 2 * vd, v.y - 44};
        mQ = v.x >= 0 ? 1.0f : -1.0f;
        mTop = (14.0f - s.abe.foot.y) / s.abe.scale;
        for (Light* l : {&mBack[0], &mBack[1], &mBack[2], &mFront[0], &mFront[1], &mFront[2]})
        {
            l->Begin(s.abe, s.fade, {}, {}, 0, 0);
        }
        mLook = {};
        if (s.t < kEnd && s.fade > 0)
        {
            switch (effect)
            {
                case 0:
                    Sparks();
                    break;
                case 1:
                    Birds();
                    break;
                case 2:
                    Hands();
                    break;
                case 3:
                    Echo();
                    break;
                case 4:
                    Puppet();
                    break;
                case 5:
                    Shrykull(ghost);
                    break;
                default:
                    break;
            }
        }
        return mLook;
    }

private:
    static constexpr Vec kHand = {24, -54};
    static constexpr Vec kMouth = {18, -66};

    void Set(Light& l, Color core, Color glow, s32 reach, float gain)
    {
        l.Begin(mS.abe, mS.fade, core, glow, reach, gain);
    }

    // -- 0: Original, nur fuer die Vorschau im Erstellungsbildschirm (im Spiel zeichnet es die Engine) --
    void Sparks()
    {
        Set(mBack[0], {60, 170, 170}, {10, 70, 80}, 1, 2.2f);
        Set(mFront[0], {170, 255, 255}, {20, 110, 120}, 1, 2.4f);
        for (s32 i = 0; i < 14; ++i)
        {
            Rnd g(7, i);
            const float a = g.Range(0, 6.28f) + mO * g.Range(0.3f, 0.42f);
            const Vec p{4 + g.Range(62, 76) * std::cos(a), -70 + g.Range(-22, 22) + 18 * std::sin(a)};
            Light& l = std::sin(a) > -0.2f ? mFront[0] : mBack[0];
            l.Dot(p, 1.6f + 1.4f * std::sin(mO * 1.1f + i), 235 * Ease(mS.t, i * 4.0f, i * 4.0f + 4));
        }
    }

    // -- 1: Geistervoegel --
    bool BirdAt(s32 i, float back, Vec& p, float& depth) const
    {
        const float t = mS.t - back;
        const float o = mO - back * 0.5f;
        Rnd g(11, i);
        const float born = 4.0f * i;
        const float r = g.Range(48, 82), h = g.Range(-125, -30), speed = g.Range(0.16f, 0.24f), a0 = g.Range(0, 6.28f), top = g.Range(-265, -165);
        const float go = kRelease + i;
        const float k = (t - go) / 19.0f;
        if (t < born || k > 1)
        {
            return false;
        }
        const float a = a0 + speed * o;
        const float out = Ease(t, born, born + 14);
        p = {10 + r * out * std::cos(a), h * out + kHand.y * (1 - out) + 12 * out * std::sin(a) + 4 * std::sin(o * 0.3f + i)};
        depth = std::sin(a);
        if (k > 0)
        {
            const float peak = std::max(top, mTop);
            p = Bezier(p, {p.x + 40 * mQ, peak}, {mHead.x - 90 * mQ, peak}, mHead, k * k * (3 - 2 * k));
            depth = 1;
        }
        return true;
    }

    void Birds()
    {
        const float t = mS.t;
        Light &trail = mBack[0], &behind = mBack[1], &ahead = mFront[0];
        Set(trail, {110, 74, 20}, {60, 34, 4}, 1, 1.6f);
        Set(behind, {150, 120, 60}, {70, 40, 8}, 1, 1.6f);
        Set(ahead, {255, 236, 190}, {150, 92, 20}, 1, 1.9f);
        for (s32 i = 0; i < 14; ++i)
        {
            Vec p, q;
            float z = 0, zq = 0;
            if (!BirdAt(i, 0, p, z))
            {
                continue;
            }
            if (!BirdAt(i, 2, q, zq))
            {
                q = {p.x - 1, p.y};
            }
            Light& l = z > -0.2f ? ahead : behind;
            const float d = std::atan2(p.y - q.y, p.x - q.x), c = std::cos(d), s = std::sin(d);
            const float up = c >= 0 ? 1.0f : -1.0f, size = 1 + 0.16f * z;
            const auto P = [&](float x, float y) { return Vec{p.x + size * (x * c - y * up * s), p.y + size * (x * s + y * up * c)}; };
            const float flap = std::sin(mO * 1.9f + i * 1.7f);
            l.Poly({P(7, 0), P(3, -2), P(-4, -1), P(-9, -3), P(-8, 0), P(-9, 2), P(-3, 2), P(3, 2)});
            for (const float side : {-1.0f, 1.0f})
            {
                const float y = -11 * flap * (side > 0 ? 1.0f : 0.8f) - 1;
                l.Poly({P(3, -1), P(1 + side, y * 0.7f), P(-4 + 2 * side, y * 1.15f), P(-3, y * 0.45f), P(-4, 0)}, side > 0 ? 255.0f : 166.0f);
            }
            Vec last = p;
            for (s32 k = 1; k < 9; ++k)
            {
                Vec n;
                float zn = 0;
                if (!BirdAt(i, static_cast<float>(k), n, zn))
                {
                    break;
                }
                trail.Line(last, n, 150 * (1 - k / 9.0f));
                last = n;
            }
        }
        // Federn: beim Einschlag platzen sie auf und schaukeln zu Boden
        for (s32 i = 0; i < 22; ++i)
        {
            Rnd g(12, i);
            const float u = t - (kRelease + 19 + i * 0.75f);
            if (u < 0 || u >= 52)
            {
                continue;
            }
            const float a = g.Range(-kPi, 0), speed = g.Range(20, 62), k = 1 - std::exp(-u / 5);
            const float x = mHead.x + speed * std::cos(a) * k + 7 * std::sin(u * 0.2f + i);
            const float y = std::min(mV.y - 1, mHead.y + speed * std::sin(a) * k + u * 1.7f);
            const float r = 0.7f * std::cos(u * 0.2f + i), c = 6 * std::cos(r), s = 6 * std::sin(r);
            ahead.Poly({{x - c, y - s}, {x + s * 0.3f, y - 2 * std::cos(r)}, {x + c, y + s}, {x - s * 0.3f, y + 2 * std::cos(r)}}, 235 * (1 - Ease(u, 34, 52)));
        }
        const float k = Ease(t, kRelease + 17, kHit) * (1 - Ease(t, kHit, kHit + 16));
        if (k > 0)
        {
            ahead.Dot(mHead, 9 * k, 200 * k);
        }
        // Lichtfluegel hinter dem Opfer, solange es flackert
        const float w = Ease(t, kHit, kHit + 8) * (1 - Ease(t, kEnd - 26, kEnd - 8));
        for (const float side : {-1.0f, 1.0f})
        {
            for (s32 n = 0; w > 0 && n < 6; ++n)
            {
                const float a = -0.25f - n * 0.22f + 0.12f * std::sin(mO * 0.5f), l = (62 - n * 6) * w;
                const Vec o{mMid.x + side * 4, mMid.y - 10};
                behind.Path({o, {o.x + side * l * 0.5f * std::cos(a), o.y + l * 0.75f * std::sin(a) - 6}, {o.x + side * l * std::cos(a), o.y + l * std::sin(a) + 6}}, 230 * w, 3);
            }
        }
    }

    // -- 2: Geisterhaende --
    // Ballen, drei Finger, Daumen. a = Richtung der Finger, close = Griff.
    static void Hand(Light& l, Vec p, float a, float s, float v, float close, float side)
    {
        const float ca = std::cos(a), sa = std::sin(a);
        const auto P = [&](float x, float y) { return Vec{p.x + s * (x * ca - y * side * sa), p.y + s * (x * sa + y * side * ca)}; };
        l.Poly({P(-3, -2.5f), P(1, -4), P(5, -3.8f), P(6, 0), P(5, 3.8f), P(1, 4), P(-3, 2.5f)}, v);
        for (s32 n = -1; n <= 1; ++n)
        {
            const float spread = 0.32f * n, len = n == 0 ? 9.5f : 8.0f, bend = spread + close * 1.55f;
            const Vec m{5 + len * 0.5f * std::cos(spread), 3.0f * n + len * 0.5f * std::sin(spread)};
            const Vec e{m.x + len * 0.55f * std::cos(bend), m.y + len * 0.55f * std::sin(bend)};
            l.Path({P(4, 3.0f * n), P(m.x, m.y), P(e.x, e.y)}, v, s * 2.3f);
        }
        l.Path({P(0, 3), P(3, 7.5f), P(6 + close, 9 - 2 * close)}, v, s * 2.2f);
    }

    // Arm vom Boden bis zur Hand, unten durchsichtig. Liefert die Richtung am Handgelenk.
    static float Arm(Light& l, Vec foot, Vec p, float s, float v, float bend)
    {
        const Vec c{(foot.x + p.x) / 2 + bend, (foot.y + p.y) / 2};
        Vec last = foot, before = foot;
        for (s32 k = 1; k <= 10; ++k)
        {
            const Vec n = Bezier(foot, c, c, p, k / 10.0f);
            l.Line(last, n, v * (0.07f + 0.05f * k), s * (2 + 0.22f * k));
            before = k == 9 ? last : before;
            last = n;
        }
        return std::atan2(p.y - before.y, p.x - before.x);
    }

    void Hands()
    {
        const float t = mS.t;
        Light &fog = mBack[0], &behind = mBack[1], &ahead = mFront[0];
        Set(fog, {0, 0, 0}, {16, 80, 120}, 3, 1.8f);
        Set(behind, {24, 84, 120}, {6, 34, 66}, 1, 1.6f);
        Set(ahead, {70, 190, 220}, {12, 74, 120}, 1, 1.7f);
        fog.Line({-80, 0}, {105, 0}, 170 * Ease(t, 0, 30) * (1 - Ease(t, kRelease, kRelease + 14)), 14);
        for (s32 i = 0; i < 11; ++i) // sammeln: rund um Abe
        {
            const float up = Ease(t, 5.0f * i, 5.0f * i + 18) * (1 - Ease(t, kRelease - 2 + i % 4, kRelease + 9 + i % 4));
            if (up <= 0)
            {
                continue;
            }
            Rnd g(21, i);
            const float side = i % 2 ? -1.0f : 1.0f;
            const float x = 8 + side * (16 + 7.2f * i), sway = 10 * std::sin(mO * 0.3f + i * 1.3f) * up;
            const Vec p{x + sway, 3 - g.Range(40, 92) * up};
            Light& l = i % 3 == 0 ? behind : ahead;
            float a = Arm(l, {x, 3}, p, 1.05f, 235, -sway * 0.6f);
            a = -kPi / 2 + (a + kPi / 2) * Ease(up, 0.3f, 0.8f);
            if (up > 0.2f)
            {
                Hand(l, p, a + 0.25f * std::sin(mO * 0.4f + i), 1.15f, 235, 0.25f + 0.25f * std::sin(mO * 0.5f + i), side);
            }
        }
        for (s32 i = 0; i < 12; ++i) // los: eine Welle laeuft am Boden zum Opfer
        {
            const float t0 = kRelease + 3 + i * 1.35f, k = i / 11.0f;
            const float up = Ease(t, t0, t0 + 3) * (1 - Ease(t, t0 + 4, t0 + 9));
            if (up > 0)
            {
                const float x = 40 * mQ + (mV.x - 60 * mQ) * k, floor = 3 + mV.y * k;
                const Vec p{x + 12 * mQ * Ease(t, t0, t0 + 9), floor - (30 + 9 * (i % 3)) * up};
                const float a = Arm(ahead, {x - 6 * mQ, floor}, p, 1, 230, -4 * mQ);
                Hand(ahead, p, a + 0.5f * mQ, 1.05f, 240, 0.35f * Ease(t, t0 + 2, t0 + 8), mQ);
            }
        }
        const float fade = 1 - Ease(t, kHit + 12, kHit + 32); // Zugriff: zwei grosse Haende
        const float rise = Ease(t, kRelease + 16, kRelease + 24), shut = Ease(t, kRelease + 23, kHit);
        for (const float side : {-1.0f, 1.0f})
        {
            if (rise * fade > 0)
            {
                Light& l = side < 0 ? ahead : behind;
                const Vec p{mMid.x + side * (60 - 18 * shut), mV.y + 6 - (72 - 8 * shut) * rise};
                Arm(l, {mMid.x + side * 66, mV.y + 6}, p, 2.6f, 235 * fade, side * 14);
                Hand(l, p, -kPi / 2 - side * (0.65f * shut - 0.12f), 2.8f, 225 * fade, 0.5f * shut, -side);
            }
        }
        const float v = Ease(t, kHit + 14, kHit + 24) * (1 - Ease(t, kEnd - 14, kEnd - 4)); // Handabdruck glueht nach
        if (v > 0)
        {
            Set(mFront[1], {150, 235, 255}, {30, 130, 190}, 1, 2.2f);
            Hand(mFront[1], {mMid.x, mMid.y - 2}, -kPi / 2 - 0.15f, 1.35f, v * (190 + 65 * std::sin(mO * 0.8f)), 0, 1);
        }
    }

    // -- 3: Urklang, die Spiralen der Felszeichnungen --
    static void Dancer(Light& l, Vec p, float a, float v, float o)
    {
        const float ca = std::cos(a), sa = std::sin(a);
        const auto P = [&](float x, float y) { return Vec{p.x + x * ca - y * sa, p.y + x * sa + y * ca}; };
        const float s = 3 * std::sin(o * 0.7f);
        l.Dot(P(0, -10), 2.4f, v);
        l.Path({P(1, -12), P(4, -15), P(7, -13)}, v);
        l.Line(P(0, -8), P(0, 0), v, 2);
        l.Path({P(-6, -9 - s), P(0, -6), P(6, -9 + s)}, v);
        l.Path({P(-4 - s * 0.4f, 7), P(0, 0), P(4 + s * 0.4f, 7)}, v);
    }

    void Echo()
    {
        const float t = mS.t;
        Light &back = mBack[0], &front = mFront[0];
        Set(back, {200, 104, 26}, {92, 34, 4}, 1, 1.7f);
        Set(front, {255, 190, 90}, {150, 60, 8}, 1, 1.8f);
        const Vec c{8, -66};
        const float on = 1 - Ease(t, kRelease + 2, kRelease + 12);
        const float beat = std::max(0.0f, 1 - std::fmod(mO, 10.0f) / 6);
        for (s32 n = 0; on > 0 && n < 6; ++n)
        {
            const float v = Ease(t, 9.0f * n, 9.0f * n + 10) * on;
            if (v > 0)
            {
                const float r = 26 + 15 * n + 4 * beat * (1 - n / 8.0f);
                const float a = (n % 2 ? -1.0f : 1.0f) * mO * (0.05f - 0.004f * n) + n * 1.9f;
                back.Ring(c, r, 255 * v * (0.55f + 0.45f * std::max(0.0f, std::sin(mO * 0.63f - n * 0.9f))), n % 2 ? 3.0f : 2.0f, a, a + 5.1f * v, 0.9f, n + 40);
                for (s32 m = 0; m < 3 + n; ++m)
                {
                    const float b = a + 5.35f + m * 0.11f;
                    back.Dot({c.x + r * std::cos(b), c.y + r * std::sin(b)}, 1.3f, 220 * v);
                }
            }
        }
        const float dancers = Ease(t, 40, 54) * on;
        for (s32 m = 0; dancers > 0 && m < 8; ++m)
        {
            const float a = m * kPi / 4 + mO * 0.045f;
            const Vec p{c.x + 122 * std::cos(a), c.y + 122 * std::sin(a)};
            if (p.y < -4)
            {
                Dancer(back, p, a + kPi / 2, 255 * dancers, mO + m * 3);
            }
        }
        const float amp = on * Ease(t, 0, kRelease) * 15; // Staub tanzt als stehende Welle
        for (s32 n = 0; on > 0 && n < 64; ++n)
        {
            front.Dot({-113 + n * 3.9f, -2 - amp * std::fabs(std::sin(n * 0.29f)) * std::fabs(std::sin(mO * 0.85f)) * (1 - std::fabs(n - 32.0f) / 40)}, 0.6f, 180 * on * Ease(t, 0, 10));
        }
        const float d = std::atan2(mHead.y - kMouth.y, mHead.x - kMouth.x);
        for (s32 n = 0; n < 9; ++n) // Schallboegen zum Opfer
        {
            const float k = (t - (kRelease + 2 + n * 2)) / 15;
            if (k >= 0 && k <= 1)
            {
                const Vec p = Mix(kMouth, mHead, k);
                const float r = 14 + 58 * std::pow(std::max(0.0f, std::sin(kPi * std::min(1.0f, k * 1.05f))), 0.8f);
                front.Ring({p.x - r * 0.75f * std::cos(d), p.y - r * 0.75f * std::sin(d)}, r, 255 * (1 - 0.3f * k), n % 3 == 0 ? 3.0f : 2.0f, d - 0.85f, d + 0.85f, 0.6f, n);
            }
        }
        for (s32 n = 0; n < 5; ++n) // Kreise ziehen sich in seinen Kopf
        {
            const float k = (t - (kRelease + 18 + 3 * n)) / 9;
            if (k >= 0 && k <= 1)
            {
                front.Ring(mHead, 48 * (1 - k) + 3, 240, 2, mO * 0.3f, mO * 0.3f + 5.3f, 0.6f, n);
            }
        }
        for (s32 n = 0; n < 4; ++n) // danach hallt er selbst nach
        {
            const float k = (t - (kHit + 2 + 11 * n)) / 20;
            if (k >= 0 && k <= 1)
            {
                back.Ring(mHead, 8 + 68 * k, 255 * std::pow(1 - k, 0.8f), 2, n + mO * 0.06f, n + mO * 0.06f + 5.3f, 0.8f, n + 9);
            }
        }
    }

    // -- 4: Marionette --
    void Puppet()
    {
        const float t = mS.t;
        Light &wood = mFront[0], &thread = mFront[1];
        Set(wood, {235, 150, 255}, {110, 20, 130}, 1, 1.8f);
        Set(thread, {190, 110, 220}, {80, 14, 100}, 1, 1.2f);
        const float out = 1 - Ease(t, kEnd - 24, kEnd - 8);
        const bool caught = t > kHit;
        const float calm = 1 - Ease(t, kEnd - 30, kEnd - 14);
        if (caught && t < kEnd - 22)
        {
            mLook.jerkX = 3 * std::sin(mO * 0.9f);
            mLook.jerkY = -std::max(0.0f, 9 * std::sin(mO * 1.8f));
        }
        // Das Spielkreuz haengt erst ueber Abe und schwebt dann ueber das Opfer
        const Vec from{26, std::max(-180 - 5 * std::sin(mO * 0.25f), mTop + 16)}, to{mV.x, std::max(mV.y - 198, mTop + 16)};
        const float peak = std::max(std::min(from.y, to.y) - 70, mTop);
        Vec c = Bezier(from, {from.x + 90 * mQ, peak}, {to.x - 120 * mQ, peak}, to, Ease(t, kRelease + 1, kRelease + 20));
        const float swing = caught ? 0.9f : 0.25f;
        const float tilt = 0.22f * std::sin(mO * swing) * calm;
        if (caught)
        {
            c = {c.x + 10 * std::sin(mO * 0.9f) * calm, c.y + 5 * std::sin(mO * 1.8f) * calm};
        }
        const auto P = [&](float x, float y) { return Vec{c.x + x * std::cos(tilt) - y * std::sin(tilt), c.y + x * std::sin(tilt) + y * std::cos(tilt)}; };
        const Vec ends[5] = {P(-44, 3), P(-27, -5), P(0, 0), P(27, 5), P(44, -3)};

        for (s32 n = 0; out > 0 && n < 5; ++n) // Faeden steigen aus Abes Fingern
        {
            const float k = Ease(t, 5.0f * n, 5.0f * n + 21);
            if (k <= 0)
            {
                continue;
            }
            const Vec f{kHand.x + 3 * n - 6, kHand.y - std::fabs(n - 2.0f) + 2 * std::sin(mO * 0.6f + n)};
            const Vec q = ends[n];
            const float sag = 26 * Ease(t, kRelease, kRelease + 18) + 6 * std::sin(mO * 0.3f + n);
            const Vec c1{f.x + 14 * std::sin(mO * 0.2f + n * 2) * (1 - k * 0.5f), f.y - 50}, c2{f.x + (q.x - f.x) * 0.7f, q.y + sag};
            Vec last = f;
            for (s32 m = 1; m <= 24; ++m)
            {
                const Vec p = Bezier(f, c1, c2, q, k * m / 24);
                thread.Line(last, p, 185 * out);
                last = p;
            }
            const float pearl = std::fmod(mO * 0.06f + n * 0.2f, 1.0f);
            if (pearl < k)
            {
                wood.Dot(Bezier(f, c1, c2, q, pearl), 1.6f, 255 * out);
            }
        }
        const float weave = Ease(t, 24, 54) * out;
        if (weave > 0)
        {
            const auto beam = [&](Vec a, Vec b, float w) {
                const Vec m = Mix(a, b, 0.5f);
                wood.Line(Mix(m, a, weave), Mix(m, b, weave), 235 * weave, w);
            };
            beam(P(-46, 3), P(46, -3), 5);
            beam(P(-28, -6), P(28, 6), 4);
            beam(P(0, -13), P(0, 13), 5);
            const float drop = Ease(t, kRelease + 14, kHit), taut = Ease(t, kHit - 4, kHit);
            constexpr Vec kLimbs[5] = {{-20, -68}, {-28, -44}, {-6, -36}, {10, -58}, {21, -26}}; // Kopf, Haende, Huefte ... bei Blick nach links
            for (s32 n = 0; n < 5; ++n)
            {
                const Vec e = ends[n];
                wood.Dot(e, 3 * weave, 255 * weave);
                const Vec& limb = kLimbs[mVd < 0 ? n : 4 - n]; // Faeden nicht ueberkreuzen
                const Vec hook{mV.x - mVd * limb.x + mLook.jerkX * mS.abe.dir / mS.abe.scale, mV.y + limb.y + mLook.jerkY / mS.abe.scale};
                const Vec loose{e.x + 9 * std::sin(mO * 0.32f + n * 1.4f), e.y + 34 + 5 * (n % 2)};
                const Vec q = Mix(loose, hook, drop);
                const float bow = 16 * (1 - taut) * std::sin(mO * 0.45f + n);
                Vec last = e;
                for (s32 m = 1; m <= 14; ++m)
                {
                    const Vec p = Bezier(e, {e.x + bow, e.y + (q.y - e.y) * 0.3f}, {q.x - bow, e.y + (q.y - e.y) * 0.7f}, q, m / 14.0f);
                    thread.Line(last, p, 215 * weave);
                    last = p;
                }
                wood.Dot(q, 1.6f + 1.6f * drop, 255 * weave);
                const float snap = Ease(t, kHit - 2, kHit) * (1 - Ease(t, kHit, kHit + 10)); // Einrasten
                for (s32 m = 0; snap > 0 && m < 4; ++m)
                {
                    const float a = m * kPi / 2 + 0.4f;
                    wood.Line({hook.x + 5 * std::cos(a), hook.y + 5 * std::sin(a)}, {hook.x + 13 * std::cos(a), hook.y + 13 * std::sin(a)}, 255 * snap);
                }
            }
        }
    }

    // -- 5: Shrykulls Zorn --
    static void Bolt(Light& l, Vec p, Vec q, Rnd& g, float v, float w, float jag, bool fork)
    {
        constexpr s32 kPoints = 33;
        Vec pt[kPoints];
        pt[0] = p;
        pt[kPoints - 1] = q;
        const float len = std::hypot(q.x - p.x, q.y - p.y);
        float off = len * jag;
        for (s32 step = kPoints - 1; step > 1; step /= 2)
        {
            for (s32 i = 0; i + step < kPoints; i += step)
            {
                const Vec a = pt[i], b = pt[i + step];
                const float n = std::max(1.0f, std::hypot(b.x - a.x, b.y - a.y)), o = g.Range(-off, off);
                pt[i + step / 2] = {(a.x + b.x) / 2 - (b.y - a.y) / n * o, (a.y + b.y) / 2 + (b.x - a.x) / n * o};
            }
            off *= 0.52f;
        }
        l.Path(pt, kPoints, v, w);
        for (const s32 m : {7, 13, 21})
        {
            if (fork)
            {
                const float d = std::atan2(q.y - p.y, q.x - p.x) + g.Range(-1, 1);
                Bolt(l, pt[m], {pt[m].x + len * 0.2f * std::cos(d), pt[m].y + len * 0.2f * std::sin(d)}, g, v * 0.6f, 1, 0.2f, false);
            }
        }
    }

    void Shrykull(const Ghost* ghost)
    {
        const float t = mS.t;
        Light &haze = mBack[0], &back = mBack[1], &front = mFront[0];
        Set(haze, {80, 220, 98}, {0, 0, 0}, 0, 0);
        Set(back, {130, 255, 140}, {20, 110, 36}, 1, 1.8f);
        Set(front, {225, 255, 215}, {50, 170, 60}, 1, 2.0f);
        mLook.dark = 0.6f * Ease(t, 0, kRelease - 14) * (1 - Ease(t, kHit + 14, kHit + 40)) * mS.fade;
        mLook.flash = (t == kRelease + 14 ? 0.3f : (t == kHit ? 0.35f : (t == kHit + 1 ? 0.18f : 0.0f))) * mS.fade;

        // Der Geist: flimmernde Zeilen, unten ausgeblendet
        const float rise = Ease(t, 14, kRelease - 6) * (1 - Ease(t, kHit - 4, kHit + 14));
        if (ghost && rise > 0)
        {
            const Frame& f = haze.Where();
            const float zoom = 1.75f * f.scale;
            const Vec foot = f.ToScreen({-6, -22 - 14 * rise});
            const s32 w = static_cast<s32>(ghost->w * zoom), h = static_cast<s32>(ghost->h * zoom);
            const s32 left = static_cast<s32>(f.dir > 0 ? foot.x + ghost->x * zoom : foot.x - ghost->x * zoom - w);
            const s32 top = static_cast<s32>(foot.y / 2 + ghost->y * zoom);
            const float bright = 1.38f * rise * (0.86f + 0.14f * std::sin(mO * 2.3f));
            for (s32 y = 0; y < h; ++y)
            {
                const s32 row = top + y;
                const float cut = std::min(1.0f, std::max(0.0f, (f.foot.y - 6 * f.scale - 2 * row) / (70 * f.scale))) * (row % 2 ? 1.0f : 0.72f) * bright;
                const u8* src = &ghost->light[static_cast<size_t>(std::min(ghost->h - 1, static_cast<s32>(y / zoom))) * ghost->w];
                for (s32 x = 0; cut > 0 && x < w; ++x)
                {
                    const u8 v = src[std::min(ghost->w - 1, static_cast<s32>((f.dir > 0 ? x : w - 1 - x) / zoom))];
                    if (v)
                    {
                        haze.Plot(left + x, row, v * cut);
                    }
                }
            }
        }

        const s32 s = static_cast<s32>(mO * 0.7f);
        const float on = Ease(t, 0, 14) * (1 - Ease(t, kRelease + 12, kRelease + 18));
        const float charge = Ease(t, 0, kRelease);
        Rnd g(51, s);
        if (on > 0)
        {
            front.Dot(kHand, (2 + 6 * charge) * on * (0.85f + 0.15f * std::sin(mO * 2)), 235 * on);
            for (s32 n = 0; n < 1 + static_cast<s32>(4 * charge); ++n)
            {
                const float a = g.Range(0, 6.28f), l = g.Range(14, 34) * (0.5f + 0.5f * charge);
                Bolt(front, kHand, {kHand.x + l * std::cos(a), kHand.y + l * std::sin(a)}, g, 230 * on, 1, 0.22f, false);
            }
            for (s32 n = 0; t > 18 && n < 3; ++n) // Kriechstroeme am Boden
            {
                const float x = g.Range(-98, 102), dx = g.Range(-45, 45), dy = g.Range(0, 9);
                if (g.Range(0, 1) < 0.6f)
                {
                    Bolt(back, {x, 0}, {x + dx, -dy}, g, 210 * on, 1, 0.2f, false);
                }
            }
            if (g.Range(0, 1) < 0.55f * Ease(t, 30, kRelease))
            {
                Bolt(back, {g.Range(-20, 40), std::max(-179.0f, mTop)}, kHand, g, 220 * on, 1, 0.16f, true);
            }
        }
        if (t >= kRelease + 14 && t < kHit + 6) // Entladung in das Opfer
        {
            const s32 k = static_cast<s32>(t - kRelease - 14) / 2;
            Rnd b(55, k);
            const Vec p{4, std::max(-178.0f, mTop)};
            const float strong = k % 3 != 2 ? 255.0f : 120.0f;
            Bolt(front, p, mHead, b, strong, k % 3 == 0 ? 7.0f : 4.0f, 0.1f, true);
            Bolt(back, kHand, mMid, b, strong * 0.8f, 3, 0.13f, true);
            front.Dot(p, 5, strong);
            front.Dot(mHead, 7.0f + 4 * (k % 2), strong);
        }
        const float v = Ease(t, kHit, kHit + 3) * (1 - Ease(t, kEnd - 26, kEnd - 6)); // Nachbrennen
        Rnd b(57, s);
        for (s32 n = 0; v > 0 && n < 3; ++n)
        {
            const Vec a{mMid.x + b.Range(-32, 32), mMid.y + b.Range(-30, 36)};
            const Vec e{a.x + b.Range(-34, 34), a.y + b.Range(-26, 26)};
            if (b.Range(0, 1) < 0.75f)
            {
                Bolt(front, a, e, b, 220 * v, 1, 0.25f, false);
            }
        }
    }

    State mS;
    Look mLook;
    float mO = 0, mVd = -1, mQ = 1, mTop = -380;
    Vec mV, mHead, mMid;
};

// Verlauf eines Chants aus dem, was die Simulation gerade zeigt. Ein Aufruf je Spieltakt.
struct Timeline
{
    enum class Phase : u8
    {
        Off,
        Gather,
        Flight,
        After
    };
    enum class Seen : u8
    {
        Nothing,  // Abe chantet nicht, oder steuert gerade das Opfer
        Chanting, // ohne Opfer in der Naehe
        Charging, // die Funken des Originals kreisen
        Flying    // unterwegs zum Opfer
    };

    Phase phase = Phase::Off;
    float t = 0, osc = 0, fade = 0;

    bool Visible() const
    {
        return phase != Phase::Off;
    }

    // possessed: das Opfer ist in diesem Takt schon uebernommen
    void Step(Seen seen, bool possessed)
    {
        osc += 0.5f;
        const bool chanting = seen == Seen::Chanting || seen == Seen::Charging;
        if (seen == Seen::Flying && phase != Phase::Flight)
        {
            phase = Phase::Flight;
            t = kRelease;
            fade = 1;
            return;
        }
        switch (phase)
        {
            case Phase::Off:
                if (chanting)
                {
                    phase = Phase::Gather;
                    t = osc = 0;
                    fade = 1;
                }
                break;

            case Phase::Gather:
                if (!chanting)
                {
                    FadeOut();
                    break;
                }
                fade = std::min(1.0f, fade + 0.1f);
                if (seen == Seen::Charging)
                {
                    t = std::min(kRelease, t + 1);
                }
                else
                {
                    t = t < kAmbient ? t + 1 : std::max(kAmbient, t - 2); // Opfer weg: wieder abebben
                }
                break;

            case Phase::Flight:
                if (possessed)
                {
                    phase = Phase::After;
                    t = kHit;
                }
                else if (seen == Seen::Flying)
                {
                    t = std::min(kHit - 1, t + 1);
                }
                else
                {
                    FadeOut();
                }
                break;

            case Phase::After:
                t += 1;
                if (chanting || t >= kEnd)
                {
                    phase = Phase::Off;
                }
                break;
        }
    }

private:
    void FadeOut()
    {
        fade -= 1 / 14.0f;
        if (fade <= 0)
        {
            phase = Phase::Off;
        }
    }
};

} // namespace Chant
} // namespace Netplay
