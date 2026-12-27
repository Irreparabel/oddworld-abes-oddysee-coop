#pragma once

#include "../AliveLibCommon/Netplay/AbeProfile.hpp"

namespace AO {

class Abe;

// Name und Farben des Slots (0 = Host bzw. Spieler 1). Laedt beim ersten Zugriff abe_profil*.txt.
const Netplay::AbeProfile& CoopProfile(u32 slot);

// Vom Netzwerk: Name und Farben des Mitspielers und ob er FERTIG ist.
void CoopSetPartnerProfile(const Netplay::AbeProfile& profile, bool ready);

// Erstellungsbildschirm bei "Neues Spiel". Kehrt zurueck, wenn alle fertig sind (Gast: auch, sobald der Host
// die Sitzung beginnt). Ohne Wirkung in Testlaeufen, Aufnahme, Wiedergabe und beim Laden eines Spielstands.
void CoopRunCreator();

// Laedt Abes Palette in seinen Farben hoch. Nur Anzeige.
void CoopApplyHeroColors(Abe& abe);

// Klammern um Abes VRender: ersetzt das eben gezeichnete Bild durch das der gewaehlten Figur. Nur Anzeige;
// benutzt Abes eigenen Platz im Texturspeicher. Fehlt Datei oder Bild, bleibt das Original stehen.
void CoopBeginHeroSkin(Abe& abe);
void CoopEndHeroSkin(Abe& abe);

} // namespace AO
