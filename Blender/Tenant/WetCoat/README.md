# The Tenant

The original Blender file contains a long canvas storm coat, recessed hood, boot silhouettes and shaped hands. The Unreal mesh measures about 230 cm tall. Its origin is near the sole of the boot. Use partial framing, occlusion and light falloff so the most visible details are the hands, shoulder seam and damp fabric.

The FBX is a posed static mesh. The outfit has separate surface slots for coat, liner, seams, hands and rubber boots. The coat uses three original 1K maps for diffuse color, DirectX normal and roughness. The material uses the darker, wetter grain against a broad rim light. A gameplay rig or separately animated parts can reuse this source.

Run `Blender/Scripts/make_tenant.py` in Blender and `Blender/Scripts/make_coat_textures.py` in Python to regenerate the source. `Scripts/Editor/import_tenant.py` imports the exact mesh and texture assets into `/Game/Environment/Tenant`.

The Blender lighting study is a composition reference. Approve the final visibility and wetness from the real game camera in the apartment.
