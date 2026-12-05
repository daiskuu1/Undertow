"""Import Poly Haven (CC0) care-home kit into /Game/CareHome. Run headless via -run=pythonscript."""
import os
from pathlib import Path

import unreal
project_parent = Path(__file__).resolve().parents[3]
SRC = os.environ.get("UNDERTOW_CARE_ASSET_ROOT", str(project_parent / "UndertowTools" / "polyhaven" / "dl"))
for subfolder in ("models", "textures"):
    if not os.path.isdir(os.path.join(SRC, subfolder)):
        raise FileNotFoundError(f"Missing {subfolder} under UNDERTOW_CARE_ASSET_ROOT: {SRC}")
tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []
def task(fn, dest, opts=None):
    t = unreal.AssetImportTask()
    t.filename, t.destination_path = fn, dest
    t.automated, t.save, t.replace_existing = True, True, True
    if opts: t.options = opts
    tasks.append(t)
for m in sorted(os.listdir(os.path.join(SRC, "models"))):
    d = os.path.join(SRC, "models", m)
    fbx = [f for f in os.listdir(d) if f.lower().endswith(".fbx")]
    if not fbx: continue
    o = unreal.FbxImportUI()
    o.import_mesh, o.import_materials, o.import_textures, o.import_as_skeletal = True, True, True, False
    o.static_mesh_import_data.combine_meshes = True
    o.static_mesh_import_data.generate_lightmap_u_vs = False
    o.static_mesh_import_data.auto_generate_collision = True
    task(os.path.join(d, fbx[0]), f"/Game/CareHome/Props/{m}", o)
for t in sorted(os.listdir(os.path.join(SRC, "textures"))):
    d = os.path.join(SRC, "textures", t)
    for f in os.listdir(d):
        task(os.path.join(d, f), f"/Game/CareHome/Textures/{t}")
tools.import_asset_tasks(tasks)
ok = sum(1 for t in tasks if t.imported_object_paths)
print(f"CAREHOME_IMPORT {ok}/{len(tasks)} imported")
for t in tasks:
    if not t.imported_object_paths: print("CAREHOME_IMPORT FAILED", t.filename)
