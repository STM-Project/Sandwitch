# Generatory klimatyzacji

Źródło [IRremoteESP8266 v2.9.0](https://github.com/crankyoldgit/IRremoteESP8266/releases/tag/v2.9.0), LGPL 2.1, w upstream.tar.gz wraz z informacjami o autorach. Adapter i zmiany w katalogu na tej samej licencji. Budowa z tego katalogu przy użyciu Node 24 i WASI SDK 25

    WASI_SDK_PATH=/ścieżka/do/wasi-sdk bash build.sh

Skrypt dodaje rejestrację impulsów w IRsendTest, kompiluje WebAssembly i sprawdza generowanie ON i OFF dla wariantów IRac. York korzysta bezpośrednio z IRYorkAc i pola Power. Pakiet generators.json zawiera moduł, nazwy protokołów i katalog rodzin z SupportedProtocols.md. Modele są wskazówką dla całej rodziny. Nie każdy wariant rodziny pasuje do każdego urządzenia. Test nie potwierdza reakcji fizycznej klimatyzacji.
