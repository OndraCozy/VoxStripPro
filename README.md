# Vox Strip Pro – vokální channel strip (VST3 / AU)

Profesionální vokální channel strip pro PreSonus Studio One 6 (Mac: VST3 + AU, Windows: VST3).
Bez de-esseru, reverbu a delaye – ty řešíš samostatnými pluginy.

## Signálová cesta

```
INPUT (trim, fáze) > HPF / LPF > GATE/EXPANDER > [EQ pre] > 3 KOMPRESORY (volitelné pořadí)
> [EQ post] > DYN EQ (de-harsh) > SATURACE (4x oversampling) > LIMITER (look-ahead) > OUTPUT (gain, šířka)
```

* **COMP ORDER** (nahoře) – 6 kombinací pořadí FET / VCA / OPTO. Klasika: **FET > OPTO** (rychlý chytá špičky, pomalý vyrovnává).
* **EQ POSITION** – EQ před kompresory (ořez bahna, ať kompresor nereaguje na basy) nebo za nimi (tónování).

## Moduly

| Modul | K čemu | Hlavní ovladače |
|---|---|---|
| **INPUT** | gain staging, fáze, HPF 12–48 dB/okt (20–600 Hz), LPF 12/24 dB/okt | Input, Phase, HPF/LPF + strmost |
| **GATE** | expander/gate na dechy, šum a přeslech | Thresh, Range, Hyst, Attack, Hold, Release, SC HPF, Gate/Expander |
| **EQUALIZER** | 6 pásem: Low shelf, Lo-Mid, Mid, Presence (bell), High shelf, Air shelf (až 40 kHz) | Freq, Gain, Q / Slope, zapínání pásem |
| **FET** | *rychlý* kompresor (styl 1176) – špičky, agrese, „přední“ zvuk | Thresh, Ratio 4/8/12/20/ALL, Attack od 20 µs, Release, Output, Mix, Color (FET saturace) |
| **VCA** | *čistý/střední* kompresor (styl SSL/dbx) – přesná kontrola, „lepidlo“ | Thresh, Ratio 1–20, Knee, Attack, Release, Auto Release, RMS/Peak, SC HPF, Makeup, Mix |
| **OPTO** | *pomalý* kompresor (styl LA-2A) – programově závislý release, hladké vyrovnání | Peak Reduction, Gain, HF Emphasis, Compress/Limit, Mix |
| **DYN EQ** | dynamický ořez tvrdosti 2–5 kHz (nebo „boxy“ středů) jen když je potřeba | Freq, Q, Thresh, Range, Attack, Release, **Listen** (poslech hlídaného pásma) |
| **SATURATION** | Tube (sudé harmonické), Tape (měkká komprese + jemný HF roll-off), Console (liché) | Drive, Tone (tilt), Mix |
| **LIMITER** | look-ahead brickwall, chrání výstup | Drive, Ceiling, Release |
| **OUTPUT** | výstupní gain, šířka stereo (M/S), metry peak + RMS, GR metry všech modulů | Output, Width |

### EQ displej
* RTA: šedě vstup, modře výstup (s tiltem 4.5 dB/okt, ať je hlas „rovný“).
* **Táhni body** 1–6 (frekvence + gain), **HP/LP** (frekvence filtrů), **D** (frekvence dyn. EQ).
* **Kolečko myši** na bodu = Q, **dvojklik** = gain na 0, **Alt + klik** = zapnout/vypnout pásmo.
* Tyrkysová křivka ukazuje aktuální ořez dynamického EQ v reálném čase.

### Obecně
* Dvojklik na knob = výchozí hodnota. Do čísla pod knobem lze kliknout a napsat hodnotu.
* Okno se dá zvětšovat (roh vpravo dole), poměr stran zůstává.
* Latence se hlásí hostiteli automaticky (≈1.5 ms limiter look-ahead + oversampling) – Studio One ji kompenzuje.

## Presety (v roletce PRESET, šipky = další/předchozí)
Init, Pop Lead Vocal, Rap / Hip-Hop Lead, Rock / Aggressive, Ballad / Smooth, Podcast / Voiceover,
Backing Vocals, Parallel NY Crush, Telephone / Lo-Fi. Vlastní nastavení si ulož přes presety Studio One.

## Rychlý workflow na lead vokál
1. INPUT: nastav tak, ať vstup peakuje kolem −12 až −6 dB. HPF 80–120 Hz / 24 dB.
2. FET: Thresh tak, ať ukazuje 3–6 dB GR jen na špičkách, Attack 200–500 µs, Release 80–150 ms.
3. OPTO: Peak Reduction na 2–4 dB stálé komprese, Gain dorovnat hlasitost.
4. EQ: ubrat 250–400 Hz (bahno), přidat Presence 3–5 kHz a Air 12–16 kHz.
5. DYN EQ: Listen, najdi tvrdou frekvenci, vypni Listen, Range 3–6 dB.
6. SATURATION: Tube nebo Tape, Mix 30–50 %.
7. Limiter: Ceiling −1 dB jako pojistka.
8. Pak tvůj de-esser, pak delay/reverb na sendech.

## Build přes GitHub (stejně jako minule)
1. Na GitHubu vytvoř nový repozitář (např. `vox-strip-pro`).
2. Nahraj do něj **obsah** této složky (včetně skryté složky `.github`) – „Add file > Upload files“,
   nebo `git init && git add . && git commit -m init && git push`.
   *Pozor: složku `.github` přetáhni také, jinak se build nespustí.*
3. Záložka **Actions** – build se spustí sám (nebo „Build Vox Strip Pro > Run workflow“). Trvá cca 10–15 min.
4. Po dokončení klikni na běh a dole v **Artifacts** stáhni `VoxStripPro-macOS`.

## Instalace na Mac
1. Rozbal zip (uvnitř je další zip – rozbal i ten).
2. Zkopíruj:
   * `Vox Strip Pro.vst3` do `/Library/Audio/Plug-Ins/VST3/` (nebo `~/Library/Audio/Plug-Ins/VST3/`)
   * `Vox Strip Pro.component` do `/Library/Audio/Plug-Ins/Components/`
3. V Terminálu odstraň karanténu (plugin není podepsaný Apple certifikátem):
   ```
   sudo xattr -cr "/Library/Audio/Plug-Ins/VST3/Vox Strip Pro.vst3"
   sudo xattr -cr "/Library/Audio/Plug-Ins/Components/Vox Strip Pro.component"
   ```
4. Studio One 6: *Options > Locations > VST Plug-Ins > Reset Blacklist*, restart, plugin najdeš pod **HomeStudio > Vox Strip Pro**.

## Lokální build (volitelně)
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target VoxStripPro_VST3 VoxStripPro_AU
```
