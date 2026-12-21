# Testy DreamLatro 1.0
Testy C wykonywane na hoście z mockami PowerVR, AICA, VMU.
Nie oznaczają wykonania kodu na SH-4 ani testu rzeczywistego sprzętu.

- PASS: 296 klatek, maks. 429 quadów, 2 883 584 B szczytowej alokacji
  tekstur (~2,75 MiB); model alokacji zgłasza 0 wycieków.
- PASS: pięć tekstur DcTx, pełne porównanie pikseli ARGB4444, 99 regionów
  atlasu UI, 30 menu, 50 Jokerów, 52 karty; deterministyczny pipeline.
- PASS: 32 kombinacje Origin i trudności, 120 wymuszonych cykli recyklingu
  talii bez duplikatów kart w ręce.
- PASS: ścieżki scoringu wszystkich 50 Jokerów, 8 bossów, predykcja i animowane
  naliczanie zgodne z wynikiem, granica punktów, sklep, sprzedaż, mastery, supply,
  reroll, cache i blokada opuszczenia otwartego cache.
- PASS: deterministyczność seedów, rozdzielne RNG, serializacja checkpointu,
  powrót do poprzedniego zapisu po błędzie, fallback CRC, zapis terminalny.
- PASS: zapis kolekcji i profilu do symulowanej pamięci, idempotentne
  zliczanie wygranej, misja/endless, gra Trace i rekord po re-init profilu.
- PASS: 19 efektów audio, 29 wywołań, 270 polli, 1 dokładne zawinięcie
  strumienia playlisty w mocku.
- Symulacja 16 seedów Cruise: prosty algorytm maksymalizujący bieżący wynik,
  z heurystyką zakupu i discardu, wygrał misję 10/16, najwyższe ante 8.
  To nie jest playtest na żywo ani gwarancja zbalansowania wszystkich trybów.
- Testy ASan/UBSan: przechodzą; LeakSanitizer niedostępny w tym środowisku,
  wyłączony tylko jego moduł sprawdzania wycieków (model VRAM nadal sprawdza).

Uruchamianie:
```bash
bash tests/run_host.sh
python3 tests/check_assets.py
python3 tools/build_assets.py --check
ASAN_OPTIONS=detect_leaks=0 HOST_CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" bash tests/run_host.sh
```

NIEPRZETESTOWANE: kompilacja 1.0 na realnym KOS/SH-4, boot ELF/CDI,
fizyczny VMU (pełna pamięć, odłączenie podczas zapisu), czas zapisu i płynność
na konsoli, obraz PAL/NTSC/VGA, rzeczywiste audio, wielogodzinne runy.
Użytkownik potwierdził poprawną kompilację v0.3 na mikosos-dev; 1.0 wymaga
osobnego testu akceptacyjnego. Nie ma gwarancji zgodności ABI save w kolejnych
wersjach. Brak autonomicznej aplikacji VMU i Jump Pack.

Test na Flycast:
1. Nowy run, Origin, seed, blind, rozegraj kilka rąk i zakup Joker/upgrade.
2. START > X, Y, Continue; porównaj seed, pieniądze, karty, RNG i poziomy.
3. Zamknij Flycast, uruchom ponownie z tym samym VMU, sprawdź Continue.
4. Collection: odkryty Joker; X Awards; Y Trace, zagraj i sprawdź rekord.
5. Options: zmień muzykę/motyw, wróć, restart, porównaj ustawienia.
6. Sprawdź ekran VMU, boss, pełny VMU na testowej kopii i budowanie CDI.
