#pragma once

#include "ChantHelfer.hpp"

// COOP: Bilder der Faehigkeiten (AliveLibAO/CoopAbility.hpp, AbilityMark), gezeichnet mit dem Licht der Chant-Effekte.
// Engine-frei, nur Anzeige. Die Buehne liegt auf dem ganzen Bild: Koordinaten sind Bildschirmpunkte (640x480).
namespace Netplay {
namespace Chant {

struct AbilityShape
{
    s32 mark = 0; // AbilityMark
    Vec p, q;     // Fusspunkt und zweiter Punkt
    float age = 0, left = 0;
    float dir = 1, s = 1;
};

inline void AbilityBegin(Stage& f, float osc)
{
    State s;
    s.osc = osc;
    s.fade = 1;
    s.abe.foot = {0, 0};
    s.abe.scale = 1;
    s.abe.dir = 1;
    f.Begin(s);
}

inline void AbilityStar(Light& l, Vec p, float r, float v = 255)
{
    l.Line({p.x - r, p.y}, {p.x + r, p.y}, v, 1);
    l.Line({p.x, p.y - r}, {p.x, p.y + r}, v, 1);
    l.Dot(p, r * 0.35f, v);
}

inline void DrawAbility(Stage& f, const AbilityShape& a)
{
    // Reihenfolge wie enum class AbilityMark
    enum
    {
        Bat, Frog, Sprint, Ghost, Soul, Snowman, Gift, Nose, Danger, Shock, Bridge, Arm, Fin, Shot, Stars, Voice, Wave, Code, Plate, Blade, Rope, Ball, Flash, Blind, Life,
        Moon, Beam, Swap, Puddle, Rocket
    };
    const float s = a.s, o = f.o, d = a.dir, t = a.age;
    const float fade = std::min(1.0f, a.left / 10.0f);   // weich ausblenden
    const float grow = std::min(1.0f, (t + 1) / 6.0f);
    const auto at = [&](float x, float y) { return Vec{a.p.x + d * x * s, a.p.y + y * s}; };
    const Tf P{a.p, s, 0, d};
    switch (a.mark)
    {
        case Bat:
        {
            const float w = std::sin(o * 0.9f);
            Light& l = f.L(Hue::Lila, 6);
            const Tf B{at(0, -44 + 3 * w), s * 1.2f, 0, d};
            for (const float side : {-1.0f, 1.0f})
            {
                Fill(l, B, {{side * 3, -4}, {side * 17, -13 - 12 * w}, {side * 34, -5 - 18 * w}, {side * 26, 1 - 8 * w}, {side * 19, 1 - 5 * w}, {side * 13, 5 - 3 * w}, {side * 7, 3}, {side * 3, 7}}, 120, 255);
            }
            Fill(f.L(Hue::Dunkel, 5), B, Oval(0, 0, 6, 9), 255);
            Fill(l, B, {{-5, -6}, {-4, -14}, {-1, -8}, {1, -8}, {4, -14}, {5, -6}}, 230);
            Light& eyes = f.L(Hue::Rot, 5);
            eyes.Dot(B(1, -3), 1.6f * s, 255);
            eyes.Dot(B(4, -3), 1.6f * s, 255);
            break;
        }
        case Frog:
        {
            const float hop = std::fabs(std::sin(o * 0.11f)), y = -10 * hop * hop;
            const Tf B{at(0, y - 9), s * 1.25f, 0, d};
            Light& l = f.L(Hue::Moos, 5);
            Light& hell = f.L(Hue::Gruen, 6);
            Fill(l, B, {{-15, 8}, {-17, 0}, {-9, -8}, {2, -11}, {13, -7}, {16, 0}, {12, 7}}, 255, 230, &hell);
            for (const float x : {-14.0f, 9.0f})
            {
                Line(hell, Map(B, {{x, 6}, {x - 5, 1 - 6 * hop}, {x + 2, 10}, {x + 8, 10}}), 220, 1.6f);
            }
            Fill(hell, B, Oval(8, -12, 4, 4, 12), 255);
            f.L(Hue::Weiss, 4).Dot(B(9, -12), 1.5f * s, 255);
            Line(l, Map(B, {{5, -2}, {11, -1}, {15, -3}}), 60, 1);
            if (t < 14)
            {
                Ring(hell, at(0, -30), (10 + 5 * t) * s, (10 + 5 * t) * s, 255 * (1 - t / 14), 2);
            }
            if (a.left < 40) // gleich ist er wieder ein Slig
            {
                AbilityStar(hell, at(0, -36), (3 + 3 * std::fabs(std::sin(o * 0.4f))) * s);
            }
            break;
        }
        case Sprint:
        {
            Light& l = f.L(Hue::Blau, 7);
            for (s32 i = 0; i < 7; ++i)
            {
                Rnd q(i, static_cast<s32>(o / 3));
                const float y = q.Range(-70, -4) * s, x0 = q.Range(8, 30) * s, len = q.Range(20, 70) * s;
                l.Line({a.p.x - d * x0, a.p.y + y}, {a.p.x - d * (x0 + len), a.p.y + y}, 170 * fade, 1);
            }
            f.L(Hue::Gelb, 5).Dot(at(17, -63), 1.8f * s, 220 * fade);
            break;
        }
        case Ghost:
        {
            Light& l = f.L(Hue::Tuerkis, 9);
            for (s32 i = 0; i < 3; ++i)
            {
                const float r = 1 + 0.16f * i + 0.05f * std::sin(o * 0.3f + i);
                Closed(l, Map(P, Oval(0, -42, 20 * r, 46 * r, 28)), (150 - 40 * i) * fade, 1);
            }
            Spray(l, at(0, -20), std::fmod(o, 20.0f), 8, static_cast<s32>(o / 20), a.p.y, 1, 2.5f, -PI, 0, 20, -0.02f, 1.4f * s, 200 * fade);
            break;
        }
        case Soul:
        {
            Light& l = f.L(Hue::Tuerkis, 9);
            const float rise = Ease(t, 0, 30);
            const Vec p = at(0, -40 * rise);
            Closed(l, Map({p, s, 0, d}, {{-9, 0}, {-12, -18}, {-8, -34}, {0, -40}, {8, -34}, {12, -18}, {9, 0}, {3, -5}, {-3, -5}}), 220 * fade, 1.5f);
            l.Dot({p.x - 4 * s, p.y - 26 * s}, 2 * s, 255 * fade);
            l.Dot({p.x + 4 * s, p.y - 26 * s}, 2 * s, 255 * fade);
            Shape thread;
            for (s32 i = 0; i <= 16; ++i)
            {
                const float u = i / 16.0f;
                thread.push_back({p.x + (a.q.x - p.x) * u, p.y - 20 * s + (a.q.y - 50 * s - p.y + 20 * s) * u + 6 * std::sin(u * 9 + o * 0.3f)});
            }
            Line(l, thread, 170 * fade, 1);
            break;
        }
        case Snowman:
        {
            Light& l = f.L(Hue::Grau, 3, true, 0.5f);
            const float squash = grow;
            l.Over(true);
            for (const Vec& b : {Vec{0, -17}, Vec{0, -42}, Vec{0, -61}})
            {
                const float r = b.y > -20 ? 19.0f : (b.y > -50 ? 14.0f : 10.0f);
                const Shape ball = Map(P, Oval(b.x, b.y * squash, r, r, 24));
                Poly(l, ball, 190);
                Closed(l, ball, 255, 1);
            }
            for (const Vec& b : {Vec{3, -64}, Vec{8, -64}, Vec{4, -45}, Vec{4, -37}})
            {
                l.Dot(at(b.x, b.y * squash), 1.6f * s, 0);
            }
            l.Over(false);
            Fill(f.L(Hue::Orange, 5), P, {{7, -61 * squash}, {21, -58 * squash}, {7, -57 * squash}}, 255);
            Light& wood = f.L(Hue::Braun, 3, true, 0.4f);
            Line(wood, Map(P, {{-12, -44 * squash}, {-27, -55 * squash}, {-32, -52 * squash}}), 255, 1.6f);
            Line(wood, Map(P, {{12, -44 * squash}, {28, -52 * squash}, {31, -58 * squash}}), 255, 1.6f);
            Fill(wood, P, {{-10, -69 * squash}, {10, -69 * squash}, {7, -71 * squash}, {6, -82 * squash}, {-6, -82 * squash}, {-7, -71 * squash}}, 130);
            if (t < 12)
            {
                Spray(l, at(0, -30), t, 16, 5, a.p.y, 1, 4, -PI, 0, 12, 0.2f, 2 * s, 230);
            }
            break;
        }
        case Gift:
        {
            const bool open = a.q.x > 0.5f;
            const float hop = open ? 0 : std::max(0.0f, std::sin(o * 0.12f)) * 2;
            const Tf B{at(0, -hop), s, 0, 1};
            Light& box = f.L(Hue::Rot, 5);
            Fill(box, B, {{-11, 0}, {-11, -16}, {11, -16}, {11, 0}}, 170, 255);
            Light& bow = f.L(Hue::Gold, 5);
            Line(bow, Map(B, {{0, 0}, {0, -16}}), 255, 2.5f);
            if (open)
            {
                Line(bow, Map(B, {{-11, -16}, {-17, -26}}), 255, 2);
                Spray(f.L(Hue::Gelb, 6), at(0, -16), std::fmod(o, 26.0f), 9, static_cast<s32>(o / 26), a.p.y, 1.5f, 4, -PI * 0.8f, -PI * 0.2f, 26, 0.12f, 1.6f * s, 230 * fade);
            }
            else
            {
                Closed(bow, Map(B, Oval(-5, -20, 5, 3.5f, 10)), 255, 1.5f);
                Closed(bow, Map(B, Oval(5, -20, 5, 3.5f, 10)), 255, 1.5f);
            }
            break;
        }
        case Nose:
        {
            const Vec nose = at(20, -62);
            const float r = 1 + 0.12f * std::sin(o * 0.25f);
            Light& l = f.L(Hue::Rot, 12);
            l.Dot(nose, 5 * s * r, 255 * fade);
            Poly(f.B(Hue::Blut, 12), {nose, {nose.x + d * 230 * s, nose.y - 62 * s}, {nose.x + d * 250 * s, nose.y + 60 * s}}, 70 * fade);
            for (s32 i = 0; i < 3; ++i)
            {
                const float w = std::fmod(o * 1.5f + i * 22, 66.0f);
                Ring(l, nose, (8 + w) * s, (8 + w) * s, 110 * fade * (1 - w / 66), 1);
            }
            break;
        }
        case Danger:
        {
            Light& l = f.L(Hue::Rot, 8);
            const float v = (150 + 105 * std::sin(o * 0.3f)) * fade;
            const Tf B{{a.p.x, a.p.y - 34 * s}, s, 0, 1};
            Closed(l, Map(B, {{0, -15}, {15, 11}, {-15, 11}}), v, 2);
            Line(l, Map(B, {{0, -6}, {0, 3}}), v, 2.4f);
            l.Dot(B(0, 7), 1.8f * s, v);
            break;
        }
        case Shock:
        {
            const float total = t + a.left, u = t / std::max(1.0f, total);
            Light& l = f.L(Hue::Weiss, 7);
            Ring(l, a.p, (20 + 260 * u) * s, (5 + 26 * u) * s, 220 * (1 - u), 2);
            Spray(l, a.p, t, 18, 3, a.p.y, 2, 6, -PI * 0.95f, -PI * 0.05f, total, 0.3f, 1.8f * s, 230);
            break;
        }
        case Bridge:
        {
            const float w = a.q.x - a.p.x, built = Ease(t, 0, 10);
            const float melt = Ease(a.left, 0, 45); // 1 fest, 0 geschmolzen
            Light& ice = f.L(Hue::Blau, 7);
            Light& edge = f.L(Hue::Weiss, 5);
            Shape body = {{a.p.x - 6, a.p.y}, {a.p.x + w * built + 6, a.p.y}};
            const s32 n = std::min(28, std::max(3, static_cast<s32>(w * built / 18)));
            for (s32 i = n; i >= 0; --i)
            {
                const float hang = (i % 2 ? 7 : 11 + 13 * Rnd(i, 7).Range(0, 1)) * s * (0.4f + 0.6f * melt);
                body.push_back({a.p.x + w * built * i / n, a.p.y + hang});
            }
            Poly(ice, body, 120 * (0.35f + 0.65f * melt));
            Closed(ice, body, 200 * (0.4f + 0.6f * melt), 1);
            edge.Line({a.p.x - 6, a.p.y}, {a.p.x + w * built + 6, a.p.y}, a.left < 45 ? 150 + 100 * std::sin(o * 0.8f) : 255, 1.8f);
            for (s32 i = 0; i < 4; ++i)
            {
                Rnd q(i, static_cast<s32>(o / 9));
                AbilityStar(edge, {a.p.x + w * built * q.Range(0, 1), a.p.y + q.Range(1, 6)}, 4 * s * std::fabs(std::sin(o / 9 * PI)), 220);
            }
            if (melt < 1)
            {
                Spray(ice, {a.p.x + w * 0.5f, a.p.y + 14}, std::fmod(o, 16.0f), 6, static_cast<s32>(o / 16), 1000, 0, 1, 0, PI, 16, 0.25f, 1.6f, 200);
            }
            break;
        }
        case Arm:
        {
            const float total = t + a.left, reach = std::sin(PI * std::min(1.0f, (t + 2) / total));
            const Vec from = at(16, -46), to = {from.x + (a.q.x - from.x) * reach, from.y + (a.q.y - from.y) * reach};
            Shape arm;
            for (s32 i = 0; i <= 22; ++i)
            {
                const float u = i / 22.0f;
                arm.push_back({from.x + (to.x - from.x) * u, from.y + (to.y - from.y) * u + 9 * s * std::sin(u * 8 - o * 0.5f) * (1 - u * 0.4f)});
            }
            Light& l = f.L(Hue::Lila, 7);
            for (size_t i = 0; i + 1 < arm.size(); ++i)
            {
                l.Line(arm[i], arm[i + 1], 230, (7 - 4.5f * i / 22) * s);
            }
            for (size_t i = 2; i < arm.size(); i += 3)
            {
                f.L(Hue::Pink, 4).Dot({arm[i].x, arm[i].y + 2 * s}, 1.6f * s, 255);
            }
            break;
        }
        case Fin:
        {
            const float bob = 2 * std::sin(o * 0.3f);
            Fill(f.L(Hue::See, 5), P, {{-15, 0}, {-3, -21 - bob}, {8, -25 - bob}, {5, -11}, {12, 0}}, 230, 255, &f.L(Hue::Tuerkis, 6));
            Light& l = f.L(Hue::Tuerkis, 6);
            for (s32 i = 0; i < 3; ++i)
            {
                const float w = std::fmod(o * 0.8f + i * 9, 27.0f);
                Ring(l, a.p, (12 + 1.6f * w) * s, (2 + 0.25f * w) * s, 200 * (1 - w / 27), 1);
            }
            break;
        }
        case Shot:
        {
            const float u = std::min(1.0f, (t + 1) / std::max(1.0f, t + a.left));
            const Vec p = Bezier(at(20, -54), at(50, -110), {a.q.x - d * 30 * s, a.q.y - 110 * s}, {a.q.x, a.q.y - 40 * s}, u);
            Light& l = f.L(Hue::Gruen, 8);
            Closed(l, Map({p, s, o * 0.6f, 1}, {{-4, 7}, {-4, -1}, {-1.5f, -4}, {-1.5f, -9}, {1.5f, -9}, {1.5f, -4}, {4, -1}, {4, 7}}), 255, 1.6f);
            l.Dot(p, 3 * s, 255);
            break;
        }
        case Stars:
        {
            Light& l = f.L(Hue::Gelb, 6);
            for (s32 i = 0; i < 4; ++i)
            {
                const float w = o * 0.22f + i * PI / 2;
                AbilityStar(l, {a.p.x + 20 * s * std::cos(w), a.p.y - 78 * s + 5 * s * std::sin(w)}, (4 + 1.5f * std::sin(w)) * s, 235 * fade);
            }
            break;
        }
        case Voice:
        {
            Light& l = f.L(Hue::Gruen, 7);
            for (s32 i = 0; i < 4; ++i)
            {
                const float r = (12 + 7 * t - 26 * i) * s;
                if (r > 8)
                {
                    Ring(l, at(16, -64), r, r, 230 * fade * std::max(0.0f, 1 - r / 260), 2, d > 0 ? -0.6f : PI - 0.6f, d > 0 ? 0.6f : PI + 0.6f);
                }
            }
            break;
        }
        case Wave:
        {
            const float u = t / std::max(1.0f, t + a.left), x = 24 + 330 * u, h = 58 * std::sin(PI * std::min(1.0f, u + 0.15f));
            Light& l = f.L(Hue::Blau, 9);
            Light& foam = f.L(Hue::Weiss, 5);
            const Shape crest = {{x - 90, 0}, {x - 50, -h * 0.3f}, {x - 16, -h * 0.85f}, {x + 6, -h}, {x + 24, -h * 0.86f}, {x + 28, -h * 0.62f}, {x + 14, -h * 0.72f}, {x + 8, -h * 0.4f}, {x + 18, 0}};
            Fill(l, P, crest, 130, 210);
            Line(foam, Map(P, {crest[2], crest[3], crest[4], crest[5], crest[6]}), 240, 2);
            Spray(foam, at(x + 10, -h), std::fmod(o, 12.0f), 10, static_cast<s32>(o / 12), a.p.y, 1, 4, -PI, 0, 12, 0.3f, 1.6f * s, 220 * (1 - u));
            break;
        }
        case Code:
        {
            Light& l = f.L(Hue::Gruen, 6);
            const Vec p = at(26, -78);
            Rect(f.B(Hue::Moos, 5), p.x - 20 * s, p.y - 16 * s, 40 * s, 30 * s, 90 * fade * grow);
            Closed(l, {{p.x - 20 * s, p.y - 16 * s}, {p.x + 20 * s, p.y - 16 * s}, {p.x + 20 * s, p.y + 14 * s}, {p.x - 20 * s, p.y + 14 * s}}, 230 * fade * grow, 1.4f);
            for (s32 i = 0; i < 4; ++i)
            {
                const float w = Rnd(i, static_cast<s32>(o / 5)).Range(8, 32) * s;
                l.Line({p.x - 16 * s, p.y + (-10 + 6.5f * i) * s}, {p.x - 16 * s + w, p.y + (-10 + 6.5f * i) * s}, 220 * fade * grow, 1.6f);
            }
            break;
        }
        case Plate:
        {
            Light& l = f.L(Hue::Blau, 7);
            const float r = 1 + 0.02f * t;
            Closed(l, Map(P, {{0, -86 * r}, {24 * r, -72}, {24 * r, -34}, {0, -4}, {-24 * r, -34}, {-24 * r, -72}}), 210 * fade, 1.6f);
            AbilityStar(l, at(12, -66), (3 + 6 * std::fabs(std::sin(o * 0.3f))) * s, 230 * fade);
            break;
        }
        case Blade:
        {
            const float u = t / std::max(1.0f, t + a.left);
            Light& l = f.L(Hue::Pink, 8);
            l.Line(at(-46, -78 + 30 * u), at(46, -14 - 30 * u), 255 * (1 - u), 3 * (1 - u) + 0.6f);
            Spray(l, at(0, -45), t, 14, 9, a.p.y, 2, 6, -PI, PI, 16, 0.1f, 1.6f * s, 230);
            break;
        }
        case Rope:
        {
            Light& l = f.L(Hue::Gelb, 5);
            const float len = (a.q.y - a.p.y) * Ease(t, 0, 14);
            const Vec hand = at(14, -30);
            Shape rope = {hand, {a.q.x, a.p.y - 4}};
            for (s32 i = 1; i <= 16; ++i)
            {
                const float u = i / 16.0f;
                rope.push_back({a.q.x + 3 * u * std::sin(o * 0.12f + u * 4), a.p.y + len * u});
            }
            Line(l, rope, 210 * fade, 3 * s);
            for (size_t i = 3; i < rope.size(); i += 2)
            {
                l.Line({rope[i].x - 4 * s, rope[i].y - 3}, {rope[i].x + 4 * s, rope[i].y + 1}, 255 * fade, 1);
            }
            break;
        }
        case Ball:
        {
            const float r = 15 * grow, x = 38, turn = (a.p.x * d) / (r * s);
            const Tf B{at(x, -r), s, turn, d};
            Light& l = f.L(Hue::Gold, 8);
            Poly(l, Map(B, Oval(0, 0, r, r, 28)), 105);
            Closed(l, Map(B, Oval(0, 0, r, r, 28)), 255, 1.6f);
            for (s32 i = 0; i < 5; ++i)
            {
                Rnd q(i, 77);
                Line(l, Map(B, {{q.Range(-9, 9), q.Range(-9, 9)}, {q.Range(-9, 9), q.Range(-9, 9)}}), 190, 1);
            }
            if (a.left < 45)
            {
                Ring(l, at(x, -r), (r + 4) * s, (r + 4) * s, 128 + 120 * std::sin(o * 0.6f), 1);
            }
            break;
        }
        case Flash:
        {
            const float u = t / std::max(1.0f, t + a.left);
            Light& l = f.L(Hue::Gelb, 12);
            const Vec c = at(14, -64);
            for (s32 i = 0; i < 18; ++i)
            {
                const float w = i * PI / 9 + 0.1f * u, r = (30 + 420 * u) * s;
                l.Line({c.x + r * 0.35f * std::cos(w), c.y + r * 0.35f * std::sin(w)}, {c.x + r * std::cos(w), c.y + r * std::sin(w)}, 240 * (1 - u), 2);
            }
            l.Dot(c, 14 * s * (1 - u), 255);
            f.look.flash = std::max(f.look.flash, 0.55f * (1 - Ease(t, 0, 9)));
            break;
        }
        case Blind:
        {
            Light& l = f.L(Hue::Gelb, 6);
            for (s32 i = 0; i < 3; ++i)
            {
                const float w = o * 0.2f + i * 2.1f;
                Ring(l, {a.p.x + 6 * s * std::cos(w), a.p.y + (-64 + 4 * std::sin(w)) * s}, 9 * s, 6 * s, 190 * fade, 1);
            }
            break;
        }
        case Life:
        {
            Light& l = f.L(Hue::Pink, 8);
            const float rise = 34 * Ease(t, 0, 40);
            const Tf B{at(0, -84 - rise), s * 2.6f, 0, 1};
            const char* rows[] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
            for (s32 y = 0; y < 6; ++y)
            {
                for (s32 x = 0; x < 7; ++x)
                {
                    if (rows[y][x] == '#')
                    {
                        const Vec p = B(x - 3.5f, y - 3.0f);
                        Rect(l, p.x, p.y, 2.2f * s, 2.2f * s, 240 * fade);
                    }
                }
            }
            break;
        }
        case Moon:
        {
            Light &l = f.L(Hue::Eis, 7), &w = f.L(Hue::Weiss, 4);
            for (s32 i = 0; i < 3; ++i) // Ringe sinken an ihm herab
            {
                const float u = std::fmod(o * 0.03f + i / 3.0f, 1.0f);
                Ring(l, at(0, -84 + 84 * u), 22 * s, 5 * s, 190 * fade * std::sin(PI * u), 1);
            }
            for (s32 i = 0; i < 5; ++i)
            {
                const float w0 = o * 0.07f + i * 1.257f;
                AbilityStar(w, {a.p.x + 30 * s * std::cos(w0), a.p.y + (-48 + 34 * std::sin(w0 * 1.3f)) * s}, (2 + 1.5f * std::sin(o * 0.3f + i)) * s, 210 * fade);
            }
            break;
        }
        case Beam:
        {
            const float k = std::min(1.0f, std::min(t, a.left) / 10.0f), oben = -196;
            Light &g = f.L(Hue::Gruen, 9), &grau = f.L(Hue::Grau, 5), &w = f.L(Hue::Weiss, 4);
            f.B(Hue::Gruen, 12).Poly({at(-14, oben), at(14, oben), at(38, 2), at(-38, 2)}, 100 * k);
            for (s32 i = 0; i < 5; ++i)
            {
                const float u = 1 - std::fmod(o * 0.04f + i / 5.0f, 1.0f);
                Ring(g, at(0, oben - oben * u), (14 + 24 * u) * s, (2 + 3 * u) * s, 200 * k * std::sin(PI * u), 1.5f);
            }
            const Tf U{at(3 * std::sin(o * 0.1f), oben - 8), s * (0.4f + 0.6f * k), 0, 1};
            Fill(g, U, Oval(0, -5, 12, 11, 12, PI, 2 * PI), 90 * k, 230 * k, &w);
            Fill(grau, U, Oval(0, 0, 31, 7), 200 * k, 240 * k, &w);
            for (s32 i = 0; i < 6; ++i)
            {
                g.Dot(U(-22 + 8.8f * i, 1), 2 * s, 255 * k * ((i + static_cast<s32>(o / 4)) % 2));
            }
            break;
        }
        case Swap:
        {
            const float u = t / std::max(1.0f, t + a.left);
            Light &l = f.L(Hue::Lila, 9), &w = f.L(Hue::Weiss, 4);
            for (s32 i = 0; i < 14; ++i)
            {
                const float w0 = i * 0.449f + o * 0.25f, r = 34 * (1 - 0.6f * u) * s;
                l.Dot({a.p.x + r * std::cos(w0), a.p.y - 88 * s * (i / 14.0f + 0.3f * u) - 4 * s}, 2.6f * s * (1 - 0.5f * u), 240 * (1 - u));
            }
            Ring(l, at(0, 0), (12 + 40 * u) * s, (3 + 9 * u) * s, 255 * (1 - u), 2);
            Stern(w, at(0, -46), 44 * s * (1 - u), 255 * (1 - u), 2 * u);
            break;
        }
        case Puddle:
        {
            Light &l = f.L(Hue::Schleim, 6), &g = f.L(Hue::Gelb, 4);
            Shape rand;
            for (s32 i = 0; i < 26; ++i)
            {
                const float w = 2 * PI * i / 26;
                rand.push_back(at((34 + 2.5f * std::sin(3 * w + o * 0.12f)) * grow * std::cos(w), 2 + (6 + std::sin(4 * w - o * 0.1f)) * std::sin(w)));
            }
            Poly(l, rand, 130 * fade);
            Closed(l, rand, 235 * fade, 1);
            for (s32 i = 0; i < 5; ++i)
            {
                const float u = std::fmod(o * 0.03f + i * 0.37f, 1.0f);
                Ring(g, at(-24 + 12.0f * i, 1 - 9 * u), (1 + 3 * u) * s, (1 + 3 * u) * s, 220 * fade * (1 - u), 1);
            }
            break;
        }
        case Rocket:
        {
            const float zuend = std::min(1.0f, t / 10);
            Light &l = f.L(Hue::Feuer, 10), &g = f.L(Hue::Gelb, 6);
            for (const float x : {-7.0f, 7.0f})
            {
                Flamme(l, g, at(x, -4), -(16 + (t > 12 ? 34 : 6)) * zuend * s, 6 * s, o * 1.6f + x, 250);
            }
            if (t < 16)
            {
                Ring(f.L(Hue::Grau, 9), at(0, 2), (10 + 4 * t) * s, (3 + t * 0.5f) * s, 200 * (1 - t / 16), 5 * s);
            }
            break;
        }
        default:
            break;
    }
}

// Roentgenblick: die neun Bildschirme um den Spieler als kleine Karte oben in der Mitte
struct RadarDot
{
    float cellX, cellY, x, y; // x, y: 0..1 im Bildschirm
    s32 kind;                 // wie AbilityRadarDot::kind
};

inline void DrawRadar(Stage& f, const std::vector<RadarDot>& dots)
{
    constexpr float w = 78, h = 50, left = 320 - 1.5f * w, top = 26;
    Light& frame = f.L(Hue::Tuerkis, 5);
    Rect(f.B(Hue::Tief, 0), left, top, 3 * w, 3 * h, 150);
    for (s32 i = 0; i <= 3; ++i)
    {
        frame.Line({left + i * w, top}, {left + i * w, top + 3 * h}, 120, 1);
        frame.Line({left, top + i * h}, {left + 3 * w, top + i * h}, 120, 1);
    }
    Closed(frame, {{left + w, top + h}, {left + 2 * w, top + h}, {left + 2 * w, top + 2 * h}, {left + w, top + 2 * h}}, 255, 1.6f);
    const float scan = std::fmod(f.o * 4, 3 * w);
    frame.Line({left + scan, top}, {left + scan, top + 3 * h}, 90, 1);
    for (const RadarDot& p : dots)
    {
        static constexpr Hue kHue[] = {Hue::Rot, Hue::Orange, Hue::Gelb, Hue::Gruen, Hue::Weiss};
        const Vec at = {left + (p.cellX + 1 + p.x) * w, top + (p.cellY + 1 + p.y) * h};
        f.L(kHue[p.kind % 5], 5).Dot(at, p.kind == 2 ? 2.4f : 3.2f, p.kind == 2 ? 140 + 110 * std::sin(f.o * 0.4f) : 255.0f);
    }
}

} // namespace Chant
} // namespace Netplay
