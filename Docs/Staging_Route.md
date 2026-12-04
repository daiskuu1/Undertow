# Staging apartment handoff

`/Game/Maps/L_Undertow_Staging` is the integration map while the teammate's apartment is in progress. It has a lobby, a switchback stair tower, two upper corridors, 3B and 4B, and the parking apron and van. The apartment team's map at `/Game/Maps/L_Apartment` can use the same tags and remain independently editable.

The player starts facing positive X from the lobby. Take the stairs on the right side of the lobby view. Each flight alternates walking direction. At each full landing, the next flight starts in the opposite lane. Take the corridor toward negative X from the third or fourth landing. 3B is open at first. 4B is closed.

## Tags for gameplay

| Tag | What the map supplies |
|---|---|
| `UT_LobbyStart` | Lobby player start and night reset location |
| `UT_Memory_3B`, `UT_Pack_3B`, `UT_Radio_3B` | Separate 3B table interaction anchors for the card or voicemail, packing, and radio |
| `UT_Hide_3B`, `UT_Hide_3B_Inside`, `UT_Hide_3B_Exit` | Look target and capsule-height transforms for entering and leaving the wardrobe |
| `UT_Tenant_N1_Glimpse`, `UT_Tenant_N2_Enter`, `UT_Tenant_N2_HidePass` | Encounter staging points around the third floor |
| `UT_PressureLight` | Hall and stair fixtures whose light components can respond to the Tenant |
| `UT_Van_Interact`, `UT_Van_DoorAudio` | Rear door interaction and exterior sound positions |
| `UT_FinaleLight`, `UT_FinaleLightLens` | 4B light and its visible lens, which should both follow Night 3 state |
| `UT_End_4B`, `UT_End_4B_Camera`, `UT_AcceptDoorMesh` | The door interaction, an interior reveal camera position, and the visible leaf and handle |
| `UT_EntranceRain`, `UT_CoastHorn`, `UT_LiftAudio`, `UT_PipeAudio` | Ambient emitter positions |

Target points are authoring markers. Use the existing visibility trace for actual player interactions. Set the interact actor collision to query only and Visibility block, avoid blocking the pawn, and place the trace target slightly forward of the visual surface so it can be hit from the approach.

## Asset generation

The editor scripts `make_staging_apartment.py`, `apply_staging_surfaces.py`, and `import_table_radio.py` create the base map, apply the architecture materials, and import and place the radio. Run them in order in a clean Unreal 5.8 project. The generator refuses to replace an existing map. The material and radio scripts can be run on the staging assets again.

The radio is original to UNDERTOW. Its Blender source and FBX live in `Blender/Props/TableRadio`. The physical cabinet is about 40 × 19 × 21 cm. The audio library is under `/Game/Audio/Ambience`. Source recordings, processed WAVs, and licenses are under `Audio/Raw`.
