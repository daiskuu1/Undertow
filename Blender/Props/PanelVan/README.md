# The van

The exterior and the inside are separate models. The outside van faces negative X, with its back door facing the lobby. Place the exterior at about `(-563, 159, 0)` in the staging map. It covers the old van silhouette. Keep a plain collision box so the body and wheels don't snag the player.

The cabin is a small set for the last shot. It can sit away from the apartment so the end camera has room. All values below are centimeters relative to the cabin origin. The mirror face is centered at `(-103.6, 0, 173.6)` and looks into the cab. The driver seat is on positive Y. Put the eye about `(19, 42, 149)`, then aim at the mirror. The passenger cushion is around `(12, -43, 65)`.

`Van_Mirror` is the glass slot on the cabin mesh. Its material accepts a render target as `ReflectionFrame`. The plane has mirrored UVs. Start with a low-resolution capture facing into the cab and aim it at the passenger seat. Keep the Tenant outside the end camera's direct view. The mirror only needs to show a shoulder or hood.

The FBX and editable Blender files came from `Blender/Scripts/make_panel_van.py`. The Unreal imports are in `/Game/Environment/Props/PanelVan`.
