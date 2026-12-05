"""Abandonment / dream-state dressing for L_CareHome (night only).

Everything spawned here is tagged UT_Care_NightOnly and labelled AB_*, so the 06:15 morning
swap hides it. Called from build_carehome.py just before the final save.
"""
import random
import unreal

ACT = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
V = unreal.Vector
R = lambda p=0, y=0, r=0: unreal.Rotator(roll=r, pitch=p, yaw=y)
CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
RNG = random.Random(1931)
SPAWNED = []


def _mat(path):
    return unreal.load_asset(path)


def _tag(a):
    a.tags = list(a.tags) + [unreal.Name("UT_Care_NightOnly")]
    SPAWNED.append(a)
    return a


def mesh(label, m, c, size, mat, rot=(0, 0, 0), collide=True):
    a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(*c), R(*rot))
    a.static_mesh_component.set_static_mesh(m)
    a.set_actor_label(label)
    a.set_actor_scale3d(V(size[0] / 100, size[1] / 100, size[2] / 100))
    if mat: a.static_mesh_component.set_material(0, mat)
    if not collide:
        a.static_mesh_component.set_collision_profile_name("NoCollision")
    return _tag(a)


def box(label, c, size, mat, rot=(0, 0, 0), collide=True):
    return mesh(label, CUBE, c, size, mat, rot, collide)


# ---------------------------------------------------------------- materials
def flicker_function():
    """Light-function material: mostly on, with irregular drop-outs (time-driven noise)."""
    p = "/Game/CareHome/Materials/MF_CH_Flicker"
    if EAL.does_asset_exist(p):
        return unreal.load_asset(p)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("MF_CH_Flicker", "/Game/CareHome/Materials",
                                                                unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTime, -800, 0)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0)
    c.set_editor_property("code",
        "float a = frac(sin(floor(T*11.0)*12.9898)*43758.5453);"
        "float b = frac(sin(floor(T*3.0)*78.233)*12345.678);"
        "float off = step(0.82, a) * step(0.35, b);"
        "return lerp(1.0, 0.08, off) * (0.92 + 0.08*sin(T*120.0));")
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    ci = unreal.CustomInput(); ci.set_editor_property("input_name", "T")
    c.set_editor_property("inputs", [ci])
    MEL.connect_material_expressions(t, "", c, "T")
    MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m); EAL.save_asset(p)
    return m


def apply_flicker(fluor_labels, dead_labels):
    lf = flicker_function()
    for a in ACT.get_all_level_actors():
        lab = a.get_actor_label()
        for c in a.get_components_by_class(unreal.LightComponent):
            if lab in fluor_labels:
                c.set_editor_property("light_function_material", lf)
            if lab in dead_labels:
                c.set_editor_property("intensity", 0.0)


# ---------------------------------------------------------------- kit pieces
def debris(prefix, cx, cy, radius, n, mat):
    for i in range(n):
        ang, d = RNG.uniform(0, 6.283), RNG.uniform(0, radius)
        x, y = cx + d * unreal.MathLibrary.cos(ang), cy + d * unreal.MathLibrary.sin(ang)
        s = RNG.uniform(6, 26)
        box(f"{prefix}_Debris{i}", (x, y, s * 0.18), (s, s * RNG.uniform(0.6, 1.4), s * 0.35), mat,
            (RNG.uniform(-12, 12), RNG.uniform(0, 360), RNG.uniform(-12, 12)), collide=False)


def documents(prefix, cx, cy, radius, n):
    paper = _mat("/Game/CareHome/Materials/MI_CH_painted_plaster_wall")
    clumps = [(cx + RNG.uniform(-radius, radius) * 0.7, cy + RNG.uniform(-radius, radius) * 0.7)
              for _ in range(max(2, n // 5))]
    for i in range(n):
        bx, by = RNG.choice(clumps)
        x, y = bx + RNG.uniform(-35, 35), by + RNG.uniform(-35, 35)
        box(f"{prefix}_Paper{i}", (x, y, 0.4 + i * 0.05), (15, 21, 0.2), paper,
            (RNG.uniform(-3, 3), RNG.uniform(0, 360), RNG.uniform(-3, 3)), collide=False)


def cable(label, a, b, sag=25):
    """Torn cable hanging between a and b, built from short dark segments with a sag."""
    steel = _mat("/Game/Environment/Staging/M_BlackRubber") or _mat("/Game/Environment/Staging/M_DarkSteel")
    pts = []
    for k in range(9):
        t = k / 8
        pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t,
                    a[2] + (b[2] - a[2]) * t - sag * 4 * t * (1 - t)))
    for k, (p, q) in enumerate(zip(pts, pts[1:])):
        mid = tuple((p[i] + q[i]) / 2 for i in range(3))
        dx, dy, dz = (q[i] - p[i] for i in range(3))
        length = (dx * dx + dy * dy + dz * dz) ** 0.5
        yaw = unreal.MathLibrary.radians_to_degrees(unreal.MathLibrary.atan2(dy, dx))
        pitch = unreal.MathLibrary.radians_to_degrees(unreal.MathLibrary.atan2(dz, (dx * dx + dy * dy) ** 0.5))
        mesh(f"{label}_{k}", CYL, mid, (1.6, 1.6, length), steel, (pitch - 90, yaw, 0), collide=False)


def plank_cover(prefix, x0, x1, y, z0, z1, gap=None, mat=None):
    """Boards nailed across an opening. gap=(z_lo, z_hi) leaves a failed strip open for a beam."""
    wood = mat or _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    z = z0 + 6
    k = 0
    while z < z1 - 4:
        h = RNG.uniform(16, 24)
        if gap and gap[0] < z + h / 2 < gap[1]:
            z += h + 2; continue
        hang = RNG.random() < 0.17
        roll = RNG.choice((-1, 1)) * RNG.uniform(14, 28) if hang else RNG.uniform(-5, 5)
        box(f"{prefix}_Board{k}", ((x0 + x1) / 2 + RNG.uniform(-10, 10), y - (3 if hang else 0), z + h / 2),
            (x1 - x0 + RNG.uniform(-20, 40), RNG.uniform(2.5, 4), h), wood,
            (0, RNG.uniform(-2.5, 2.5), roll))
        z += h + RNG.uniform(1, 9); k += 1


def beam(label, origin, rot, intensity=60.0, cone=9.0, length=1200.0):
    """White dream-light shaft. Volumetric scattering makes it visible in the height fog."""
    s = ACT.spawn_actor_from_class(unreal.SpotLight, V(*origin), R(*rot))
    s.set_actor_label(label)
    c = s.get_component_by_class(unreal.SpotLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity", intensity)
    c.set_editor_property("light_color", unreal.Color(r=245, g=248, b=255, a=255))
    c.set_editor_property("inner_cone_angle", 0.0)          # soft edge, no hard spotlight rim
    c.set_editor_property("outer_cone_angle", cone)
    c.set_editor_property("attenuation_radius", length + 600)
    c.set_editor_property("volumetric_scattering_intensity", 60.0)
    c.set_editor_property("intensity", intensity * 6.0)      # far origin: more energy, same floor pool
    c.set_editor_property("source_radius", 40.0)             # wide source = soft, sky-like shaft
    return _tag(s)


def stack(prefix, c, yaw, kinds):
    """Pile of furniture/boxes that blocks part of a room."""
    card = _mat("/Game/Environment/Staging/M_PackingCard")
    z = 0
    for k, (w, d, h) in enumerate(kinds):
        top = k == len(kinds) - 1
        tilt = RNG.uniform(8, 18) * RNG.choice((-1, 1)) if top else RNG.uniform(-2, 2)
        box(f"{prefix}_Crate{k}", (c[0] + RNG.uniform(-14, 14) + (12 if top else 0),
                                    c[1] + RNG.uniform(-14, 14), z + h / 2 + (3 if top else 0)),
            (w, d, h), card, (RNG.uniform(-2, 2), yaw + RNG.uniform(-22, 22), tilt))
        z += h


def dress_common_room(L=1800, W=900, T=30, H=400, n=5, win=220, sill=80, top=340, door_x=-200):
    """Shutters, failed boards with dream beams, clutter that closes the open veranda."""
    plaster = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    pier = (L - n * win) / (n + 1)
    yin = W / 2 - 4                                  # just inside the glass
    plans = {0: "shut", 1: "fail", 2: "chair", 3: "shut", 4: "fail"}
    for i in range(n):
        x = -L / 2 + pier + win / 2 + i * (pier + win)
        kind = plans[i]
        if kind == "shut":
            plank_cover(f"AB_CR_Shut{i}", x - win / 2, x + win / 2, yin, sill, top)
        elif kind == "fail":
            plank_cover(f"AB_CR_Fail{i}", x - win / 2, x + win / 2, yin, sill, top, gap=(190, 260))
            beam(f"AB_CR_Beam{i}", (x + 60, W / 2 + 700, 520), (-24, -95 + RNG.uniform(-6, 6), 0), 80.0, 4.0)
            # one board fell off and lies under the window
            box(f"AB_CR_Fallen{i}", (x + 30, yin - 40, 3), (win + 10, 20, 3),
                _mat("/Game/CareHome/Materials/MI_CH_StationDesk"), (0, 8, 0), collide=False)
        else:  # chair window: someone tried, only the low boards hold
            plank_cover(f"AB_CR_Chair{i}", x - win / 2, x + win / 2, yin, sill, top, gap=(150, 330))
            beam(f"AB_CR_BeamChair", (x + 120, W / 2 + 800, 640), (-27, -98, 0), 110.0, 6.0)
    # Barricades that break the veranda into pockets (kept off the door->chair line at x in [-260,60]).
    stack("AB_CR_StackW", (-640, 120, 0), 20, [(120, 70, 60), (100, 60, 55), (80, 50, 40)])
    stack("AB_CR_StackE", (560, -60, 0), -15, [(140, 80, 70), (90, 70, 50)])
    stack("AB_CR_StackNE", (760, 300, 0), 5, [(100, 100, 80), (90, 80, 60), (60, 50, 40)])
    # Collapsed ceiling corner + rubble, hanging cables from the hole.
    box("AB_CR_CeilingSlab", (-760, -330, 40), (260, 180, 14), plaster, (22, 10, -9), collide=True)
    debris("AB_CR_Rubble", -720, -300, 190, 26, plaster)
    cable("AB_CR_Cable0", (-700, -260, H - 2), (-610, -180, 150), sag=30)
    cable("AB_CR_Cable1", (-820, -380, H - 2), (-760, -250, 90), sag=20)
    cable("AB_CR_Cable2", (420, 120, H - 2), (470, 60, 210), sag=12)
    debris("AB_CR_Plaster", 380, 200, 160, 14, plaster)
    documents("AB_CR_Docs", -90, -120, 260, 22)
    documents("AB_CR_DocsE", 640, 180, 140, 10)
    return len(SPAWNED)


def dress_corridor(cy, x0, x1, ch=300):
    plaster = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    documents("AB_CO_Docs", (x0 + x1) / 2, cy, 120, 18)
    debris("AB_CO_Rubble", x0 + 180, cy + 40, 80, 12, plaster)
    for k, x in enumerate((x0 + 300, (x0 + x1) / 2 + 150, x1 - 250)):
        cable(f"AB_CO_Cable{k}", (x, cy - 40, ch - 2), (x + 110, cy + 20, 4 + k * 30), sag=45)
    # Side barricade on the south wall: leaves a ~150 cm lane on the north side.
    stack("AB_CO_Stack", (x0 + 520, cy - 80, 0), 3, [(110, 70, 65), (90, 60, 50), (70, 50, 35)])
    # Keep the fallen panel clear of the common-room doorway at x = -200.
    panel_x = x0 + 940
    box("AB_CO_CeilPanel", (panel_x, cy + 105, 60), (120, 60, 3), plaster, (0, 4, 62), collide=False)
    box("AB_CO_CeilHole", (panel_x, cy + 80, ch - 1), (120, 60, 2),
        _mat("/Game/Environment/Staging/M_BlackRubber"), collide=False)
    # Paper drifts collected along both skirtings.
    documents("AB_CO_DriftS", (x0 + x1) / 2 - 200, cy - 110, 60, 14)
    documents("AB_CO_DriftN", (x0 + x1) / 2 + 250, cy + 110, 60, 14)


def dress_room31(rx=600, ry=-995, depth=450, ch=300):
    """Lived-in room, disrupted. Lane door (rx,-760) -> cabinet (rx-170, ry+40) stays clear."""
    plaster = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    cloth = _mat("/Game/CareHome/Materials/MI_CH_Blanket") or plaster
    south = ry - depth / 2
    # Bedding dragged off the east side of the bed, pooled on the floor.
    # Draped over the east edge of the mattress, hanging down the side.
    box("AB_R31_BlanketDrape", (rx + 172, ry - 115, 30), (4, 120, 44), cloth, (0, 2, -8), collide=False)
    box("AB_R31_BlanketTop", (rx + 150, ry - 115, 49), (45, 120, 3), cloth, (0, 2, 4), collide=False)
    # Crumpled pool on the floor: several overlapping lumps, not one slab.
    for k in range(5):
        box(f"AB_R31_BlanketPool{k}", (rx + 190 + RNG.uniform(-14, 14), ry - 115 + RNG.uniform(-50, 50),
                                       3 + k * 1.5), (RNG.uniform(28, 46), RNG.uniform(30, 55), RNG.uniform(4, 9)),
            cloth, (RNG.uniform(-12, 12), RNG.uniform(0, 360), RNG.uniform(-12, 12)), collide=False)
    box("AB_R31_Pillow", (rx + 185, ry - 190, 9), (45, 30, 14), cloth, (0, -22, 6), collide=False)
    # Papers spilling from the nightstand (south-west corner, away from the cabinet lane).
    documents("AB_R31_Spill", rx - 20, ry - 160, 35, 12)
    # Torn ceiling cable over the bed, end lying on the mattress.
    cable("AB_R31_Cable", (rx + 110, ry - 40, ch - 2), (rx + 70, ry - 130, 55), sag=30)
    # Water stain bleeding down the south wall from a ceiling leak.
    stain = tinted_dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    damp = _mat("/Game/CareHome/Materials/MI_CH_CorridorWains") or plaster
    for k, (dx, w, h, z) in enumerate(((0, 110, 70, ch - 40), (-18, 70, 120, ch - 95),
                                       (14, 40, 160, ch - 120), (-6, 22, 210, ch - 140))):
        box(f"AB_R31_Stain{k}", (rx + 60 + dx, south + 1.2 + k * 0.2, z), (w, 0.6, h), damp,
            (0, 0, RNG.uniform(-6, 6)), collide=False)
    box("AB_R31_StainCeil", (rx + 60, south + 45, ch - 0.8), (120, 90, 0.6), damp, (0, 17, 0), collide=False)
    debris("AB_R31_Flakes", rx + 60, south + 30, 30, 8, plaster)
    # Narrow light leak: a crack in the south (exterior) wall, lit by the yard lamp outside.
    box("AB_R31_CrackPlug", (rx - 90, south - 2, 150), (6, 3, 90), stain, (0, 0, 9), collide=False)
    beam("AB_R31_Leak", (rx - 95, south - 260, 220), (-14, 90, 0), 70.0, 2.5, 700.0)
    return len(SPAWNED)


def run(**dims):
    enable_volumetric_fog()
    n = dress_common_room(**{k: v for k, v in dims.items() if k in ("L", "W", "T", "H", "door_x")})
    if "cy" in dims:
        dress_corridor(dims["cy"], dims["cx0"], dims["cx1"])
    dress_room31()
    plaster = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    # Nurses' station (NSX=-500): spilled files on the floor, a cable down from the ceiling.
    documents("AB_NS_Docs", -430, -900, 90, 16)
    debris("AB_NS_Rubble", -620, -880, 40, 14, plaster)
    wood = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    # Drawer yanked out and dropped, contents spilled from it.
    box("AB_NS_Drawer", (-330, -980, 8), (45, 38, 14), wood, (0, 27, 6), collide=False)
    documents("AB_NS_DrawerSpill", -300, -950, 30, 6)
    # Tipped chair: seat on its side, two legs up.
    box("AB_NS_ChairSeat", (-640, -990, 22), (42, 42, 4), wood, (0, -18, 84), collide=False)
    box("AB_NS_ChairBack", (-662, -1000, 30), (4, 42, 50), wood, (0, -18, 84), collide=False)
    # Fallen ceiling tile and the dark hole it left.
    box("AB_NS_Tile", (-420, -880, 4), (60, 60, 2), plaster, (6, 14, -3), collide=False)
    box("AB_NS_TileHole", (-430, -890, 298), (60, 60, 2),
        _mat("/Game/Environment/Staging/M_BlackRubber"), collide=False)
    cable("AB_NS_Cable", (-560, -930, 298), (-520, -880, 160), sag=10)
    # Entrance hall (x 900..1600): scattered visitor-log pages, plaster fall near the porch.
    documents("AB_EN_Docs", 1180, -560, 120, 14)
    debris("AB_EN_Rubble", 1480, -660, 90, 14, plaster)
    cable("AB_EN_Cable", (1250, -640, 298), (1300, -590, 150), sag=14)
    wood = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    # Board nailed diagonally across the porch opening (east wall, x~1600): someone tried to seal it.
    box("AB_EN_DoorBoard", (1592, -610, 130), (3, 200, 18), wood, (0, 0, 38), collide=False)
    box("AB_EN_DoorBoardLow", (1592, -605, 60), (3, 180, 16), wood, (0, 0, -12), collide=False)
    # Toppled waiting bench along the west side of the hall.
    box("AB_EN_BenchSeat", (1020, -760, 22), (140, 40, 5), wood, (0, 4, 78), collide=False)
    box("AB_EN_BenchLeg0", (965, -745, 8), (5, 30, 16), wood, (0, 4, 0), collide=False)
    box("AB_EN_BenchLeg1", (1075, -745, 8), (5, 30, 16), wood, (0, 4, 0), collide=False)
    # Wider plaster fall and paper drift across the middle of the hall.
    debris("AB_EN_Fall", 1120, -680, 110, 18, plaster)
    documents("AB_EN_Drift", 1060, -620, 90, 12)
    # Flicker/dead lights stay out of the common room so the 06:15 morning reads clean.
    apply_flicker({"UT_Care_Corridor_Light1", "UT_Care_Station_Fluor", "UT_Care_Entrance_Fluor"},
                  {"UT_Care_Corridor_Light3"})
    print(f"CH_ABANDON spawned={len(SPAWNED)} common={n}")


def enable_volumetric_fog():
    for a in ACT.get_all_level_actors():
        f = a.get_component_by_class(unreal.ExponentialHeightFogComponent)
        if f:
            f.set_volumetric_fog(True)
            f.set_fog_density(0.035)
            for fn, val in (("set_volumetric_fog_scattering_distribution", 0.75),
                            ("set_volumetric_fog_albedo", unreal.Color(r=255, g=255, b=255, a=255))):
                try:
                    getattr(f, fn)(val)
                except Exception:
                    pass
            try:
                f.set_volumetric_fog_extinction_scale(1.6)
            except Exception:
                pass
