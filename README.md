# Mateo Bus Compressor

Stereofoniczny kompresor sumy (VST3, Windows 64-bit) inspirowany analogowymi
kompresorami VCA z konsolet klasy G. Różowy panel, srebrne pokrętła 3D, logo M,
drewniane boki (standard wtyczek Mateo) i sekcja **AI PRESET ASSIST**.

![Mateo Bus Compressor](docs/screenshot.png)

## Budowanie przez GitHub

1. Utwórz nowe repozytorium na GitHubie (np. `MateoBusCompressor`).
2. Wgraj **całą zawartość** tego folderu (razem z ukrytym folderem `.github`).
3. Wejdź w zakładkę **Actions** – kompilacja startuje sama (ok. 10–15 min).
4. Po zakończeniu pobierz artefakt **Mateo-Bus-Compressor-Windows-VST3**. W środku:
   - `Mateo Bus Compressor.vst3` – wtyczka,
   - `Mateo Bus Compressor.exe` – wersja samodzielna (do szybkiego testu),
   - `Mateo-Bus-Compressor-Setup.exe` – instalator (jeśli Inno Setup był dostępny).
5. Instalacja: uruchom instalator albo skopiuj folder `Mateo Bus Compressor.vst3` do
   `C:\Program Files\Common Files\VST3`, a potem przeskanuj wtyczki w DAW.

## Panel główny

| Element | Zakres | Działanie |
|---|---|---|
| BLEND | DRY – WET | kompresja równoległa |
| THRESHOLD | −15 … +15 | próg (0 = −14 dBFS w detektorze) |
| RATIO | 1.5 / 2 / 4 / 6 / 8 / 10 :1 | stopień kompresji |
| ATTACK | .1 / .2 / .3 / .6 / 1 / 2 / 3 / 6 / 10 / 30 ms | czas ataku |
| RELEASE | .03 … 1.5 s + Auto | czas powrotu; Auto = szybki po transjentach, wolny przy długiej kompresji |
| MAKE-UP | 0 … +20 dB | wyrównanie głośności |
| S-C | OFF / 60 / 80 / 120 / 200 / 320 Hz | filtr HPF w detektorze (mniej pompowania od basu) |
| LINK | ON / OFF | wspólny detektor L/R albo każdy kanał osobno |
| SLAM | ON / OFF | +6 dB w VCA + nasycenie, poziom częściowo wyrównany – agresywne brzmienie |
| IRON | IN | emulacja transformatorów wyjściowych: nasycenie dołu, lekki „dół”, zaokrąglona góra |
| COMPRESSOR | IN | włącza/wyłącza samą kompresję |
| POWER | ON | bypass całej wtyczki (płynny) |

Miernik pokazuje redukcję 0–20 dB, pod nim odczyt cyfrowy. Na dole: mierniki IN/OUT.

Uwaga: producent analogu nie opisuje, jak dokładnie działają SLAM i IRON –
w tej wtyczce to własna interpretacja opisana powyżej.

## AI PRESET ASSIST

1. Wybierz **TARGET** (Mix Bus, Drum Bus, Lead Vocal, Backing Vocals, Vocal Bus,
   Bass, Guitars/Keys, Mastering, Punch, Slam/Crush) i **INTENSITY** (Light/Medium/Heavy).
2. Odtwórz utwór i kliknij **AI LISTEN**. AI nagrywa 6 s sygnału (cisza jest pomijana).
3. AI mierzy poziom, szczyty, crest factor, ilość dołu, gęstość transjentów i szerokość stereo,
   dobiera ratio/attack/release/S-C/link/kolor, a potem **symuluje kompresor na nagranym
   fragmencie** i szuka progu, który da docelową redukcję. Make-up wyrównuje głośność do oryginału.
4. Wynik pojawia się jako preset „AI · …” z opisem, dlaczego tak ustawiono. **UNDO** przywraca
   poprzednie ustawienia.

AI działa w całości lokalnie (bez internetu) – to algorytm analizy i symulacji, nie model w chmurze.

## Presety

- 25 presetów fabrycznych w kategoriach: Mix Bus, Drums, Vocals, Instruments, Mastering, Creative.
- **SAVE** zapisuje preset użytkownika (`.mbcpreset`) w `Dokumenty\Mateo\Mateo Bus Compressor\Presets`.
- **LOAD** wczytuje preset z pliku, strzałki `<` `>` przełączają presety.
- **A/B** przełącza między dwiema wersjami ustawień.

## Technicznie

- JUCE 8.0.9, C++17, CMake, statyczny runtime MSVC.
- Przetwarzanie z nadpróbkowaniem 2x (IIR), opóźnienie ok. 4 próbek (zgłaszane do DAW).
- Okno skalowalne (narożnik w prawym dolnym rogu), rozmiar zapamiętywany.
