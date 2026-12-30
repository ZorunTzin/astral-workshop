# Zauberstatus im Astral Workshop

Die [Übersicht aller Fertigkeiten](SPELL-CHANCES.md) nennt die Grundchancen und erklärt die Ausnahmen. Jeder berechtigte Treffer eines selbst gewirkten Zaubers würfelt für genau einen Status. Meteor hat 50 % Grundchance, Fire Ball 20 % und eine einzelne Frozen-Orb-Spitze 2 %. Auch bei einem Waffenangriff mit einem automatischen Feuerball bleibt die Chance für das neue System null. Die bisherigen Waffeneffekte bleiben aktiv.

Für 31 Zauber gilt die doppelte Grundchance. Die 14 Ausnahmen erzeugen beim Ausbau des Grundzaubers mindestens sechs eigenständige Geschosse oder eine Serie von Einschlägen. Eine zusammenhängende Nova oder Welle und ein springender Kettenblitz zählen jeweils als ein Angriffsmuster. Zusätzliche Geschosse durch Ausrüstung und Evolution ändern die Grundchance pro Treffer nicht.

Bei Meteor, Trang-Oul’s Doomfall, Comet, Molten Boulder und Flame Wave zählt der Haupttreffer. Die Bodenfläche verursacht weiter Schaden und hat keine eigene Statuschance. Fire Wall und Trang-Oul’s Burning Shroud würfeln jeweils höchstens einmal alle 0,52 Sekunden pro Gegner. Mehrere überlappende Abschnitte desselben Zaubers teilen sich dieses Zeitfenster.

## Effekte

Bei erfolgreicher Auslösung erscheint der Statusname für etwa eine Sekunde am Trefferort, auch bei sofortigem Tod des Gegners. Bei Shocked und Frostbite zeigt die Zahl die Stapel an. Bei einer Kombo ersetzt ihr goldener Name mit den beiden Elementsymbolen die verbrauchten Zustände. Gleichzeitige Treffer mit demselben Effekt werden für die Anzeige zusammengefasst. Beim Anvisieren eines lebenden Gegners siehst du die verbleibende Dauer.

| Schaden | Status | Wirkung |
|---|---|---|
| Feuer | Ignited | 5 s lang jede Sekunde 15 % des auslösenden Feuerschadens. Über fünf Ticks sind das 75 %. Nur der stärkste Brand zählt. Beim Tod springt er auf bis zu drei Gegner in 6 Yards über. Jeder neue Gegner wendet seine eigene Abwehr auf den ursprünglichen Brand an. Feuerimmune belegen keinen der drei Plätze. |
| Blitz | Shocked | 5 s lang 20 % mehr eingehender Trefferschaden. Der zweite Stapel erhöht auf 25 %, der dritte auf 30 %. Ab drei Stapeln springt etwa alle 0,5 s ein Blitz mit 35 % des auslösenden Blitzschadens zum nächsten Gegner. |
| Kälte | Frostbite | 5 s lang je nach Stapel 30 %, 40 % oder 50 % weniger Lauf-, Angriffs- und Zaubertempo. Beim dritten Stapel friert der Gegner für rund 1,5 s ein. Stirbt er dabei, trifft ein Eissplitterstoß seine Umgebung. |
| Magie | Destabilized | Speichert 20 % des auslösenden Treffers und weiterer Treffer. Nach 5 s oder beim Tod entlädt sich die Energie in 6 Yards um das Ziel. Weitere Treffer verschieben die Entladung nicht. |
| Gift | Decaying | 5 s lang keine natürliche Lebensregeneration und −25 Prozentpunkte Giftresistenz. Zusätzlich zum normalen Gift. Beim Tod entsteht für 3 s eine Giftwolke. |
| Physisch | Fractured | 5 s lang −20 Prozentpunkte physische Resistenz und −50 % Verteidigung. Folgetreffer haben 15 % Chance, den Gegner kurz ins Taumeln zu bringen, höchstens einmal pro Sekunde. |

Bei Bossen wirken Verlangsamungen und Verwundbarkeit nur halb so stark. Sie frieren nicht ein und geraten nicht ins Taumeln. Unverwundbarkeit, Schutzphasen und die Purge-Regeln bleiben bestehen.

## Kombinationen

Die Reihenfolge der beiden Elemente ist egal. Die Reaktion verbraucht beide Zustände sofort. Weitere Zustände bleiben erhalten. Bei mehreren passenden Partnern hat der zuerst auslaufende Vorrang. Pro Gegner ist eine Reaktion je Sekunde möglich. Während dieser Zeit können neue Zustände entstehen. Für den nächsten Kombo-Auslöser braucht es einen weiteren erfolgreichen Zaubertreffer. Status- und Reaktionsschaden erzeugen keine neuen Kombos.

| Paar | Reaktion | Wirkung | Animation |
|---|---|---|---|
| Feuer + Blitz | Overload | Die Explosion verursacht 90 % Feuer- und 90 % Blitzschaden im Umkreis von 8 Yards. | Eine Glutwelle breitet sich mit verzweigten Blitzen aus. |
| Feuer + Kälte | Thermal Shock | Das Ziel erleidet sofort 250 % Kälteschaden. | Feuer und Eis kollidieren und schleudern Splitter fort. |
| Feuer + Gift | Combustion | Das laufende Gift endet sofort. Es verursacht 200 % Giftschaden oder seinen gesamten Restschaden, falls dieser höher ist. Ohne laufendes Gift bleiben beide Zustände und die freie Kombo erhalten. | Grüne Gifttropfen gehen in einer goldroten Flamme auf. |
| Kälte + Blitz | Superconduct | Für 4 s sinken alle sechs Widerstände um 15 Prozentpunkte, bei Bossen um 7. Direkt nach der Senkung treffen 80 % Kälte und 80 % Blitz. Bei zuvor 0 % Widerstand sind das zusammen 184 % gegen normale Gegner. | Sechs verbundene Eiskristalle kreisen um den Gegner. |
| Magie + Blitz | Arcane Discharge | Die gespeicherte Energie plus 140 % des mittleren Trefferschadens treffen das Ziel und bis zu vier Nachbarn innerhalb von 8 Yards als Blitz. Die beiden auslösenden Treffer steuern jeweils 20 % zum Speicher bei, zusammen sind es also 180 % pro Ziel. Weitere gespeicherte Treffer erhöhen den Schaden. | Ein violetter Einschlag verbindet die getroffenen Ziele mit Blitzen. |
| Magie + Gift | Soul Rot | Das Ziel erleidet in 3 s dreimal 70 % Magieschaden, insgesamt 210 %. | Drei grünviolette Schweife folgen dem Ziel und pulsieren im Sekundentakt. |
| Physisch + Kälte | Shatter | 190 % physischer Schaden im Umkreis von 6 Yards. | Der Boden reißt sternförmig auf und Eisscherben fliegen nach außen. |
| Physisch + Feuer | Volcanic Rupture | Die Brandfläche hat einen Radius von 4⅔ Yards. Drei Pulse zu je 60 % Feuerschaden treffen in 3 s für insgesamt 180 %. | Lavarisse am Einschlagort flammen dreimal auf. |

Die Prozentangaben beziehen sich auf den Mittelwert der beiden auslösenden Schadenswerte. Bei Gift dient eine Sekunde Giftschaden als Vergleichswert. Die endgültige Wirkung hängt von den Widerständen, den Boni des Zaubernden und dem Schutz des Gegners ab. Soul Rot und Volcanic Rupture treffen sofort, nach einer und nach zwei Sekunden. Bei zwei Treffern mit je 1.000 Schaden und ohne weitere Modifikatoren verursacht Thermal Shock 2.500 zusätzlichen Schaden, Soul Rot insgesamt 2.100.

## Astralbaum und Gegenstände

In **F9 → Passive Tree** markiert die Legende beim Überfahren den passenden Ast. Die Ränge 2 bis 5 geben der Reihe nach +1, +1, +2 und +2 Prozentpunkte. Der zugehörige Keystone gibt weitere +2. **Apply** schreibt die Auswahl auf das Sigil. Sein Tooltip zeigt die gespeicherten Werte, auch im Rucksack. Für die Wirkung muss das Sigil im aktiven Charm-Inventar liegen. Ein bereits mit den Statusboni geprägtes Sigil benötigt nach der Anzeigekorrektur kein erneutes Apply.

| Pfad | Chance | Rang 5 gibt zusätzlich |
|---|---|---|
| Scorch | Ignited | +5 % Status-Schaden |
| Conductor | Shocked | +5 % Reaktionsschaden |
| Fracture | Frostbite | +5 % Reaktionsschaden |
| Grave Lore | Destabilized | +5 % Status-Schaden |
| Toxin | Decaying | +5 % Status-Schaden |
| Night Sight | Fractured | +5 % Reaktionsschaden |

Der Zaubertooltip nennt die Grundchance. Die Boni von Sigil und Ausrüstung werden addiert. **Fire Ball mit vollem Scorch-Pfad, Firebrand und einem neuen The Salamander kommt auf 32 %** durch 20 % Grundchance, 8 Prozentpunkte im Baum und 4 auf dem Stab. Die Chance kann höchstens 100 % erreichen. Bereits gespeicherte Ausrüstung behält ihre alten Werte.

| Bonus | Uniques | Setteil |
|---|---|---|
| Ignited | The Salamander +4, Nokozan Relic +2 | Summer Flame +3 |
| Shocked | Spire of Lazarus +3, Wisp Projector +2 | Spring Dawning +3 |
| Frostbite | Iceblink +3, Asheara's Slippers +2 | Winter's Heart +3 |
| Destabilized | Gravenspine +4, Entropy Locket +3 | Grimlock's Wand +4 |
| Decaying | Wormskull +3, Gloom's Trap +3 | Autumn's Decay +3 |
| Fractured | Rockfleece +4, Touch of Evil +4 | Animal Kinship +4 |
| Status-Schaden | Skull Collector +12 %, Weakling's Whimper +8 % | Temptation's Death +10 % |
| Reaktionsschaden | The Iron Jang Bong +10 %, Utterance of Power +12 % | Between Fire and Ice +12 % |
