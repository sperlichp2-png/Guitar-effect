# Aparátové studio
Kytarové studio pro Android a Windows 11: kytara → USB zvuková karta → telefon nebo počítač → sluchátka nebo kombo.

- **237 skutečných aparátů a krabiček** jako neuronové modely (NAM A1 i A2, Proteus), další jdou stáhnout z TONE3000 nebo načíst ze souboru
- **Řetězec až 20 bloků** v libovolném pořadí, i dva aparáty zároveň, 4 varianty v každém zvuku (základ, sloka, refrén, sólo)
- **Přes 80 hotových zvuků** (kytaristé, styly, nálady), vlastní se ukládají, zálohují a sdílejí
- **Nástroje:** ladička, looper, bicí, hraní se skladbou se zpomalením, nahrávání, dorovnání barvy podle nahrávky
- **Kytarová škola:** lekce s tabulaturami, které appka zahraje nahranou kytarou a u kterých poslouchá, teorie, odkazy na videa, trenéři a denní plán
- **Podkresy:** katalog videí na YouTube ke známým sólům a na improvizaci (hrají v oficiálním vloženém přehrávači, nic se nestahuje), 43 vlastních doprovodů s bicími, basou a kytarou, tónina a tempo se dají měnit; transponovat jde i skladba ze souboru
- **Pedály:** USB a Bluetooth MIDI, pedály na otáčení stránek, expresní pedál

APK pro telefon a `aparatove-studio.exe` pro Windows 11 najdeš v **Releases**. Sestaví ho GitHub Actions po každé změně větve `main`.

## Kde co je
- `app/src/main/cpp/` – zvuk: `fx.h` bloky, `engine.h` řetězec, `tools.h` looper, bicí a skladba, `rsp.h` snímače Red Special (model polohy, sériového zapojení a fáze, kontrola `test/redspecial.cpp`), `skola.h` přehrávání tabulatur, poslech úderů a podkresy, `native.cpp` napojení na Android
- `app/src/main/assets/` – ovládání, presety, modely, reproboxy, ukázky
- `tools/` – příprava modelů (`pack.py`), beden (`bedny.py`), ukázek (`ukazky.py`) a ladění presetů (`ladeni.py`)
- `app/src/main/assets/g/` – textury a součástky, kreslí je `tools/grafika.py`; ikona je z `tools/ikona.html`
- `app/src/main/assets/skola.js` lekce a zápis tabulatur, `podkresy.js` doprovody, `podklady.js` katalog videí, `prehravac.js` a `yt.html` přehrávač (nativní část `Video.java`), `skola-ui.js` obrazovky; odkazy na videa kontroluje `node test/videa.js` (větev `videa`); nahrávky připravuje `tools/skola_kytara.py`, kontroluje `node test/skola.js`, `node test/podkresy.js` a `test/skola.cpp`
- `test/` – testy zvukového jádra: `tools/knihovny.sh && test/build.sh test/unit.cpp /tmp/unit && /tmp/unit`, celé ovládání v prohlížeči: `python3 test/ui.py`

## Verze pro počítač
- `pc/studio.cpp` – program: místní server jen pro vlastní okno (s náhodným klíčem), náhrada androidího mostu, nahrávky, aktualizace
- `pc/zvuk.h` – ASIO a běžný zvuk Windows, společný základ s telefonem je `app/src/main/cpp/host.h`; `pc/okno.h` – okno WebView2; `pc/dalka.h` – ovládání z tabletu
- `pc/www/pc.js` – to, co na počítači zvládne prohlížeč (výběr a rozbalení souborů, video, klávesnice, myš)
- `tools/jazyky-pc.tsv` – texty, které jsou na počítači jiné než v telefonu
- Sestavení: `PC=1 tools/knihovny.sh && pc/sestav.sh win aparatove-studio.exe` (na Linuxu, balíček `g++-mingw-w64-x86-64`). Zkoušky: `test/ui_pc.py`, na Windows `test/pc_windows.py` se zkušebním ovladačem `test/asio_zkouska.cpp`

## Podpis APK
Bez vlastního klíče se každé sestavení podepíše jednorázovým klíčem a před instalací nové verze je nutné starou odinstalovat. Trvalý klíč se vkládá do tajných nastavení repozitáře jako `KLIC_BASE64` a `KLIC_HESLO` (alias `studio`).

## Licence a zdroje
Kód je pod GPL v3 (soubor LICENSE).
- Modely: [NAM_models](https://github.com/pelennor2170/NAM_models) (GPL v3; Tim R, Phillipe P, Helga B, George B, Tudor N, Mikhail K, Jason Z, Keith B, Sascha S, Peter N, Roman A, Tom C, Luis R), [ToneLibrary](https://github.com/GuitarML/ToneLibrary) (GPL v3), [nam-wasm](https://github.com/tone-3000/nam-wasm) (MIT)
- Reproboxy: TONE3000 (MIT); Adventure Kid Research & Technology, Kristoffer Ekstrand ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), zkráceno); deer ink studios přes [aidadsp-lv2](https://github.com/AidaDSP/aidadsp-lv2); `v30-jasny` odvozen z NAM_models
- Ukázky kytary: nam-wasm (MIT; mimo jiné @pippress a @2dor), [GuitarLSTM](https://github.com/GuitarML/GuitarLSTM) (GPL v3), zkráceno
- Tóny ve škole a kapela v podkresech: [Emilyguitar](https://github.com/sfzinstruments/karoryfer.emilyguitar), [Growlybass](https://github.com/sfzinstruments/karoryfer.growlybass) a [Big Rusty Drums](https://github.com/sfzinstruments/karoryfer.big-rusty-drums), Karoryfer Samples (CC0 1.0), zkráceno
- Písma: [Barlow](https://github.com/jpt/barlow), Racing Sans One (OFL, znění u souborů v `assets/g`)
- Knihovny: [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore) (MIT), Eigen (MPL 2.0), nlohmann/json (MIT), [Oboe](https://github.com/google/oboe) (Apache 2.0); na počítači [miniaudio](https://github.com/mackron/miniaudio) (MIT-0), [cwASIO](https://github.com/s13n/cwASIO) (MIT) a zavaděč WebView2 (© Microsoft, licence BSD z balíčku Microsoft.Web.WebView2)

Názvy kytaristů, kapel a značek patří jejich majitelům a jen popisují, čím se zvuk inspiroval.
