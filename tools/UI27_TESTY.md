# Sandwitch UI27 — wyniki testów i plan sprawdzenia na płytce

Wersja do prób na stanowisku z STM32F103VE. Punktem odniesienia był UI26 z rewizji `5d1adf3`. Zestaw 25 testów na komputerze zakończył się pomyślnie. Obejmuje funkcje z kodu C z symulowanymi urządzeniami, lokalny serwer TLS, testy JavaScript i Chromium oraz kontrolę obrazu dla ARM. Część testów C korzysta z AddressSanitizer i UndefinedBehaviorSanitizer.

Nie było dostępu do płytki, ST-LINK ani urządzeń wykonawczych. Nie wykonano długotrwałej próby na STM32. Nie ma jeszcze potwierdzenia, że przyczyna wszystkich resetów została usunięta. Szczególnie ważna jest próba równoczesnej pracy portów, sieci, rejestratora i poczty.

## Wynik kompilacji

| Pamięć w bajtach | UI26 | UI27 | Przyrost wolnego miejsca |
|---|---:|---:|---:|
| Zajęte przez obraz aplikacji w FLASH | 411 536 | 383 672 | |
| Wolne w 408 KiB dla aplikacji | 6 256 | **34 120** | **27 864** |
| RAM razem z rezerwami linkera | 63 264 | 59 768 | |
| Wolne w 64 KiB po rezerwach | 2 272 | **5 768** | **3 496** |

* W UI27 sekcje danych zajmują 88 B, BSS 58 132 B i zapis przyczyny awarii 12 B. Linker rezerwuje 512 B na stertę i 1024 B na stos. Zapas 5768 B nie określa najmniejszej ilości RAM podczas pracy. Maksymalne użycie stosu przy zagnieżdżonych przerwaniach wymaga pomiaru na płytce.
* Aplikacja zajmuje zakres od `0x0800A000` do `0x08067AB7` włącznie. Linker ogranicza aplikację do początku kodów IR pod `0x08070000`. Konfiguracja 12 012 B zaczyna się pod `0x08077000`. Zachowano mapę pinów, położenie tablicy wektorów i dotychczasowe obszary danych.
* Obraz UI26 z pliku repozytorium dał ten sam BIN co plik użyty do porównania. Dla UI27 sprawdzono sumy kontrolne Intel HEX, adresy, wskaźnik stosu, wektor resetu oraz zgodność danych HEX, BIN i ELF.
* Kompilator GNU Arm Embedded 14.2.1, opcja aplikacji `-Og`. W dzienniku kompilacji pozostało 985 wystąpień ostrzeżeń wobec 1071 w porównywanym UI26. Wiele powtarza się przy włączaniu tych samych nagłówków. Występują m.in. niejawne deklaracje funkcji, utrata kwalifikatora const oraz niepełne instrukcje return. Kompilacji w AC6 na Windows nie sprawdzano.

## Co się zmieniło

* Cztery rozmiary czcionek TFT korzystają ze słownika wierszy i długości powtórzeń. Dane fontów zmalały z 18 452 do 9546 B. Jedna kopia czterech fragmentów mapy zamiast dwóch zwolniła 4484 B. W gotowych obrazach porównano bajt po bajcie wszystkie cztery fragmenty mapy, stronę klimatyzacji, analizator oraz dwa główne skrypty JS. Ich zawartość jest zgodna z UI26.
* Usunięto rezerwację 1800 B na nieużywaną tablicę starszego sterownika IR w bieżącym profilu. Zmniejszono tablice próbek 12-bitowych i liczników pomocniczych, usunięto zbędne pola stanu połączeń, poprawiono podział pamięci retransmisji. Pozostawiono m.in. 10 000 B na UART Wi-Fi i generowanie stron, 8000 B na pocztę oraz 7296 B współdzielone przez BearSSL i analizator.
* Kontrole zakresów obejmują numery portów, wejścia bramek, formularze i odczyty pamięci. Przed poprawką funkcja logiki iterowała po ośmiu bramkach przy czterech dostępnych. Poprawiono osobne bity alarmowe wilgotności DHT. Odczyt EOL po błędzie ADC nie inicjuje nowego alarmu na podstawie nieważnej próbki.
* Ograniczono oczekiwanie na zajęty UART, odpowiedzi ESP i czujniki. Przeniesiono komunikat diagnostyczny z przerwania do pętli głównej. Podczas długiego oczekiwania na odpowiedź ESP obsługiwane są timery. Zachowano ustawienia niezależnego watchdoga i nie dodano animacji startowej.
* Obsługa LAN i Wi-Fi rozdziela dane formularzy, kolejne żądania i bufor generowania odpowiedzi. Poprawiono przypadek, w którym po podziale ostatniego pola zapisu w TCP pozostawała końcówka żądania. Poprawiono też zakończenie wysyłania mapy PNG przy wielokrotności 680 bajtów i odrzucanie niekompletnych fragmentów.
* W trakcie SMTPS analizator oddaje bufor i nie przyjmuje nowych operacji. Po wznowieniu nie odczytuje poprzedniej ramki z pamięci TLS. Autonomiczne nadawanie zaprogramowanych kodów IR pozostaje odrębne. Nie zmieniano certyfikatów ani sposobu weryfikacji serwera BearSSL.

## Co faktycznie sprawdzono

| Obszar | Zakres prób na komputerze | Testy |
|---|---|---|
| Zegar i źródła czasu | Ethernet → Wi-Fi → GSM → RTC, ponowienie po godzinie, brak odpowiedzi, powrót sieci, opóźnione odpowiedzi, przepełnienie licznika czasu, zmiana czasu i lata przestępne | clock, controls |
| Timery i termostaty | 13 kanałów, cztery pary ON/OFF, dni tygodnia, brak poprawnej daty, histereza, zwłoka i utrata pomiaru, wybór temperatury lub wilgotności | controls |
| Rotacja | Zapis ustawień, mieszane wyjścia przekaźnikowe i IR, północ, ponowny start, alarm, pomijanie etapów i praca dobowa | rotation |
| Porty, wejścia i bramki | Full i Micro, 30 zestawów bramek, 18 wejść stykowych, 14 EOL, cztery liczniki impulsów, trzy PWM, konflikty TIM3/TIM4 | micro, io, http_forms |
| Czujniki | DS18B20 i CRC, DHT22 i przerwany odczyt, rozdzielenie wilgotności od temperatury, Pt1000, napięcie 0–10 V, błędy ADC, obie tabele po 100 pozycji i odczyt zwrotny | measurements, power |
| Ethernet | Kolejkowanie HTTP, długość pakietów, potwierdzenia, logowanie, retransmisja, formularz 33 portów dzielony w kolejnych miejscach, następne żądanie, kontrola danych SMTP | http_queue, lan_boundaries |
| ESP07 i przerwania | Odbiór UART/DMA, błędy, skan sieci, adres IP, fragmenty formularzy, timeouty, przekierowania, odświeżanie timerów i symulacja flag resetu | wifi, http_forms |
| Panel HTTP | Chromium, przełączanie Full/Micro, przyciski ON/OFF, formularz poczty, rotacja, dane binarne GZIP, szablony. Upload mapy przez LAN z danymi z Chromium, rozmiary graniczne, błąd fragmentu, przejście przez sektor 4 KiB | gzip_transport, gzip.js, micro, map |
| GSM i powiadomienia | Nagłówek modemu Fibocom, komendy SMS, przełączanie i sterowanie czasowe, odbiorcy, alarmy i treść raportów. Długie listy mogą zostać skrócone, aby zmieścić się w SMS | gsm, controls, report |
| SMTPS po LAN | Lokalna sesja z BearSSL i serwerem testowym, prawidłowy i inny host, certyfikaty RSA i EC, odrzucenie logowania, raporty i granice treści. Nie wysyłano poczty na zewnętrzne konta | smtps, smtps_host |
| Rejestrator i pamięć SPI | Odczyt zdarzeń, logów GSM i SMTP, fragmenty na granicy buforów, próbki TXT i CSV, ostatnia strona i sektor w symulacji AT25SF | recorder, report, map |
| IR i klimatyzacja | Nauka TSOP do 14 miejsc ON/OFF, długie ramki, przerwanie nauki, szum, odtwarzanie, współpraca z SMTPS, wektory dekoderów i Toggle, RAW, symulowany TX/RX, lista 78 marek i 65 protokołów. Test Hitachi obejmuje 853 odcinki. Próba pracy z cache celowo blokuje pobieranie biblioteki | ir_flash, ir_learn, ir_concurrency, ir_test.js, ir_browser_test.js, ir_ac_test.js |
| TFT | Porównanie 317 glifów w czterech rozmiarach, okien adresowania i kolejności pikseli | fonts |
| Zasilanie i ustawienia | Symulacja pełnego i częściowego zapisu, uszkodzenia operacji HAL, pustej pamięci, resetu fabrycznego, sekwencji przy uruchomieniu i odtwarzania 13 wyjść | power |

## Ograniczenia i decyzje przed wdrożeniem

1. **Sygnalizacja czujnika**. Ustawienie jest zapisywane. Kod sterujący przekaźnikiem w `SygnalizacjaPK_dla_temp()` był zakomentowany w UI26. Pozostawiono go nieaktywnym, bo samoczynne włączenie mogłoby przełączyć istniejące obciążenia. Termostaty i rotacja mają odrębne procedury.
2. **Hasła w SMS**. Istniejące odpowiedzi dotyczące Wi-Fi STA i AP mogą zawierać hasła. Nie zmieniono zgodności poleceń ani autoryzacji SMS. Przed użyciem u klienta należy ograniczyć dostęp do poleceń i zrezygnować z odsyłania haseł. Panel używa HTTP, więc dostęp powinien być ograniczony do zaufanej sieci.
3. **Timery i zaniki zasilania**. Timer porównuje dokładną sekundę. Przy zatrzymaniu pętli z innego powodu na ponad sekundę nadal możliwe jest pominięcie zdarzenia. Zapis konfiguracji lub mapy nie jest transakcyjny. Odłączenie zasilania w trakcie kasowania może uszkodzić zapis. Utrata pomiaru termostatu wstrzymuje oczekującą zmianę i pozostawia dotychczasowy stan wyjścia.
4. **Kalibracja**. Zachowano starsze kodowanie ujemnych nastaw w `wartTemp()`. Różni się o jedną jednostkę 1/16 °C od standardowego uzupełnienia do dwóch. Nie przeliczano zapisanych progów. Należy porównać ujemne nastawy i odczyty z wzorcem.
5. **Profil sprzętowy**. Przełącznik `_LoRa` jest wyłączony w bieżącej konfiguracji. `NRF_Start/Stop` nie mają aktywnych operacji. Ścieżka Modbus TCP jest zakomentowana. Nie uruchamiano tych interfejsów. Nie sprawdzono działania zdalnej aktualizacji w osobnym bootloaderze, połączeń operatora GSM/GPRS, rzeczywistych usług pocztowych, fizycznych czujników, przycisków, brzęczyka, peryferiów ani instalacji u klienta.

## Bezpieczna próba na urządzeniu

1. Na stanowisku odłącz obciążenia wykonawcze. Wykonaj kopię FLASH i zachowaj działający obraz UI26. Sprawdź model STM32F103VE, istniejący bootloader i adres startu aplikacji. Jeśli pamięć jest zabezpieczona, nie zdejmuj zabezpieczeń do odczytu, ponieważ może to spowodować kasowanie.
2. W STM32CubeProgrammer otwórz HEX dla ST-LINK. Pozostaw adresy z pliku i zaznacz weryfikację. Nie używaj Full Chip Erase. Po restarcie sprawdź numer UI27, stan wyjść, konfigurację i zapisane kody IR.
3. Otwórz `/diag` przez LAN i Wi-Fi. Zapisz wynik po uruchomieniu oraz bezpośrednio po ewentualnym restarcie, zanim ponownie odłączysz zasilanie. `uptime_ms` pokazuje czas pracy. `IWDG` i `WWDG` wskazują watchdoga, `SW` reset programowy, `POR` zasilanie, `PIN` linię resetu. Flagi mogą się nakładać. `CFSR` i `HFSR` zależą od zachowania RAM i bootloadera. Wynik zerowy nie wyklucza awarii.
4. Włącz rejestrator, ustaw timer na testowym wyjściu, sprawdź termostat powyżej i poniżej progu, utratę czujnika i rotację dwóch kanałów. Porównaj stan elektryczny z LCD oraz HTTP. Przetestuj kody IR nauczone z pilota i skopiowane z analizatora, także po restarcie.
5. Przez co najmniej dobę obserwuj pracę z dwoma przeglądarkami, zmianami stron, zapisem ustawień, wykresami, eksportem i powiadomieniami. Sprawdź zachowanie przy braku odpowiedzi ESP, odłączeniu kabla, przywróceniu sieci, utracie GSM i ponownej synchronizacji czasu. Podczas prób SMTPS sprawdź zawieszenie analizatora, działanie rotacji i powrót odbioru IR po zakończeniu.
6. Zmierz napięcie 3,3 V przy transmisji Wi-Fi i GSM, linię NRST i rzeczywiste użycie stosu. Porównaj czas impulsów, nośną IR, częstotliwość PWM, liczniki i wskazania czujników z przyrządami. Przed podłączeniem obciążeń wyklucz nieplanowane przełączenia, utratę nastaw, pominięte zdarzenia i resety.

## Powtarzanie testów

Z głównego katalogu repozytorium uruchom `bash IR/ir_build.sh`, a następnie `bash tests/run.sh KATALOG_WYNIKOW`. Jako argument podaj katalog wypisany przez skrypt kompilacji, zawierający fw.elf, fw.bin i fw.hex. Potrzebne są kompilatory ARM i hosta, Python 3, OpenSSL, make, Node.js, Playwright, Chromium i dostęp do zewnętrznej biblioteki klimatyzacji dla pierwszego pobrania. Po zmianie źródłowych fontów wykonaj `python3 tools/build_fonts.py`. Kolejna kompilacja generuje nową wartość losową dla TLS i może dać inną sumę pliku.
