# DREAMLATRO 1.0 — SIGNAL EDITION
Wydanie źródłowe / release candidate dla KallistiOS (Dreamcast).
Kompletny samodzielny projekt, nie nakładka. Nie potrzeba v0.1–0.3.
Gotowe natywne tekstury i PCM są w paczce. Nie zawiera skompilowanego SH-4 ELFa
ani obrazu CDI: kompilacja na mikosos-dev, zgodnie z działającą instalacją v0.3.

## Instalacja na mikosos-dev
Na Windows (PowerShell):
```powershell
scp "$HOME\Downloads\DreamLatro-v1.0-Signal-Edition.zip" root@192.168.10.75:/tmp/
```
Na serwerze (nowy katalog, stary v0.3 nietknięty):
```bash
mkdir -p /opt/dreamlatro-v10
unzip -o /tmp/DreamLatro-v1.0-Signal-Edition.zip -d /opt/dreamlatro-v10
cd /opt/dreamlatro-v10
bash build_mikosos.sh
```
Skrypt normalizuje czasy modyfikacji plików w tym projekcie (naprawia ostrzeżenia
Clock skew), ładuje /opt/toolchains/dc/env.sh i wykonuje czysty build.
ELF pobierz z PowerShella na Windows:
```powershell
scp root@192.168.10.75:/opt/dreamlatro-v10/dreamlatro.elf "$HOME\Downloads\dreamlatro-v10.elf"
```
Flycast: wybierz ELF i upewnij się, że VMU jest przypięte do kontrolera.
Jeśli masz zainstalowany mkdcdisc w PATH: po buildzie `make cdi` tworzy
dreamlatro.cdi. Wariant ten jest przygotowany, ale nie testowany tutaj.

## Zawartość
- 50 Jokerów: 17 dotychczasowych + 33 nowe, autorskie warunki i bonusy.
  50 regionów sprite w atlasie 1024x512; nowe artystyczne emblematy retro są
  generowane offline, nie rysowane przez grę.
- 8 Origins: różne konfiguracje startowe (ręce, discardy, kasa, bonusy).
  Każda używa klasycznej talii 52 kart, a nie osobnego zestawu kart.
- 4 trudności: Cruise, Signal, Storm, Void. Wyższe cele punktowe.
- 8 bossów: mniej rąk/discardów, tłumienie chipów, kara za powtórzenie wzoru,
  wyłączenie ulepszeń, większy cel. Seed determinuje kolejność.
- Misja 8 ante / 24 blindy; po wygranej Endless do ante 40 (limit techniczny).
- Outpost: Jokery, Workshop (poziomy układów, trwały bonus dla rangi, supply),
  Inventory (sprzedaż), Signal Cache ($6, odsłania 3 nagrody, wybierz jedną).
  Cache raz na outpost; jeśli limit nagrody osiągnięty, zamiana na $3.
  Reroll rosnący do $12; odsetki od gotówki (maks. $4 + bonusy).
- Ręczny i automatyczny zapis VMU wraz z RNG, seed 8 HEX, podgląd wyniku
  wybranego układu uwzględniający Jokery i bossów, sortowanie kart.
- Kolekcja 50 odkrytych Jokerów, sześć osiągnięć, rekord ante i ręki,
  licznik ukończonych runów, wygranych misji, porażek i rąk.
- Signal Trace: pamięciowa gra z sekwencją D-pada, komunikaty na ekranie VMU,
  zapis rekordu. Uruchamiana przez Y w Collection, działa z podłączoną konsolą.
  Nie jest samodzielnym programem CPU VMU.
- Trzy oryginalne utwory (playlist 55,88 s), 19 SFX, trzy motywy tła,
  zapis ustawień głośności i motywu.
- Wciąż natywne sprite'y PVR, bitmap fonts, ten sam renderer listy PVR.
- Punkty i cel ograniczone do 1 000 000 000, aby uniknąć przepełnień liczb.

## Sterowanie
Menu: D-pad, A. Setup: góra/dół pole, lewo/prawo wartość, A seed.
Seed: lewo/prawo heks, góra/dół zmiana, X random, A start, B wstecz.
Blind select: A. Gra: lewo/prawo karta, A zaznacz, X discard, Y play,
B sortuj wg koloru/rangi, START pauza (tylko poza scoringiem).
Pauza: A/B/START wznów, X zapisz, Y zapisz i menu.
Po wygranym blindzie Y do sklepu. W Outpost góra/dół lub B zmienia zakładkę,
lewo/prawo wybór, A kupuje/sprzedaje/otwiera/odbiera, X reroll, Y dalej.
Otwarty Cache trzeba rozstrzygnąć, zanim opuścisz sklep.
Po porażce Y nowa konfiguracja, B menu. Zwycięstwo A Endless, B save&menu.
Collection: D-pad przegląd, X Awards, Y Trace, B menu.
Trace: zapamiętaj sygnały, powtórz D-padem, A retry po pomyłce.

## VMU i kompatybilność
Nowy format 1.0: DLATR10A/B (run), DLPROF1A/B (profil), dwie naprzemienne kopie
każdego rodzaju z CRC i generacją, weryfikowane odczytem. Pierwszy wykryty VMU
z pamięcią; nie zmieniaj fizycznego VMU w trakcie sesji. v0.3 DLATRO3A/B nie
są nadpisywane i nie są importowane (zwiększone struktury i zmiana RNG/balansu).
Nowy run zastępuje aktywny zapis 1.0. Zapis checkpointu nie obejmuje animacji
w locie, tylko stabilny stan. Zapis ręczny obejmuje też bieżącą selekcję.
Statystyki wygranych rejestrują osiągnięcie misji, skończone runy obejmują
porażkę lub koniec Endless, dlatego liczniki nie muszą od razu się sumować.
Najpierw testuj na kopii pliku VMU. Pełny VMU lub błąd zapisu może pozostawić
poprzedni checkpoint. Gra działa bez VMU, ale save&menu wymaga udanego zapisu.
Limit dwustanowego zapisu: nie chroni przed uszkodzeniem całej pamięci.
Profile nie mają selektora slotu, a miniaplikacja VMU offline i Jump Pack
nie zostały wdrożone w tej wersji.

## Asset pipeline
```bash
python3 tools/build_assets.py --check
python3 tools/build_audio.py
```
Pillow dla grafik, numpy dla audio. Zwykła kompilacja używa dołączonych .dt/.pcm,
bez Pythona. Oryginalne wejściowe atlasy wymagane przez pipeline są w ZIP.
`previews_v10` to rekonstrukcja z host trace (nie screenshoty Flycast); obrót
tekstur w preview jest tylko przybliżony.
