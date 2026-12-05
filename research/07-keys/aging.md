# Vergeling en slijtage van 40 jaar oude synthtoetsen

Onderzoek december 2026, voor de Blender-render. Referentiefoto's lokaal in `reference/keys-research/aging/` (niet in git; auteursrecht bij de fotografen, alleen als referentie). [B] = bron, [F] = op foto gezien of gemeten, [V] = vermoeden.

## Waarom en hoe wit ABS vergeelt

- Hoofdoorzaak: oxidatie van de butadieenfase door zuurstof plus licht of warmte; het product absorbeert blauw en violet. Broomhoudende vlamvertragers dragen bij maar zijn niet de hoofdoorzaak. [B: Xu, "The Retrobright Mystery", via Hackaday 2021; US4810742]
- Het is een dun huidje van enkele tientallen micrometers; de kern blijft wit. Vergeeld ABS wordt brosser. [B: Toniolo e.a.; PMC6981387]
- Per vlak vrij egaal, hooguit lichte wolkigheid. Grote verschillen zitten tussen belicht en afgeschermd, en tussen onderdelen. [B/F]
- Bovenkant en speelvlak zijn het geelst. Afgeschermde delen (zijwand onder de buurtoets, onder de paneelrand) blijven bijna neutraal. [F: keycaps; B: deskthority]
- Per toets verschilt de tint door productiebatches; soms is één toets duidelijk witter of geler. [B: Arturia-, Elektronauts-forum; F: Atari Mega ST, Korg Mono/Poly]
- Onder een sticker blijft de oude kleur, met een scherpe omtrek. [B]
- Schaduwzones ogen veel geler dan het belichte vlak, door reflecties tussen de toetswanden. [F: ESQ-1]

## Tinten (sRGB, uit foto's met een neutrale referentie; richtwaarden)

| Staat | Hex |
|---|---|
| Nieuw wit | `#F2F0EA` |
| Licht vergeeld, ivoor | `#F3EEDC` |
| Middel, crème | `#EEE3C4` |
| Sterk | `#E2CF96` |
| Zeer sterk | `#D2B873` |

Voor de PSS-480 past licht tot middel: echte PSS-480- en PSS-595-foto's tonen crème, geen diep geel. [F]

## Slijtage

- Witte toetsen glanzend gegoten; zwarte hoogglans, bijna puur zwart (PSS-480 gemeten `#0B0A08`). [F]
- Op glanzende toetsen verwacht je op veelgespeelde plekken fijne krasjes en een doffe waas in de lengterichting. [V]
- Haarscheurtjes met vuil erin, stofspikkels, grauw vuil in kieren en aan onderranden. [F]
- Zwarte toetsen vergelen niet; hooguit krasjes, stof en vingerafdrukken. [F/V]
- Chips zitten vaak aan de onderrand van de voorkant (halve maan). Toetsen zijn hol: door een chip zie je de wanddikte en een donkere holte. Een vers breukvlak is licht en mat (stress whitening); een oud breukvlak is grauw en vuil. [F: Korg Mono/Poly, DW-8000, Poly-800; B: Truss & Chadwick 1977]

## Vertaling naar Blender

- Witte toets: base mengt afgeschermd `#F2F0EA` met belicht crème via een masker op normaal (bovenkant) en positie (afgeschermd). Roughness 0,18-0,28, + 0,05-0,1 op een slijtagemasker rond midden C, vuil 0,5+. Subsurface weight 0,05-0,15, radius getint (1,0 / 0,8 / 0,5), scale 0,5-1 mm.
- Vuil: Ambient Occlusion (only local, 1-2 mm) door een smalle ColorRamp, vuilkleur ongeveer `#6B6250`.
- Zwarte toets: base `#0A0A0A`, roughness 0,08-0,15, + 0,1 waas op het speelvlak, heel kleine stofjes.
- Chip: echte geometrie met scherpe randen, eigen materiaal: vers `#F5F3EE` roughness 0,6-0,8, oud `#9A9384` met vuil.
