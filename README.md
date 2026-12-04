# UNDERTOW

Robimy horror na game jam. Masz trzy noce na opróżnienie mieszkania po babci. Ślady z 3B wychodzą na leśną drogę, do pompowni i na falochron.

## Jak zagrać

W paczce na Windows odpal **Undertow.exe** i kliknij **GRAJ**.

**WASD** – ruch · **mysz** – rozglądanie · **F** – latarka · **E** – użyj · **Q** – wstrzymaj oddech w szafie · **Tab** – pokaż cel · **Esc** – pauza

Gra zapisuje postęp na początku każdej nocy i po zebraniu raportu z pompowni. Jeśli chcesz zacząć od nowa, w menu wejdź w **OPCJE → Nowa gra (od pierwszej nocy)**.

## Jak odpalić projekt

1. Sklonuj repo po przyjęciu zaproszenia. W folderze projektu odpal `git lfs install` i `git lfs pull`.
2. Otwórz `Undertow.uproject` w Unreal Engine 5.8. Do kompilacji potrzebujesz Visual Studio Build Tools 2022 z C++, Windows SDK i .NET Framework 4.8 SDK.
3. Otwórz `/Game/Maps/L_Title` i wciśnij Play, żeby zobaczyć menu. `/Game/Maps/L_Undertow_Staging` uruchamia grę od razu. Małe mapy testowe są w `/Game/QA`.

Skrypt do paczki Windows jest w [Scripts/Build-Windows.ps1](Scripts/Build-Windows.ps1). Podaj folder swojego Unreal Engine w parametrze `-EnginePath`.

## Praca nad grą

- [Mapa i zadania](Docs/Tasks_Friend.md) · [znaczniki w Unreal](Docs/Staging_Route.md) · [historia i zakończenia](Docs/Story.md).
- [Dźwięki i licencje](Audio/Raw/SOURCES.md) · [tekstury](Blender/Building/Textures/SOURCES.md) · [modele i skrypty Blendera](Blender).
- Zrób pull przed pracą. Przed zmianą wspólnej mapy albo modelu zablokuj plik przez `git lfs lock`. Po pushu zdejmij blokadę. Cache i paczki zostają lokalnie.
