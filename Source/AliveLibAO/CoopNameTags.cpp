#include "stdafx_ao.h"
#include "CoopNameTags.hpp"
#include "../AliveLibCommon/Sys_common.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#ifdef _MSC_VER
    #pragma warning(push, 0)
    #pragma warning(disable : 4505) // ungenutzte statische Funktionen aus stb
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../3rdParty/stb/stb_truetype.h"
#ifdef _MSC_VER
    #pragma warning(pop)
#endif

namespace AO {
namespace {

struct Tag final
{
    std::string name;
    Netplay::Rgb color;
    s32 x, y;
    float size;
};

std::vector<Tag> sTags;

// Erste lesbare Datei: eigene Schrift im Spielordner, sonst eine von Windows.
const stbtt_fontinfo* Font()
{
    static std::vector<u8> sData;
    static stbtt_fontinfo sInfo;
    static const bool sOk = [] {
        for (const char* path : {"abe_font.ttf", "C:\\Windows\\Fonts\\trebucbd.ttf", "C:\\Windows\\Fonts\\arialbd.ttf"})
        {
            std::ifstream file(path, std::ios::binary);
            sData.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
            if (!sData.empty() && stbtt_InitFont(&sInfo, sData.data(), stbtt_GetFontOffsetForIndex(sData.data(), 0)))
            {
                LOG_INFO("COOPNAMEN Schrift " << path);
                return true;
            }
        }
        LOG_WARNING("COOPNAMEN keine Schrift gefunden");
        return false;
    }();
    return sOk ? &sInfo : nullptr;
}

// Name in Farbe mit 1-2 Pixel dunklem Rand als Textur.
SDL_Texture* Render(SDL_Renderer* renderer, const Tag& tag, s32 pixels, s32& w, s32& h)
{
    const stbtt_fontinfo* font = Font();
    const float scale = stbtt_ScaleForPixelHeight(font, static_cast<float>(pixels));
    const s32 rim = std::max(1, pixels / 14);
    s32 ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(font, &ascent, &descent, &gap);
    const s32 baseline = rim + static_cast<s32>(ascent * scale + 0.5f);

    float width = 0.0f;
    for (const char c : tag.name)
    {
        s32 advance = 0, bearing = 0;
        stbtt_GetCodepointHMetrics(font, static_cast<u8>(c), &advance, &bearing);
        width += advance * scale;
    }
    w = static_cast<s32>(width + 1.0f) + 2 * rim;
    h = pixels + 2 * rim + 1;

    std::vector<u8> mask(static_cast<size_t>(w) * h, 0);
    float pen = static_cast<float>(rim);
    for (const char c : tag.name)
    {
        s32 gw = 0, gh = 0, gx = 0, gy = 0, advance = 0, bearing = 0;
        u8* glyph = stbtt_GetCodepointBitmap(font, scale, scale, static_cast<u8>(c), &gw, &gh, &gx, &gy);
        for (s32 row = 0; glyph && row < gh; ++row)
        {
            for (s32 col = 0; col < gw; ++col)
            {
                const s32 px = static_cast<s32>(pen) + gx + col;
                const s32 py = baseline + gy + row;
                if (px >= 0 && px < w && py >= 0 && py < h)
                {
                    mask[py * w + px] = std::max(mask[py * w + px], glyph[row * gw + col]);
                }
            }
        }
        stbtt_FreeBitmap(glyph, nullptr);
        stbtt_GetCodepointHMetrics(font, static_cast<u8>(c), &advance, &bearing);
        pen += advance * scale;
    }

    std::vector<u32> image(mask.size(), 0);
    for (s32 y = 0; y < h; ++y)
    {
        for (s32 x = 0; x < w; ++x)
        {
            u8 edge = 0;
            for (s32 dy = std::max(0, y - rim); dy <= std::min(h - 1, y + rim); ++dy)
            {
                for (s32 dx = std::max(0, x - rim); dx <= std::min(w - 1, x + rim); ++dx)
                {
                    edge = std::max(edge, mask[dy * w + dx]);
                }
            }
            const u32 fill = mask[y * w + x];
            const u32 alpha = std::max<u32>(fill, edge);
            const auto mix = [&](u8 channel) { return alpha ? channel * fill / alpha : 0u; };
            image[y * w + x] = (alpha << 24) | (mix(tag.color.r) << 16) | (mix(tag.color.g) << 8) | mix(tag.color.b);
        }
    }

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (texture)
    {
        SDL_UpdateTexture(texture, nullptr, image.data(), w * static_cast<s32>(sizeof(u32)));
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }
    return texture;
}

// picture = Flaeche des Spielbilds im Fenster.
void DrawTags(SDL_Renderer* renderer, const SDL_FRect& picture)
{
    if (sTags.empty() || !Font())
    {
        return;
    }
    for (const Tag& tag : sTags)
    {
        // 15 Pixel bei 480 Bildhoehe, ein Viertel der grossen Spielschrift (rund 75 % kleiner)
        const s32 pixels = std::max(10, static_cast<s32>(picture.h * tag.size / 32.0f + 0.5f));
        s32 w = 0, h = 0;
        SDL_Texture* texture = Render(renderer, tag, pixels, w, h);
        if (texture)
        {
            const SDL_FRect dst = {
                static_cast<float>(static_cast<s32>(picture.x + picture.w * tag.x / 368.0f - w / 2.0f)),
                static_cast<float>(static_cast<s32>(picture.y + picture.h * tag.y / 240.0f - h)),
                static_cast<float>(w), static_cast<float>(h)};
            SDL_RenderTexture(renderer, texture, nullptr, &dst);
            SDL_DestroyTexture(texture);
        }
    }
    sTags.clear();
}

} // namespace

void CoopNameTagsBegin()
{
    gSysPresentHook = &DrawTags;
    sTags.clear();
}

void CoopNameTagsText(const std::string& text, Netplay::Rgb color, s32 x, s32 y, float size)
{
    sTags.push_back({text, color, x, y, size});
}

void CoopNameTagsAdd(const Netplay::AbeProfile& profile, s32 x, s32 y, float size)
{
    sTags.push_back({profile.name, Netplay::NameColor(profile.skin), x, y, size});
}

} // namespace AO
