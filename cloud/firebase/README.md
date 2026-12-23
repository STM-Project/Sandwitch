# Sandwitch Firebase

Wariant bazuje na firmware UI42. Sandwitch łączy się przez Ethernet bezpośrednio
z Firebase Authentication i Realtime Database. Korzysta z własnego konta
Email/Password. Konto panelu jest osobne.

## Konfiguracja bazy

W projekcie Firebase użyj Realtime Database w trybie zablokowanym i aktywuj
Email/Password. Przed wklejeniem reguł sprawdź, czy baza nie zawiera innych
aplikacji korzystających z dotychczasowych reguł.

W konsoli, jako administrator, wpisz mapowanie przypisań. Wartości w ostrych
nawiasach zastąp odpowiednimi UID użytkowników Firebase Authentication.

```json
{
  "deviceAccess": {
    "SANDWITCH001": {
      "writer": "<UID konta urządzenia>",
      "readers": {
        "<UID konta panelu>": true
      }
    }
  }
}
```

Obiekt dodaj pod ścieżką `/deviceAccess/SANDWITCH001`. Zachowaj istniejące
dane pod `/devices`. Następnie opublikuj `database.rules.json` w sekcji Rules.
Reguły przypisują odczyt stanu i zapis poleceń kontom w `readers`, a zapis stanu
i odczyt poleceń kontu `writer`. Dostęp anonimowy pozostaje zablokowany.

## Sandwitch i panel

1. Wgraj HEX wariantu Firebase i otwórz **Menu → Firebase** albo
   `http://ADRES-SANDWITCHA/firebase`.
2. Wpisz dokładny URL z ekranu Realtime Database, ID urządzenia, publiczny
   Web API key aplikacji, e-mail i hasło konta urządzenia oraz DNS.
   Formularz przyjmuje hasła ASCII od 1 do 45 znaków, bez spacji,
   przecinka, cudzysłowu i ukośnika odwrotnego. Dane wpisz na zaufanym LAN.
3. Zaznacz **Włącz Firebase**. Pole **Zezwól na sterowanie z Firebase**
   włącza zdalne polecenia. W stanie odczytowym Sandwitch wysyła pomiary
   bez odpytywania ścieżki poleceń.
4. Otwórz `Panel.html` w przeglądarce z dostępem do Internetu. Wpisz ten sam
   adres bazy, Web API key i ID urządzenia oraz dane konta panelu. SDK Firebase
   jest pobierane z oficjalnego CDN.
5. Ustawienia kilku portów wysyłasz jednocześnie przez **Steruj → Wyślij**.
   Czerwony komunikat znika po odebraniu raportu ze zgodnym potwierdzeniem.

Firmware zapisuje raport w `/devices/<ID>/state`. Każdy port zajmuje jeden
wiersz w polu `ports`, z typem portu, nazwami, odczytami i stanem alarmu.
Sterowanie przekazuje polecenie przez `/devices/<ID>/command`. Przed pierwszym
użyciem zdalnych poleceń sprawdź datę i godzinę RTC Sandwitcha.

Panel zbiera historię wykresu od otwarcia karty. Ustawiony okres jest odstępem
między próbami. Czas operacji zależy od rzeczywistych połączeń TLS i Firebase.
