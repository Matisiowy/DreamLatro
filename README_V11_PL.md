# DreamLatro 1.1 Deluxe — aktualizacja Signal Edition

Kompletny projekt źródłowy, zbudowany na 1.0. Nie wymaga nakładania na 1.0.
Zawiera gotowe tekstury PowerVR, SFX i 8-sekundowy debug loop z Americano.
Pełna muzyka nie jest wbudowana w ELF ani dostarczana w ZIP projektu:
użyj swojego archiwum CHILL - Lofi Jazz.zip (23 osobne ZIP-y).

## mikosos-dev (192.168.10.75)

W PowerShell na Windows, NIE w terminalu SSH:

    scp "$env:USERPROFILE\Downloads\DreamLatro-v1.1-Deluxe.zip" root@192.168.10.75:/tmp/
    scp "$env:USERPROFILE\Downloads\CHILL - Lofi Jazz.zip" root@192.168.10.75:/tmp/
    ssh root@192.168.10.75

Na mikosos-dev:

    mkdir -p /opt/dreamlatro-v11
    unzip -o /tmp/DreamLatro-v1.1-Deluxe.zip -d /opt/dreamlatro-v11
    cd /opt/dreamlatro-v11
    bash build_mikosos.sh

Dostaniesz dreamlatro.elf (symbole debug) oraz dreamlatro-lite.elf
(usunięte symbole debug, te same funkcje, grafiki i krótki soundtrack).
ELF zawiera tylko 8 s muzyki PCM stereo zamiast 23 pełnych utworów.
Przy braku płyty gra używa tego loopa. Można wyciszyć go w Options.

## CDI z pełną muzyką

Jeśli narzędzia są dostępne, wystarczy:

    cd /opt/dreamlatro-v11
    bash build_disc.sh "/tmp/CHILL - Lofi Jazz.zip"

Jeśli brak narzędzi na Debianie:

    apt update
    apt install -y ffmpeg git meson ninja-build build-essential pkg-config libisofs-dev
    git clone https://gitlab.com/simulant/mkdcdisc.git /opt/mkdcdisc
    meson setup /opt/mkdcdisc/builddir /opt/mkdcdisc
    meson compile -C /opt/mkdcdisc/builddir
    export PATH="/opt/mkdcdisc/builddir:$PATH"
    cd /opt/dreamlatro-v11
    bash build_disc.sh "/tmp/CHILL - Lofi Jazz.zip"

Jeśli /opt/mkdcdisc już istnieje, pomiń git clone i wykorzystaj istniejący build.
Jeżeli masz tylko RAR, rozpakuj zewnętrzne RAR do folderu i spakuj
23 wewnętrzne ZIP-y jako ZIP. Skrypt nie wymaga plików MIDI.
Uwaga: konwersja wymaga ok. 1 GiB wolnego miejsca w /tmp i /opt,
a tworzenie CDI dodatkowego miejsca (zalecane razem 2 GiB).

## Pobranie na Windows (PowerShell)

    scp root@192.168.10.75:/opt/dreamlatro-v11/dreamlatro-lite.elf "$env:USERPROFILE\Downloads\dreamlatro-v11-lite.elf"
    scp root@192.168.10.75:/opt/dreamlatro-v11/dreamlatro.cdi "$env:USERPROFILE\Downloads\dreamlatro-v11.cdi"

Otwórz CDI w Flycast, żeby słuchać pełnej muzyki.
ELF jest przeznaczony do szybkich testów rozgrywki.
Nie uruchamiaj scp z cytowanym $env:USERPROFILE w sesji SSH na Linuksie.

## Audio
- 23 utwory stereo PCM16 22050 Hz, 377.5 MiB po konwersji.
- /cd/music/01.pcm ... /cd/music/23.pcm, sekwencyjnie w pętli.
- Dedykowany wątek odczytu CD i osobny wątek polling AICA;
  256 KiB ring buffer (~2.97 s PCM), bufor AICA, prefill 96 KiB.
  Odczyt pliku nie zachodzi w callbacku AICA.
- SFX kolejka do wątku audio, ustawienia głośności bez bezpośredniego
  dostępu do AICA z pętli gry. Błąd inicjalizacji wątku: powrót do
  starego pollingu w pętli gry. W takim przypadku możliwy stutter.
- Przy braku płyty debug loop. Przy niedopełnieniu ring buffer
  cisza zamiast starej zawartości; licznik underruns w Jukebox.
- Wyświetlany tytuł to aktualnie buforowany utwór, może zmienić się
  kilka sekund przed końcem poprzedniego utworu. Manualny skip czyści
  ring i buforuje kolejny track (AICA może jeszcze zagrać poprzedni bufor).
- Pełny soundtrack konwertowany z dostarczonego archiwum, bez portów MP3.
- Źródło i licencja: MUSIC_LICENSE.txt.

## Nowe menu pauzy (START między rozliczeniami)
LEFT/RIGHT: zakładki; B/START: wznowienie.
- PAUSE: A resume, X zapis VMU, Y zapis i menu.
- DECK: karty pozostałe w stosie doboru (nie pokazuje kolejności).
- JOKERS: góra/dół wybór; A przesunięcie w lewo, X w prawo; Y zapis.
  Kolejność Jokerów uwzględniana przy autosave po wznowieniu.
- JUKEBOX: A/dół kolejny; X/góra poprzedni; stan streamu, tytuł i underruns.
- SETTINGS: góra/dół opcja; A zmienia x1/x2/x4 scoring albo screen shake.
  Te dwie opcje są sesyjne (nie są dopisywane do formatu zapisu).
- VMU LCD odzwierciedla każdą zakładkę.
- Tło reaguje na uzyskany wynik i wygraną, ulepszona ranga kart ma
  błękitne zabarwienie, cache dostaje dodatkowy efekt.

## Kompatybilność
Nie zmieniono struktury Game / RunSave / Profile, identyfikatorów slotów
VMU ani logiki gry i punktacji. Zapis 1.0 powinien działać w 1.1;
test kodera/dekodera i regresji wykonano na hoście. Przed testem
skopiuj pliki VMU Flycast. Prawdziwy odczyt starego save w Flycast
i na VMU nie został tu wykonany. Przy osobnych VMU per game w Flycast
CDI i ELF mogą otrzymać różne wirtualne karty.

## Testy
    bash tests/run_host.sh
    bash tests/run_thread_audio.sh
    python3 tests/check_assets.py

Testy hosta nie są emulatorem KOS. Nie mamy w tej przestrzeni
sh-elf-gcc, mkdcdisc, Flycast ani konsoli, więc ELF/CDI powstają na
mikosos-dev, a wydajność i rzeczywisty brak stutter trzeba sprawdzić tam.
W pierwszej kolejności: start CDI, wejście do runu, ręczny zapis,
autosave po blindzie, zakup w sklepie, zmiana tracka, Continue.
Jeśli pojawiają się przerwy, sprawdź stan i licznik underruns w Jukebox.
Nie dodano oddzielnych profili graczy, Jump Pack, pełnego VMU managera,
CRT ani nowych mechanik kart. Istniejące funkcje v1.0 zostają.
