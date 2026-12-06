# UNDERTOW

Budzisz się w domu opieki nad morzem. Na dyżurce nikogo nie ma, ale za ścianą słychać kroki. W pokoju 31 czeka kartka napisana do ciebie.

## Jak zagrać

Na Windows uruchom **Undertow.exe** i kliknij **GRAJ**.

**WASD** – ruch · **mysz** – rozglądanie · **Shift** – przyspiesz · **F** – zapalniczka lub lampa · **E** – użyj lub odłóż · **Q** – wstrzymaj oddech · **Esc** – pauza

W pauzie możesz wrócić do gry albo zacząć od początku.

## Jak odpalić projekt

1. Sklonuj repo po przyjęciu zaproszenia. W folderze projektu odpal `git lfs install` i `git lfs pull`.
2. Otwórz `Undertow.uproject` w Unreal Engine 5.8. Do kompilacji potrzebujesz Visual Studio Build Tools 2022 z C++, Windows SDK i .NET Framework 4.8 SDK.
3. Otwórz `/Game/Maps/L_CareHomeTitle` i wciśnij Play, żeby zobaczyć menu. `/Game/Maps/L_CareHome` odpala rozgrywkę od razu.

Skrypt [Build-Windows.ps1](Scripts/Build-Windows.ps1) pakuje grę na Windows. Podaj folder swojego Unreal Engine w parametrze `-EnginePath`.

## Praca nad grą

- [Mapa, testy i znaczniki](Docs/Tasks_Friend.md) · [Kierunek domu opieki](Docs/DESIGN_CareHome.md).
- [Dźwięki](Audio/Raw/SOURCES.md) · [tekstury](Blender/Building/Textures/SOURCES.md) · [modele i skrypty Blendera](Blender).
- Zrób pull przed pracą. Przed wspólną edycją mapy sprawdź jej blokadę LFS. Cache i paczki zostają lokalnie.


## Struktura projektu

- `L_CareHomeTitle` zawiera ujęcie werandy do animowanego menu. Graj otwiera `L_CareHome`.
- `build_carehome.py` składa mapę. `abandon_carehome.py` i `dress_models.py` dodają nocne rekwizyty, a `build_carehome_west_wing.py` i `build_carehome_campaign.py` budują skrzydła, przejścia i dalsze etapy historii.
- W `Source/Undertow` klasa `UndertowGameMode` uruchamia rozgrywkę. `UndertowCharacter` obsługuje ruch i interakcje, `UndertowCareHome` i `UndertowCareHomeStory.cpp` prowadzą historię i otwierają przejścia, a `UndertowHUD` wyświetla kartki, napisy i pauzę.
- `Content/CareHome` zawiera gotowe zasoby Unreal pobierane przez Git LFS. W `Blender`, `Audio/Raw` i `Art` są pliki źródłowe naszych modeli, dźwięków i grafiki. Ponowny import zestawu Poly Haven czyta katalog `UNDERTOW_CARE_ASSET_ROOT` z folderami `models` i `textures`.
- `Plugins/EngineWire` łączy narzędzia z edytorem Unreal. Rozgrywka w paczce Windows ma własny kod w `Source/Undertow`.
- [Test-CareHome.ps1](Scripts/QA/Test-CareHome.ps1) sprawdza trasę główną, ogród, obie księgi odwiedzin i podstawowe sterowanie w kompilacji deweloperskiej. Podaj folder Unreal w parametrze `-EnginePath`. Logi trafiają do `Saved/Logs`.
