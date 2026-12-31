# Statyczne zasoby HTTP

Generator wymaga Zopfli. Zainstaluj zależności w środowisku Pythona poleceniem
`python3 -m pip install -r tools/requirements.txt`. Bez Zopfli generator zatrzyma się,
aby kolejne kompilacje zachowały ten sam poziom kompresji.

Strona `/load` powstaje z `tools/upload.html` i limitu `_Obraz_Size` z `Inc/define.h`.
Strona `/obraz` powstaje z `tools/map.html` i pobiera PNG oraz pozycje czujników
z `/mapdata` przez LAN lub Wi-Fi. Sterownik przesyła JSON fragmentami.

Przed kompilacją w IDE uruchom z katalogu projektu `python3 tools/build_gzip.py`
(Python 3 i kompilator hosta `cc`). Skrypt `bash IR/ir_build.sh` robi to automatycznie.
W repozytorium jest też gotowy `Inc/http_assets.inc`.

Główny skrypt powstaje z `Inc/http_ui_src.inc` i dołączonych szablonów.
Po edycji formularzy uruchom wcześniej `python3 tools/build_forms.py`.
Wykresy i obie strony IR pochodzą bezpośrednio z `tools/plots.js`,
`IR/ir_ui.js` i `IR/ir_ac.html`. Przy zmianie skryptów przechowywanych
długoterminowo w cache zwiększ HTTP_UI_VERSION w Inc/ui_version.h.

Strony konfiguracji Firebase i Modbus pochodzą z `tools/firebase.html` i
`tools/modbus.html`.

Te odpowiedzi wymagają klienta obsługującego gzip. Dynamiczne
odpowiedzi i API pozostają tekstowe. Przy użyciu curl dodaj --compressed.

Testy z katalogu projektu

    python3 tests/gzip_transport.py
    node tests/gzip.js /ścieżka/fw.bin
    node IR/ir_ac_test.js /ścieżka/fw.bin

Pierwszy test symuluje wysyłanie danych do UART i okna Ethernet.
Drugi udostępnia odpowiedzi z BIN przeglądarce Chromium. Opcjonalny drugi
plik BIN ze starszej wersji pozwala sprawdzić zgodność zawartości.
Na urządzeniu sprawdź przez oba interfejsy odświeżanie panelu, wykresy,
Analizator IR i Klimatyzację IR z pustą pamięcią podręczną.
