# Analizator IR

Otwórz `/ir` z menu urządzenia przez Ethernet lub Wi-Fi. Użyj danych logowania panelu.
Otwarcie strony nie włącza nasłuchu. Użyj „Włącz nasłuch” po podłączeniu TSOP. Lista wyjść pobiera się automatycznie. Po zmianie konfiguracji kliknij „Odśwież”. Bez odbiornika możesz wczytać lub wkleić RAW. Do odtwarzania wybierz port skonfigurowany jako „Sterowanie IR”. Numery PWM 1–3
i OC 1–4 odpowiadają istniejącej tablicy t_ir. Odbiornik TSOP1738 jest na PB2.

Przytrzymanie klawisza może generować wiele ramek. Do porównania naciśnij ten
sam przycisk pięć razy z przerwami powyżej 300 ms. Analizator łączy powtórzenia
odległe o mniej niż 280 ms. Numery bitów liczy od 1 w kolejności transmisji.
RC5 i RC6 (tryb 0) mają także oznaczoną pozycję Toggle. Dekodowanie rozpoznaje
strukturę czasową i pokazuje bity, nie sprawdza poprawności komendy urządzenia.

Przeciągaj wykres albo użyj suwaka. Kółko myszy powiększa wokół kursora.
Zapis korzysta z localStorage osobno dla każdego adresu urządzenia. Do przenoszenia
ramek między adresami użyj Kopiuj RAW i Wklej RAW. Nośną wybierz oddzielnie.
Brak potwierdzonego zestawu MagentaTV. Można zarejestrować przyciski pilota IR
i zapisać je pod nazwą modelu i funkcji.

Pomiar obejmuje 3–151 czasów od 60 µs do 12999 µs. Przerwa 13 ms zamyka ramkę.
Odtworzenie wysyła jedną ramkę do 150 ms z włączonymi przerwaniami, zajmując
na ten czas pętlę główną. Autotest wymaga optycznego sprzężenia diody z TSOP.
Porównuje liczbę stanów i czasy z tolerancją 25% + 100 µs. Nie mierzy nośnej.
Po pięciu sekundach bez zapytań ustaje nasłuch. Interfejs HTTP stosuj w zaufanej sieci.

## Budowanie i sprawdzenie

Z katalogu głównego uruchom `node IR/ir_test.js` oraz `node IR/ir_browser_test.js`
(Playwright, Chromium w /usr/bin). Test przeglądarkowy symuluje odpowiedzi HTTP.
Po zmianie JavaScript wykonaj
`python3 IR/ir_pack.py`, następnie `bash IR/ir_build.sh` (GNU Arm 14, newlib nano).
Pierwszy wiersz wskazuje katalog z fw.elf i fw.hex.

Sandwitch-IR-ESP-1122334455667788.bin zawiera nagłówek 2048 B do zdalnej aktualizacji urządzenia o tym numerze seryjnym.
Sandwitch-IR.hex to testowa wersja UI19 z TLS (zobacz TLS/README.md) przeznaczona dla STM32F103VE z istniejącym bootloaderem.
Adresy są zakodowane w HEX. Nie kasuj całej pamięci. Zachowaj bootloader poniżej
0x0800A000 oraz strony IR i danych od 0x08070000. Przed instalacją wykonaj kopię.
Po zapisie sprawdź weryfikację ST-LINK, dostęp przez oba interfejsy, pięć naciśnięć,
test optyczny i przełączanie czasu Ethernet → Wi-Fi → GSM → RTC na urządzeniu.
