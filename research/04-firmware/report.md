# 04 Firmware, CPU en ROM-data: Yamaha PSS-480

Labels: **[B]** bevestigd, **[W]** waarschijnlijk, **[O]** onbekend.

## 1. Model
Yamaha heeft geen "PPS-480" uitgebracht [B]. MAME, PSS-Revive en de service manual gebruiken PSS-480. MAME noemt de machine "PortaSound PSS-480 / PSS-580", met dezelfde ROM-set [B].

## 2. CPU en geheugen
| Onderdeel | Gegeven | Status |
|---|---|---|
| CPU | YM3420 "OPU": 65C02-SoC met 256 B interne RAM, 16 KB interne ROM, MIDI-UART en DAC (MAME-commentaar, geen datasheet) | [W] |
| Instructieset | CMOS 65C02: 1520 instructies die alleen de 65C02 kent (BRA 403x, STZ 368x, PHX/PLX, BIT #imm, TSB/TRB, INC A) | [B] |
| Rockwell-bitinstructies | Elk maar 1x gevonden, waarschijnlijk data die als code is gelezen | [O] |
| Interne ROM | Niet gebruikt: de vectoren staan in de externe ROM | [W] |
| IC4 | µPD23C2001C, DIP32, 2 Mbit, XE418C0-077 | [B] |
| IC3 | µPD23C1000C, DIP28 op een 32-pin footprint, 1 Mbit, XE402A0-611 (drumsamples voor de YM3419 "RYP7") | [B] |
| RAM | 8 KB SRAM op `$2000-$3FFF` | [B] |
| Klok | 5,5 MHz kristal; MAME gokt CPU-klok = /4 | [B] kristal, [O] deler |

Vectoren [B]: NMI `$FA15`, RESET `$F997`, IRQ `$EF30`. De reset-routine zet als eerste `$1800=2` (bank 2 in het venster).

Geheugenkaart:
- `$0000-$00FF` interne RAM [B].
- `$0200` lezen: bit 7 = busy, bits 0-3 = timervlaggen [B].
- `$0201-$02FF` schrijven: FM-registers [B].
- `$020C-$020F`: de IRQ-handler schrijft daar `#$07` na elke vlag (timer-ack) [W].
- `$0310-$0328`: interne randapparatuur. `$0318` = knoppenmatrix, `$0321` bit 5 / `$0328` / `$0327` = MIDI-zenden [W].
- `$1800`: bankregister [B].
- `$1801-$1803`: kolomsturing knoppen/LED [W].
- `$1810-$1813`: gate array; `$1810` wordt in de pitch-routine gelezen en met `&$7F` gemaskeerd [W].
- `$2000-$3FFF` RAM, `$4000-$7FFF` bankvenster, `$8000-$FFFF` = file `0x00000-0x07FFF` [B].

Indeling van de programma-ROM:
- Bank 0-1: hoofdprogramma, vast op `$8000`. Begint met een sprongtabel van 27 `JMP`-instructies naar bank-2-routines [B].
- Bank 2: FM-driver, noot- en F-number-tabellen, key-scaling-tabellen [B].
- Bank 3: datatabellen, eindigt met de voicetabel [B].
- Bank 4-13: data met een offset-tabel aan het begin, waarschijnlijk ritmes en stijlen [W].
- Bank 14-15: leeg [B].

De enige string in de ROM is `YAMAHA C.P.D. PSS-480 V2` (file `0x767C`) [B]. Geen voicenamen.

## 3. Dumps
MAME `src/mame/yamaha/ympsr16.cpp` (skelet, geen geluid) [B]:
- pss480: `xe418c0-077.ic4` 256 KB, CRC 1e9a1933, SHA1 c0015cbb34f50ac5687db9def679117e4b2bad32
- pss480: `xe402a0-611.ic3` 128 KB, CRC e0f6f612, SHA1 1307a69233da31d19750c33dfb46a216c0be9c08
- pss680: `xe416d0-093` CRC 150d1392; wave-ROM `xe405b0-070` CRC 53336c52
- pss780: `xg503b0-132` CRC 0c055206

MAME heeft geen YM3420-geluidskern [B].

Openbare hosting [B]: https://dbwbp.com/synthbin/yamaha_pss480_pss580.zip (dump door Edward d-tech) en https://dbwbp.com/synthbin/yamaha_pss680.zip. Gedownload; hashes identiek aan MAME. De archive.org-kopie (item `httpsdbwbp.com`) noemt het PSS-480-bestand, maar het zit niet in de zip.

Revisies: de service manual noemt XE418B00, deze dump is C00. Volgens de onderdelenlijst is B00 vervangen door E00 [B, uit de dump-notitie]. Verschillen: [O].

## 4. Inhoud die telt voor de emulatie

**4.1 Voicetabel [B].**
- File `0x0EACB`, 100 records x 32 bytes, CPU-adres `$6ACB` met bank 3. Volgorde = voicenummer (00 Synth Brass ... 99 Sine Wave).
- Formaat = sysex-VMEM-bytes 1..32. Vergeleken met de 100 PSS-780-voices uit PSS-Revive: 57 records byte-identiek, 40 verschillen alleen in de V/S-vlaggen (in de ROM altijd 0), Piano 1/2 verschillen in 2 bytes.
- Leesroutines `$C610`/`$C5D4` kiezen tussen ROM en RAM. Voicenummer < 250: ROM. >= 250: RAM op `$2580 + 32*(n-250)`. Slot 5 (voice 255) is de editbuffer.

Welke voicebytes naar welk FM-register gaan (routine `$C785`) [B]:
- idx 0/1 (DT1/MUL) → reg `0x40`/`0x48`
- idx 6/7 (RKS/AR, 6 bits) → `0x80`/`0x88`
- idx 8/9 (AM/DT2/D1R) → `0xA0`/`0xA8`
- idx 10/11 (SIN_TBL/D2R) → `0xC0`/`0xC8`
- idx 12/13 (D1L/RR) → `0xE0`/`0xE8`
- idx 14 (FB) → `(v&0x38)|0x40` naar reg `0x20`
- idx 15 (PMS/AMS) → `v&0x73`, pas na afloop van de vibrato-delay-teller naar reg `0x18` (lus `$43B7`)
- idx 21 (VDT) en idx 22 (reserved_23) → per kanaal in RAM; idx 22 wordt dus wel gebruikt, functie [O]
- idx 2/3 (TL; bit 7 = onbekende vlag) en idx 4/5 (LKS) → gebruikt bij note-on
- idx 19/20 (SRR) → gelezen samen met RR, waarschijnlijk voor sustain [W]
- idx 16-18: steeds ongeveer `9F 0B 2E`, functie [O]
- idx 23 (V/S): gevuld uit de paneelstand bij het opslaan van een user voice [B]

**4.2 Kanaal- en registeradressering [B].**
- De driver werkt met 12 kanalen.
- Operatorregisters: `reg = basis | (ch>>1) | ((ch&1)<<4)`, carrier = basis+8. Dat is de 32-slot-indeling van de OPM, verdeeld over 2-operator-kanalen.
- Kanaalregisters `0x18`, `0x20`, `0x28`, `0x30` en `0x38`: `basis + (ch>>1)`, waarbij bit 7 van de waarde het oneven kanaal kiest.
- Bij initialisatie gaan vier waardeparen naar reg `0x0A`/`0x0B`: (04,1D) (43,72) (84,9D) (C2,E9). Functie [O].

**4.3 Toonhoogte [B].**
- Notentabel `$4012`, file `0x08012`: hoge nibble = octaaf, lage nibble = halve toon.
- F-number-tabel `$5D7B`, file `0x09D7B`: 384 woorden little-endian (12 halve tonen x 32 fijnstappen), waarden 2394 tot 4780. Stap per halve toon 1,0597.
- Een 13-bits F-number wordt verdeeld over drie registers: bits 0-5 naar `0x30+k`, bits 6-10 naar `0x28+k`, bits 11-12 naar `0x38+k` bits 5-6. Het block (octaaf) gaat naar `0x38+k` bits 2-4. Boven het bereik clampt de driver op block 7.

**4.4 Level key scaling [B].**
- Noten onder 24 krijgen 0.
- Noot 24-59: `tabel_laag[LKS_lo][(noot-24)/2]` (file `0x0A9B5`).
- Noot 60 en hoger: `tabel_hoog[LKS_hi][...]` (file `0x0ABB5`).
- Beide tabellen 16 curves; signed TL-offsets van -22 tot +35.
- TL + offset geclampt op 0..127 en naar reg `0x60`/`0x68`. De carrier krijgt nog een extra term, waarschijnlijk volume [W].

**4.5 Drum-ROM [W].** Header van 12 woorden in eenheden van 8 bytes; past bij 11 samples. Sampleformaat en -rate: [O].

**4.6 Niet gevonden [O].** Mapping van de schuiven naar parameters, het stijlformaat, de MIDI-ontvangst en de sysex-parser.

## 5. REA
- Ghidra 12.1.4, raw-binary, architectuur `6502` (REA biedt geen 65C02).
- Image 1, alleen de entry op `$4000`: 3 functies.
- Image 2, met een seed-stub op `$3F00` die naar de vectoren en sprongtabel-ingangen springt, plus bank 2 en de vaste ROM: 76 functies. De eigen disassembler (`tools/dis65c02.py`) vindt er 560.
- Pseudocode van `$40F7`: `*(DAT_0003+0x200)=DAT_0004` (de FM-schrijfroutine). Van reset `$F997`: `DAT_1800=2`, daarna "bad instruction" (65C02-opcode).
- Strings: alleen de versiestring. Sessie gesloten.

## 6. Zelf dumpen
Alleen nodig als het eigen exemplaar een andere revisie heeft.
1. Noteer de opdruk van IC4 en IC3 en kijk in de testmodus (B5+C6 bij aanzetten) welk versienummer hij toont.
2. IC4 lezen met een TL866II+/T48 als 27C020. Mask-ROM's wijken vaak af op pin 1, 2, 22, 24, 30 en 31; eerst het NEC-datasheet controleren.
3. IC3 is een 28-pins 1 Mbit-ROM; daarvoor bestaat geen JEDEC-EPROM, dus een adapter nodig.
4. Desolderen, voet plaatsen, minstens twee keer lezen en SHA1 vergelijken.

Zonder solderen kan de voicedata via sysex (`F0 43 76 00` ...): het record is gelijk aan de ROM-data, op de V/S-vlaggen na.

Logic analyzer: de FM zit in dezelfde chip als de CPU, dus er is geen externe FM-bus. Of de cycli naar `$02xx` toch op de externe bus zichtbaar zijn: [O], te testen op IC4/IC6. Sneller: de firmware emuleren en de schrijfacties naar `$0200-$02FF` loggen.

## 7. Open vragen
- Wat doen FM-registers `0x0A`/`0x0B`, en de bits 6-7 van `0xC0` (golfvorm?)
- Wat doen TL bit 7, de reserved bytes 16-18 en byte 22?
- Hoe komen de schuiven op parameters uit?
- Formaat van de stijldata in bank 4-13?
- Verschillen tussen de revisies B0, C0 en E0?

## Bestanden
- `analysis/pss480_rom_voices.csv` (100 voices, ruwe hex en uitgesplitste velden)
- `analysis/pss480_fixed_bank0.lst`, `analysis/pss480_fixed_bank2.lst`, `analysis/pss_voice_style_lists.txt`
- `tools/dis65c02.py`, `tools/listing.py`, `tools/lin.py`, `tools/extract_voices.py`
- `downloads/yamaha_pss480_pss580.zip` + `downloads/pss480/`, `downloads/yamaha_pss680.zip` + `downloads/pss680/`, `downloads/pss-revive/`

## Bronnen
- https://github.com/mamedev/mame/blob/master/src/mame/yamaha/ympsr16.cpp
- https://dbwbp.com/index.php/9-misc/37-synth-eprom-dumps
- https://dbwbp.com/synthbin/yamaha_pss480_pss580.zip
- https://dbwbp.com/synthbin/yamaha_pss680.zip
- https://archive.org/details/httpsdbwbp.com
- https://github.com/BobanSpasic/PSS-Revive (`units/untPSSx80Voice.pas`, `voices/PSS-780 ROM voices.zip`, `doc/PSS_voice_style_lists.pdf`)
- https://github.com/mmontag/portasound-js
