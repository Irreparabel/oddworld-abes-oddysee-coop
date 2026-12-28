#pragma once

#include <string>

#include "../AliveLibCommon/Netplay/AbeProfile.hpp"

namespace AO {

// Namen ueber den Abes in einer TTF-Schrift. Gezeichnet wird erst beim Ausgeben des Bildes, in voller
// Fensteraufloesung, damit auch kleine Schrift lesbar bleibt. Nur Anzeige.

// Zu Beginn jedes gezeichneten Spielbilds: alte Eintraege verwerfen.
void CoopNameTagsBegin();

// x = Mitte, y = Unterkante in Spielkoordinaten (368x240); size 1.0 = Abe im Vordergrund.
// Freier Text in dieser Farbe, gleiche Lage wie oben.
void CoopNameTagsText(const std::string& text, Netplay::Rgb color, s32 x, s32 y, float size);

void CoopNameTagsAdd(const Netplay::AbeProfile& profile, s32 x, s32 y, float size);

} // namespace AO
