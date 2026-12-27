#pragma once

#include <vector>

#include "../AliveLibCommon/Types.hpp"
#include "../AliveLibCommon/Netplay/AbeProfile.hpp"
#include "../AliveLibCommon/Netplay/ChantFx.hpp"

struct PrimHeader;

// COOP: gewaehlter Chant-Effekt je Abe (AbeProfile::chant). Nur im Coop-Build und nur Anzeige: die Funken des
// Originals entstehen und ziehen ihre Zufallszahlen wie immer, sie werden bloss nicht gezeichnet.
namespace AO {

// Klammern um das Zeichnen aller Objekte (Game_Loop_437630, innerhalb von CoopViewRenderScope). Begin blendet die
// Original-Funken aus und faerbt das Flackern um, End macht das rueckgaengig und traegt das Licht ein.
void CoopChantBeginDraw();
void CoopChantEndDraw(PrimHeader** ppOt);

// Vorschau im Erstellungsbildschirm: hinter Abe (front = false) bzw. davor in ein Bild 640x480 ARGB zeichnen,
// beschnitten auf das Rechteck. ms: seit der Auswahl.
void CoopChantPreview(u32* argb, s32 side, s32 effect, s32 ms, const Netplay::Chant::Frame& abe, s32 left, s32 top, s32 right, s32 bottom, bool front);

// Bilder des Shrykulls aus den Spieldateien (CoopCreator.cpp): 7 der Verwandlung, danach der Umlauf. Leer, wenn sie fehlen.
const std::vector<Netplay::Chant::Ghost>& CoopShrykullGhosts();

} // namespace AO
