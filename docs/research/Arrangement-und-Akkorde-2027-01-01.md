# Arrangement, Akkorde und Tempo im aktuellen Berliner Techno (01.01.2027)

Anlass: eine eigene Untersuchung der Makro- und Mikrostruktur, wie sie im Berghain-Umfeld gespielt wird, und der Vergleich
mit dem, was Totality wirklich komponiert. Quellen sind in drei Güteklassen geteilt: **A** gemessen oder wissenschaftlich
geprüft, **B** Aussage von Produzenten oder Fachpresse, **C** Ratgeber und Einzelmeinung; **D** ist eigener Schluss.

## 1. Was Totality bis dahin komponierte

24 Stücke, sechs je Stil, gemessen an den Partituren:

* jedes Stück genau 224 Takte;
* der Bass ab Takt 33, die Figur ab Takt 65, alle klingenden Stimmen aus ab Takt 193, unabhängig vom Stil;
* höchstens eine Akkordform je Stück, in keinem ein zweiter Akkord;
* Kicklöcher von 4 bis 24 Takten bei 104 bis 125 in 14 von 24 Stücken, auch in Dub.

Das ist die Vorlage für ein DJ-Werkzeug aus der Literatur der ersten Runde. Als einzige Form ist sie nicht richtig, weder
für einzelne Stücke noch im Set.

## 2. Was die Platten und die Literatur zeigen

| Punkt | Befund | Güte, Quelle |
|---|---|---|
| Länge | 2021 bis 2026: Median 5:19 bis 5:50 (183 bis 201 Takte bei 138 BPM), Ostgut-Ton-EPs 6:14 (215) | A, Auszählung von 87 Stücken auf Bandcamp |
| Länge, ältere Aufnahmen | Hypnotic 155 bis 289 Takte, Ostgut 171 bis 306, Dub 180 bis 483, Raw 165 bis 292 | A, eigene Messung |
| Tempo | Raw/Hypnotic/Deep 2026: Median 136, Hitliste 139 bis 143; Dub 118 bis 128 | A, [nickoshuo.com](https://nickoshuo.com/techno-in-numbers-2026), [mixgraph.io](https://www.mixgraph.io/bpm-for/techno) |
| Einsätze | Bass oder Rumble und Hauptstimme früh, die Becken zwischen Takt 17 und 55 | A, [nickoshuo.com](https://nickoshuo.com/raw-hypnotic-peak-time-techno) |
| Breaks | einer, 8 oder 16 Takte, kurz hinter der Mitte; die Hauptstimme läuft in 18 von 21 Fällen weiter | A, ebenda |
| Breaks ab vier Takten | Ostgut in 6 von 11 Stücken, Hypnotic 3 von 7, Dub 1 von 6, Raw 1 von 6 | A, eigene Messung |
| Schluss | ein Drittel mit kurzem Ausklang, je ein Achtel Schicht für Schicht oder abrupt | A, [nickoshuo.com](https://nickoshuo.com/raw-hypnotic-peak-time-techno) |
| Höhepunkte | Schichten gehen vier Takte und einen Takt vorher; ein Loop ohne klaren Anfang trägt den Sog | A, [Garcia 2005](https://www.mtosmt.org/issues/mto.05.11.4/mto.05.11.4.garcia.html) |
| Harmonie | keine, ein Ton, ein Akkord, parallele Stabs oder zwei Flächenakkorde, in dieser Häufigkeit | B, [Attack Magazine](https://attackmagazine.com/technique/tutorials/the-theory-of-techno-pads-part-1) |
| Parallele Stabs | eine Form, fünf bis sechs Lagen in zwei Takten | B, [Attack Magazine](https://www.attackmagazine.com/technique/tutorials/the-theory-of-techno-parallel-chord-stabs/) |
| Cluster | die Undezime zwischen Mollterz und Quinte, der Grundton im Bass | B, [Attack Magazine](https://www.attackmagazine.com/technique/passing-notes/levelling-up-your-chord-stabs/) |
| Lage | kein voller enger Akkord mit Grundtönen unter C3 | A, [Eerola und Lahdelma](https://doi.org/10.3758/s13423-021-02033-5) |

## 3. Was daraus geworden ist

* **Länge** (`Composer.cpp`, Strom `course`): um den Regler gestreut, je Stil anders gewichtet.
* **Einsätze** (`EntryE`): Figur zuerst, Figur früh, Bass zuerst, die alte Vorlage.
* **Schlüsse** (`EndingE`): Werkzeug, Schicht für Schicht, Ausklang, abrupt.
* **Eröffnung** `OpeningE::FIGURE`: die Figur allein mit geschlossenem Filter.
* **Breaks** (`Style.cpp`): Dub 12 %, Raw 30 % der Werkzeug-Form, Peak-Form in Raw nur noch 20 %; 32 Takte nur in 8 % der
  Peak-Form; eine 303 als Figur läuft in 85 % weiter.
* **Akkorde** (`Harmony.h`): sieben Formen mit Gewichten je Stil; zwölf Zyklen, sieben als Block, fünf über dem Orgelpunkt;
  parallele Stabs. Eine Mollterz mit None darüber ist bewusst nicht dabei: der Abstand ist eine große Septime, und über ein
  ganzes Stück gehalten reibt sie.
* **Tempo** (`Style.cpp`, `Set.cpp`): Hypnotic 131 bis 138, Ostgut 128 bis 137, Dub 124 bis 129, Raw 136 bis 142; ein Set
  folgt zu 0,6 dem Tempo seines Stils.
* **Sets** (`Set.cpp`, `BlendE`): fünf Wege von einem Stück zum nächsten statt einem, je Stil anders gewichtet: lange
  Überblendung mit Basstausch, Figur zuerst, Bass zuerst, über den Ausklang, Schnitt. Der Weg bestimmt Einsatz und Schluss der
  beiden Stücke; weit entfernte Tonarten bekommen nur Ausklang oder Schnitt. Überblendungen von 8 bis 48 Takten: in 20.765
  Übergängen aus 1.557 Mixen häufen sich die Längen bei Vielfachen von 32 Schlägen
  ([Kim u. a. 2020](https://arxiv.org/abs/2008.10267)). Die Anteile der Wege sind eine Setzung, keine Messung.
* **Schlagzeugmuster und -klänge** sind unverändert.

Nachher, 40 Stücke je Stil: Längen 160 bis 320 Takte, Figur im Median ab Takt 17 (Hypnotic, Dub) und 33 (Ostgut, Raw),
Breaks ab vier Takten in 30, 50, 10 und rund 35 % (Hypnotic, Ostgut, Dub, Raw), Akkordbewegung in 60 % der Dub-Stücke, 15 %
in Ostgut, 5 % in Hypnotic und Raw. `harmonycheck` über 40 Stücke je Stil: keine Reibung, alles in der Tonart.

## 4. Was offen bleibt

* Die meisten Zahlen zum Aufbau stammen von einem einzigen Produzenten, der seine Auszählung veröffentlicht hat. Die eigenen
  Messungen stützen Länge und Breaks, nicht aber die Einsätze im Einzelnen.
* Eine musikwissenschaftliche Arbeit über den Aufbau heutiger Berliner Techno-Stücke wurde nicht gefunden.
* Hardgroove (viel Handtrommel, kaum Tonhöhe) fehlt als eigener Stil.
