# SMTPS przez Ethernet

W menu **Skrzynki e-mail** (`/maskimail`) wpisz adres IPv4 serwera i jego
nazwę DNS, np. `smtp.poczta.onet.pl` lub `poczta.interia.pl`.
Adres IP trzeba uaktualnić ręcznie, jeżeli operator go zmieni.
Wpisz adres nadawcy jako login, hasło aplikacji i odbiorcę nr 1.
Puste pole hasła zachowuje poprzednią wartość. Panel konfiguracyjny używa
HTTP i GET. Zmieniaj hasło w odizolowanej sieci i pamiętaj, że adres URL
może pozostać w historii przeglądarki.

Wybierz LAN, port 465 i zapisz. Sprawdź datę i godzinę urządzenia
(czas polski), potem wybierz **Wyslij test SMTPS** oraz **Podglad Sesji SMTP**.
Widok `/sesjaSMTP.txt` zawiera ostatnią sesję w RAM. Odśwież go po teście.
Kod 535 oznacza odrzucenie logowania, 54 błąd okresu ważności certyfikatu,
56 niezgodność nazwy i 62 brak zaufanego wystawcy. Odpowiedź 250 po treści
potwierdza przyjęcie przez serwer. Doręczenie do skrzynki sprawdź osobno.

Port 465 uruchamia wyłącznie implicit TLS 1.2 przez ENC28J60.
Wysyłka na innych portach jest wyłączona. SMTP bez TLS i STARTTLS nie są obsługiwane.
Obsługiwane są AUTH LOGIN, ECDHE z RSA lub ECDSA, AES128-GCM i SHA256,
podpisy SHA256/SHA384 oraz zaufane ISRG Root X1 i DigiCert Global Root G2.
Bufor 837 B wymaga krótkich rekordów TLS. Inny serwer lub zmieniony
łańcuch certyfikatów może wymagać aktualizacji oprogramowania.
Na czas wysyłki STM32 przerywa pomiar analizatora IR. Ponownie uruchom
nasłuch po sesji. Rotacja odczytuje własne ramki z FLASH.

## Kompilacja i testy

Uruchom `bash IR/ir_build.sh` w katalogu projektu. Wymaga GNU Arm,
newlib nano, hostowego GCC, tar, xz i Python 3. Skrypt buduje dołączone
źródła BearSSL 0.6 z pakietu Debian bearssl 0.6+dfsg.1 oraz generuje
prywatny losowy materiał startowy TLS. Dla każdej płytki wykonaj osobną
kompilację. Nie publikuj plików wynikowych ani seed.inc. Projekt IDE
nie wykonuje tych dodatkowych kroków.

Skrypt stack.py dotyczy tylko tej wersji BearSSL. Kod kryptograficzny
wykonuje się synchronicznie w głównej pętli. Wykorzystuje bajty 640–3499
bufora Ethernet podczas weryfikacji. Nie uruchamiaj drugiego klienta,
DMA ani obsługi pakietów z przerwania w tym samym obszarze. Ograniczenie
okna TCP do 536 B i kontrola długości pakietu chronią ten obszar.
Po zakończeniu weryfikacji certyfikatu jego pamięć służy do przygotowania
fragmentów wiadomości. Renegocjacja TLS jest wyłączona.

Test `python3 tests/smtps.py` używa lokalnego OpenSSL, GCC i make.
Test `node tests/gzip.js /ścieżka/do/fw.bin` wymaga Chromium i Playwright.
Przed wdrożeniem sprawdź na płytce z wyłączonym Wi-Fi poprawność czasu,
testową wysyłkę, odbiór wiadomości, cykl rotacji, alarm i powrót analizatora.
Zmierz maksymalne zajęcie stosu na urządzeniu przy aktywnych przerwaniach.

## HEX testowy

Plik `Sandwitch-IR.hex` służy wyłącznie do prób z fikcyjnymi danymi. Jego ziarno TLS jest dostępne w repozytorium. Do pracy z prawdziwym kontem użyj osobnej, prywatnej kompilacji.
