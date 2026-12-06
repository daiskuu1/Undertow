# Dom opieki „Przystań”

Główna mapa to `/Game/Maps/L_CareHome`. Jeśli pracujesz bezpośrednio w edytorze, uzgodnij zapis mapy z osobą, która uruchamia `Scripts/Editor/build_carehome.py`. Skrypt odbudowuje scenę z zapisanych współrzędnych.

## Przejście w edytorze

1. Uruchom grę przez **GRAJ**. Sprawdź wejście z werandy do korytarza i do pokoju 31 w obu kierunkach. Krawędzie podłogi w progu powinny być na tej samej wysokości.
2. Podejdź do rekwizytów i sprawdź **E**. Po odłożeniu kartki ruch ma wrócić. Patrząc na rekwizyt przez ścianę, nie powinno być podpowiedzi.
3. Przejdź do dyżurki, jadalni i dalszego skrzydła z wyłączonym światłem i drugi raz z włączoną zapalniczką lub lampą. Zapisz miejsca, w których widać pustkę, nakładające się ściany albo w których postać zahacza o framugę.
4. Sprawdź pauzę, powrót z pauzy i rozglądanie w pełnym ekranie. Po rozpoczęciu rozgrywki porusz myszą od razu, bez przytrzymywania przycisku.
5. Przy zgłoszeniu podaj pomieszczenie, kierunek patrzenia, wersję commita i ujęcie z gry. Zgłoszenie jest dużo łatwiejsze do powtórzenia z tymi czterema informacjami.

## Trasa fabularna

- W ogrodzie jest klucz do rozdzielni. Rozdzielnia łączy hol z placem dostaw i archiwum. Za placem jest wejście do pralni.
- Po rozwiązaniu zadania w pralni otwiera się hydroterapia. Łącznik przy szafkach wraca do korytarza za jadalnią.
- Boczne przejście przy zachodnim murze ogrodu prowadzi do szklarni. Za szklarnią ścieżka w lesie wraca do fotela.
- Sprawdź każdy próg po dodaniu mebli lub gruzu. Przy wejściu do jadalni pianino zostawia środek przejścia wolny.

## Znaczniki w Unreal

Dodaj każdy znacznik jako `TargetPoint` z odpowiednim polem **Actor Tags**. Ustaw punkt w widocznym miejscu przy rekwizycie, tak żeby można było dosięgnąć go z przejścia.

| Actor Tag | Miejsce lub zastosowanie |
| --- | --- |
| `UT_Care_Chart` | Karta dyżuru w dyżurce |
| `UT_Care_Letter` | Kartka w pokoju 31 |
| `UT_Care_Tape` | Kaseta na zapleczu jadalni |
| `UT_Care_Return` | Fotel na końcu trasy |
| `UT_Care_Quiet` | Opcjonalne miejsce przy świetle, w którym postać się uspokaja |
| `UT_Care_Cue` | Opcjonalne miejsce na pojedynczy dźwięk z pomieszczenia |
| `UT_Care_Garden`, `UT_Care_Ledger` | Opcjonalna tabliczka w ogrodzie i księga odwiedzin w holu |
| `UT_Care_EchoLedger` | Powtórzona księga w głębi budynku |
| `UT_Care_ChairMorning` | Pozycja i kierunek kamery na wysokości oczu siedzącej postaci |
| `UT_Care_DayOnly`, `UT_Care_NightOnly` | Rekwizyty i światła, których widoczność zmienia się przy porannym ujęciu |
| `UT_Care_Repeat`, `UT_Care_Alter` | Opcjonalny rekwizyt, który pojawia się albo znika poza polem widzenia |
| `UT_Care_Threshold`, `UT_Care_ThresholdExit` | Opcjonalne przejście. Oba punkty na wysokości środka kapsuły gracza. Wejście wskaż w kierunku ruchu. |

Nowe nagrania dopisz do [listy dźwięków i licencji](../Audio/Raw/SOURCES.md). Przy nowych światłach sprawdź w zwykłym uruchomieniu, czy mapa nie zgłasza potrzeby przebudowy oświetlenia.
