# Charakter-Erstellung (Name und Farbe je Abe)

Vom Nutzer gewaehlt: Mockup-Variante C ("Wer bist du?", zwei Spalten). Die offenen Punkte sind Entscheidungen der Umsetzung.

## Verhalten
- Bei "Neues Spiel" oeffnet sich der Erstellungsbildschirm: je Spieler Abe-Vorschau, Name (max. 12), Hautfarbe, Hosenfarbe (27 Farben), FERTIG.
- Netzwerkspiel: eigene Spalte bedienbar, die andere zeigt den Mitspieler live. Start, wenn beide FERTIG sind.
- Lokal zu zweit: beide Spalten bedienbar (Tab wechselt).
- Spielstand laden: kein Bildschirm, es gelten die zuletzt gespeicherten Werte (abe_profil.txt im Spielordner).
- Im Spiel steht der Name in der Farbe des Abes ueber der Figur.
- Uebersprungen bei -netbatch, -netbot, Aufnahme, Wiedergabe und Attract-Demo.

## Ansaetze
1. Eigener SDL-Bildschirm mit eigener Schleife (gewaehlt): pixelgenau wie das Mockup, beruehrt weder VRAM noch Ressourcen-Heap der Simulation.
2. PSX-Primitive im Menue: fuegt sich in den Render-Pfad ein, braucht aber VRAM, Ressourcen und viel mehr Eingriffe.

## Grenzen
- Name und Farbe sind nur Anzeige und gehen in keinen Zustands-Hash ein.
- Protokollversion 6.
