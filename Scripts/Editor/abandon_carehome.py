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
    paper = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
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
    wood = mat or _mat("/Game/CareHome/Materials/MI_CH_DecayWoodFloor")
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
    c.set_editor_property("volumetric_scattering_intensity", 18.0)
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
            beam(f"AB_CR_Beam{i}", (x + 40, W / 2 + 520, 560), (-30, -94 + RNG.uniform(-5, 5), 0), 45.0, 6.0)
            # one board fell off and lies under the window
            box(f"AB_CR_Fallen{i}", (x + 30, yin - 40, 3), (win + 10, 20, 3),
                _mat("/Game/CareHome/Materials/MI_CH_StationDesk"), (0, 8, 0), collide=False)
        else:  # chair window: someone tried, only the low boards hold
            plank_cover(f"AB_CR_Chair{i}", x - win / 2, x + win / 2, yin, sill, top, gap=(150, 330))
            beam(f"AB_CR_BeamChair", (x + 60, W / 2 + 560, 600), (-32, -96, 0), 60.0, 7.0)
    # Barricades that break the veranda into pockets (kept off the door->chair line at x in [-260,60]).
    # retired primitive stack: stack("AB_CR_StackW", (-640, 120, 0), 20, [(120, 70, 60), (100, 60, 55), (80, 50, 40)])
    # retired primitive stack: stack("AB_CR_StackE", (560, -60, 0), -15, [(140, 80, 70), (90, 70, 50)])
    # retired primitive stack: stack("AB_CR_StackNE", (760, 300, 0), 5, [(100, 100, 80), (90, 80, 60), (60, 50, 40)])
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
    # Low crumpled pool on the floor beside the bed (no slabs on or against the mattress).
    for k in range(4):
        box(f"AB_R31_BlanketPool{k}", (rx + 200 + RNG.uniform(-10, 10), ry - 115 + RNG.uniform(-35, 35),
                                       2 + k * 0.8), (RNG.uniform(26, 40), RNG.uniform(28, 44), RNG.uniform(2.5, 5)),
            cloth, (RNG.uniform(-6, 6), RNG.uniform(0, 360), RNG.uniform(-6, 6)), collide=False)
    # Papers spilling from the nightstand (south-west corner, away from the cabinet lane).
    documents("AB_R31_Spill", rx - 20, ry - 160, 35, 12)
    # Torn ceiling cable over the bed, end lying on the mattress.
    cable("AB_R31_Cable", (rx + 110, ry - 40, ch - 2), (rx + 70, ry - 130, 55), sag=30)
    # Water stain bleeding down the south wall from a ceiling leak.
    stain = tinted_dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    # No overlay panels: the distressed plaster texture carries the age. Only fallen flakes remain.
    debris("AB_R31_Flakes", rx + 60, south + 30, 30, 8, plaster)
    # Narrow light leak: a crack in the south (exterior) wall, lit by the yard lamp outside.
    box("AB_R31_CrackPlug", (rx - 90, south - 2, 160), (2.5, 3, 70), stain, (0, 0, 14), collide=False)
    beam("AB_R31_Leak", (rx - 95, south - 260, 220), (-14, 90, 0), 70.0, 2.5, 700.0)
    return len(SPAWNED)


def wheelchair(cx=-20, cy=125, yaw=90):
    """Empty wheelchair facing the wake-up spot (Start_ByChair at y~230, looking -Y).
    Built from primitives; non-colliding so it can never block the opening route."""
    steel = _mat("/Game/Environment/Staging/M_DarkSteel") or _mat("/Game/Environment/Staging/M_BlackRubber")
    rubber = _mat("/Game/Environment/Staging/M_BlackRubber") or steel
    seat = _mat("/Game/CareHome/Materials/MI_CH_Blanket") or steel
    import math
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    P = lambda fx, fy, z: (cx + fx * c - fy * s, cy + fx * s + fy * c, z)   # local fwd=x, side=y
    for side in (-1, 1):
        mesh(f"AB_WC_Wheel{side}", CYL, P(-8, side * 30, 30), (60, 60, 3), rubber, (0, yaw, 90), collide=False)
        mesh(f"AB_WC_Hub{side}", CYL, P(-8, side * 31, 30), (8, 8, 5), steel, (0, yaw, 90), collide=False)
        mesh(f"AB_WC_Caster{side}", CYL, P(26, side * 22, 7), (13, 13, 3), rubber, (0, yaw, 90), collide=False)
        box(f"AB_WC_Rail{side}", P(5, side * 24, 46), (44, 2.5, 2.5), steel, (0, yaw, 0), collide=False)
        box(f"AB_WC_Post{side}", P(-20, side * 22, 68), (2.5, 2.5, 50), steel, (-8, yaw, 0), collide=False)
        box(f"AB_WC_Handle{side}", P(-30, side * 22, 92), (14, 2.5, 2.5), rubber, (0, yaw, 0), collide=False)
        box(f"AB_WC_Footrest{side}", P(34, side * 12, 14), (10, 14, 1.5), steel, (0, yaw + side * 9, 0), collide=False)
    box("AB_WC_Seat", P(4, 0, 46), (42, 44, 3), seat, (3, yaw, 0), collide=False)          # sagging sling
    box("AB_WC_Back", P(-20, 0, 70), (3, 44, 36), seat, (-8, yaw, 0), collide=False)
    box("AB_WC_Blanket", P(10, 6, 49), (30, 34, 2.5), seat, (6, yaw + 14, -4), collide=False)  # left behind
    return len(SPAWNED)


def wall_breach(label, c, axis, w, h, depth=34):
    """Chunk broken out of a wall: dark cavity, jagged lip pieces, rubble fan on the floor below."""
    dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    plaster = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    size = (depth, w, h) if axis == "x" else (w, depth, h)
    box(f"{label}_Cavity", c, size, dark, collide=False)
    for k in range(7):  # jagged lip around the hole edge
        ang = k / 7 * 6.283
        ox, oz = (w / 2) * unreal.MathLibrary.cos(ang), (h / 2) * unreal.MathLibrary.sin(ang)
        pos = (c[0], c[1] + ox, c[2] + oz) if axis == "x" else (c[0] + ox, c[1], c[2] + oz)
        box(f"{label}_Lip{k}", pos, (RNG.uniform(10, 22), RNG.uniform(8, 18), RNG.uniform(8, 16)), plaster,
            (RNG.uniform(-25, 25), RNG.uniform(0, 360), RNG.uniform(-25, 25)), collide=False)
    debris(f"{label}_Fall", c[0], c[1], w * 0.6, 16, plaster)


def overgrowth(label, c, axis, w, h, n=26):
    """Ivy/moss mass creeping up a damp wall: overlapping dark-green leaf clumps, densest at the base."""
    leaf = _mat("/Game/CareHome/Materials/MI_CH_CorridorWains") or _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    for k in range(n):
        u, v = RNG.uniform(-w / 2, w / 2), abs(RNG.gauss(0, h / 3))
        pos = (c[0], c[1] + u, v + 8) if axis == "x" else (c[0] + u, c[1], v + 8)
        s = RNG.uniform(10, 26) * (1.3 - v / (h * 1.5))
        box(f"{label}_Leaf{k}", pos, (s, s * 0.9, s * 0.35) if axis != "x" else (s * 0.35, s, s * 0.9), leaf,
            (RNG.uniform(-30, 30), RNG.uniform(0, 360), RNG.uniform(-30, 30)), collide=False)
    for k in range(3):  # trailing stems
        x0 = RNG.uniform(-w / 2, w / 2)
        a = (c[0], c[1] + x0, 6) if axis == "x" else (c[0] + x0, c[1], 6)
        b = (a[0], a[1] + RNG.uniform(-30, 30), h) if axis == "x" else (a[0] + RNG.uniform(-30, 30), a[1], h)
        cable(f"{label}_Stem{k}", a, b, sag=-6)


def broken_floor(label, cx, cy, n=8, wood=True):
    """Lifted, snapped floorboards / cracked tiles; thin and non-colliding so the pawn walks over."""
    m = _mat("/Game/CareHome/Materials/MI_CH_StationDesk") if wood else _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    box(f"{label}_Void", (cx, cy, 0.3), (90, 60, 0.4), dark, (0, RNG.uniform(0, 90), 0), collide=False)
    for k in range(n):
        box(f"{label}_Piece{k}", (cx + RNG.uniform(-55, 55), cy + RNG.uniform(-40, 40), 2 + RNG.uniform(0, 4)),
            (RNG.uniform(40, 90) if wood else RNG.uniform(18, 30), RNG.uniform(9, 13) if wood else RNG.uniform(18, 30), 2),
            m, (RNG.uniform(-14, 14), RNG.uniform(0, 360), RNG.uniform(-10, 10)), collide=False)


def dress_decay():
    # Breaches: common room west wall, corridor south wall (west end), Room 31 east wall above the bed.
    wall_breach("AB_DK_BreachCRW", (-905, -150, 170), "x", 110, 130)
    wall_breach("AB_DK_BreachCO", (-640, -742, 150), "y", 90, 110)
    wall_breach("AB_DK_BreachR31", (812, -1150, 200), "x", 70, 80)
    # Overgrowth on damp walls that face the sea / leak.
    overgrowth("AB_DK_IvyCRW", (-895, 250, 0), "x", 220, 260)
    overgrowth("AB_DK_IvyCRE", (895, 120, 0), "x", 160, 200)
    overgrowth("AB_DK_IvyR31", (600, -1215, 0), "y", 140, 180, n=18)
    # Broken floors, kept off the route lanes (x=-200 and y=-610 lines, door->cabinet lane).
    broken_floor("AB_DK_FloorCR0", -560, 300)
    broken_floor("AB_DK_FloorCR1", 450, -250)
    broken_floor("AB_DK_FloorCO", 200, -680, wood=False)
    broken_floor("AB_DK_FloorR31", 760, -900)


def dead_plant(label, cx, cy, tipped=False):
    """Untended pot: cracked clay, spilled dry soil, bare brown stalks drooping over the rim."""
    clay = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    soil = _mat("/Game/Environment/Staging/M_BlackRubber")
    rot = (0, RNG.uniform(0, 360), 78 if tipped else 0)
    mesh(f"{label}_Pot", CYL, (cx, cy, 18 if not tipped else 14), (34, 34, 36), clay, rot, collide=False)
    box(f"{label}_Shard", (cx + 24, cy - 10, 2), (14, 9, 2), clay, (0, RNG.uniform(0, 360), 8), collide=False)
    box(f"{label}_Soil", (cx + (30 if tipped else 12), cy, 0.6), (50 if tipped else 26, 34, 1), soil,
        (0, RNG.uniform(0, 360), 0), collide=False)
    top = (cx, cy, 38) if not tipped else (cx + 20, cy, 18)
    for k in range(6):  # withered stalks, sagging outward
        ang = k / 6 * 6.283
        end = (top[0] + 32 * unreal.MathLibrary.cos(ang), top[1] + 32 * unreal.MathLibrary.sin(ang),
               top[2] - RNG.uniform(10, 30))
        cable(f"{label}_Stalk{k}", top, end, sag=-12)
    for k in range(5):  # fallen dry leaves
        box(f"{label}_Leaf{k}", (cx + RNG.uniform(-45, 45), cy + RNG.uniform(-45, 45), 0.4),
            (7, 4, 0.3), clay, (0, RNG.uniform(0, 360), 0), collide=False)


def pendant_lamps():
    """Swap every mounted fluorescent fitting for an old cone-shade pendant with a bare bulb.
    The fitting's RectLight stays (flicker/dead state unchanged). Lamps exist day and night."""
    steel = _mat("/Game/Environment/Staging/M_DarkSteel") or _mat("/Game/Environment/Staging/M_BlackRubber")
    cord = _mat("/Game/Environment/Staging/M_BlackRubber") or steel
    cone = unreal.load_asset("/Engine/BasicShapes/Cone")
    spots = []
    for a in ACT.get_all_level_actors():
        if not isinstance(a, unreal.StaticMeshActor):
            continue
        sm = a.static_mesh_component.static_mesh
        if sm and "mounted_fluorescent_lights" in sm.get_path_name():
            spots.append(a.get_actor_location())
            ACT.destroy_actor(a)
    for k, p in enumerate(spots):
        drop = RNG.uniform(45, 75)
        for lab, m, c, size, mat, rot in (
                ("Cord", CYL, (p.x, p.y, p.z - drop / 2), (1.2, 1.2, drop), cord, (0, 0, 0)),
                ("Shade", cone, (p.x, p.y, p.z - drop - 12), (42, 42, 24), steel, (0, 0, 0)),
                ("Bulb", unreal.load_asset("/Engine/BasicShapes/Sphere"), (p.x, p.y, p.z - drop - 22),
                 (9, 9, 11), _mat("/Game/CareHome/Materials/MI_CH_painted_plaster_wall"), (0, 0, 0))):
            a = ACT.spawn_actor_from_class(unreal.StaticMeshActor, V(*c), R(*rot))
            a.static_mesh_component.set_static_mesh(m)
            a.set_actor_label(f"AB_LMP{k}_{lab}")
            a.set_actor_scale3d(V(size[0] / 100, size[1] / 100, size[2] / 100))
            if mat: a.static_mesh_component.set_material(0, mat)
            a.static_mesh_component.set_collision_profile_name("NoCollision")
            a.static_mesh_component.set_cast_shadow(lab != "Bulb")
    print(f"CH_LAMPS replaced={len(spots)}")


def wardrobe(label, c, yaw, w=110, d=55, h=195, tilt=0, door_open=0):
    """Primitive wardrobe: carcass, two doors (one may hang open), top cornice, feet."""
    import math
    wood = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    dark = _mat("/Game/CareHome/Materials/MI_CH_CorridorWains") or wood
    cs, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    P = lambda fx, fy, z: (c[0] + fx * cs - fy * sn, c[1] + fx * sn + fy * cs, z)
    box(f"{label}_Body", P(0, 0, h / 2 + 6), (d, w, h), wood, (tilt, yaw, 0), collide=False)
    box(f"{label}_Cornice", P(0, 0, h + 10), (d + 8, w + 8, 8), dark, (tilt, yaw, 0), collide=False)
    for s in (-1, 1):
        open_ = door_open if s == 1 else 0
        box(f"{label}_Door{s}", P(d / 2 + 1 + open_ * 0.3, s * w / 4 + s * open_ * 0.25, h / 2 + 6),
            (2, w / 2 - 3, h - 10), dark, (tilt, yaw + s * open_, 0), collide=False)
        box(f"{label}_Foot{s}", P(0, s * (w / 2 - 6), 3), (d - 6, 6, 6), dark, (0, yaw, 0), collide=False)


def dresser(label, c, yaw, w, d, h, drawers, missing=()):
    """Chest of drawers with its own proportions; some drawers pulled out or gone."""
    import math
    tints = ["MI_CH_StationDesk", "MI_CH_CorridorWains", "MI_CH_worn_plaster_wall", "MI_CH_painted_plaster_wall"]
    body = _mat(f"/Game/CareHome/Materials/{RNG.choice(tints)}")
    front = _mat(f"/Game/CareHome/Materials/{RNG.choice(tints)}")
    cs, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    P = lambda fx, fy, z: (c[0] + fx * cs - fy * sn, c[1] + fx * sn + fy * cs, z)
    box(f"{label}_Body", P(0, 0, h / 2), (d, w, h), body, (0, yaw, 0), collide=False)
    dh = (h - 10) / drawers
    for k in range(drawers):
        if k in missing:
            box(f"{label}_Gap{k}", P(d / 2 + 0.5, 0, 6 + dh * (k + .5)), (1, w - 8, dh - 4),
                _mat("/Game/Environment/Staging/M_BlackRubber"), (0, yaw, 0), collide=False)
            continue
        pull = RNG.choice((0, 0, 0, 14, 26))
        box(f"{label}_Drw{k}", P(d / 2 + 1 + pull, 0, 6 + dh * (k + .5)), (3 + pull * 0, w - 8, dh - 4), front,
            (0, yaw, RNG.uniform(-1.5, 1.5)), collide=False)


def dress_furniture():
    # Shut windows (0 and 3) barricaded with wardrobes shoved against the glass; one leaning, one door ajar.
    wardrobe("AB_WR_Win0", (-673, 418, 0), -90, tilt=-4)
    wardrobe("AB_WR_Win3", (307, 418, 0), -90, door_open=35)
    wardrobe("AB_WR_Win3b", (390, 410, 0), -95, w=70, h=160)           # second, smaller one wedged beside it
    # Varied chests: no two alike, different heights/drawer counts, some gutted.
    dresser("AB_DR_CR0", (-850, -350, 0), 0, 90, 45, 85, 3, missing=(1,))
    dresser("AB_DR_CR1", (870, -100, 0), 180, 120, 50, 110, 5)
    dresser("AB_DR_R31", (790, -820, 0), 180, 70, 40, 70, 2, missing=(0,))
    dresser("AB_DR_NS", (-380, -1080, 0), 90, 100, 45, 125, 6, missing=(2, 4))
    dresser("AB_DR_EN", (1500, -500, 0), 180, 140, 55, 90, 4)
    # Overturned wardrobe lying in the entrance hall, a dumped mattress against the corridor wall.
    wardrobe("AB_WR_EnFallen", (1350, -790, -60), 0, h=180, tilt=88)
    box("AB_MT_Mattress", (-560, -560, 95), (190, 14, 85), _mat("/Game/CareHome/Materials/MI_CH_Blanket"),
        (0, 0, 8), collide=False)


def dress_corridor_rooms(cy=-610, cw=260):
    """Corridor stops reading empty: a covered window at the west end, a side room left ajar on the south wall."""
    wood = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    south = cy - cw / 2
    # West end window (x=-900): frame, dark glass, boards, wardrobe shoved against it.
    # (West end x=-900 is the passage into the west wing: keep it open, no window there.)
    # Side-room door on the south wall at x=150: casing, door hanging open into darkness, a chair inside.
    box("AB_CO_SideCasing", (150, south + 3, 112), (110, 6, 225), wood, collide=False)
    box("AB_CO_SideDark", (150, south + 1, 105), (92, 2, 205), dark, collide=False)
    box("AB_CO_SideDoor", (112, south + 32, 105), (90, 4, 205), wood, (0, 68, 0), collide=False)
    box("AB_CO_SideSign", (225, south + 4, 170), (16, 1, 10), wood, collide=False)
    documents("AB_CO_SideSpill", 150, south + 40, 30, 7)


def kitchen(x0=-2200, x1=-1400, y0=-1500, y1=-1075, h=300):
    """Abandoned kitchen behind the jadalnia's south door (x -1915..-1675). Shell collides; clutter does not."""
    tile = _mat("/Game/CareHome/Materials/MI_CH_worn_plaster_wall")
    floor = _mat("/Game/CareHome/Materials/MI_CH_LinoNight") or tile
    steel = _mat("/Game/Environment/Staging/M_DarkSteel") or tile
    wood = _mat("/Game/CareHome/Materials/MI_CH_StationDesk")
    dark = _mat("/Game/Environment/Staging/M_BlackRubber")
    cx, cy, w, d = (x0 + x1) / 2, (y0 + y1) / 2, x1 - x0, y1 - y0
    box("AB_KT_Floor", (cx, cy, -10), (w, d, 20), floor)
    box("AB_KT_Ceil", (cx, cy, h + 10), (w, d, 20), tile)
    box("AB_KT_WallS", (cx, y0 - 15, h / 2), (w + 60, 30, h), tile)
    box("AB_KT_WallW", (x0 - 15, cy, h / 2), (30, d, h), tile)
    box("AB_KT_WallE", (x1 + 15, cy, h / 2), (30, d, h), tile)
    # Counter run along the south wall with a rusted sink and a dead stove.
    box("AB_KT_Counter", (cx, y0 + 35, 45), (w - 80, 60, 90), wood, collide=False)
    box("AB_KT_Top", (cx, y0 + 35, 92), (w - 76, 64, 4), steel, collide=False)
    box("AB_KT_Sink", (cx - 150, y0 + 35, 88), (70, 45, 10), dark, collide=False)
    box("AB_KT_Stove", (cx + 200, y0 + 35, 47), (75, 62, 94), steel, (0, 0, 0), collide=False)
    for k in range(4):
        mesh(f"AB_KT_Burner{k}", CYL, (cx + 182 + (k % 2) * 36, y0 + 22 + (k // 2) * 26, 95), (18, 18, 1.5), dark, collide=False)
    mesh("AB_KT_Pot", CYL, (cx + 182, y0 + 22, 104), (30, 30, 20), steel, (14, 0, 0), collide=False)
    # Hanging wall cabinets, one door torn off and on the floor.
    for k, ox in enumerate((-250, -60, 130)):
        box(f"AB_KT_Upper{k}", (cx + ox, y0 + 22, 205), (120, 40, 70), wood, collide=False)
    box("AB_KT_UpperDoor", (cx - 40, y0 + 120, 3), (60, 70, 2), wood, (0, 23, 0), collide=False)
    # Central prep table, pulled crooked; trays, tins and broken crockery everywhere.
    box("AB_KT_Table", (cx - 30, cy + 40, 85), (180, 80, 5), steel, (0, 7, 0), collide=False)
    for s in (-1, 1):
        for t in (-1, 1):
            box(f"AB_KT_Leg{s}{t}", (cx - 30 + s * 82, cy + 40 + t * 34, 42), (4, 4, 84), steel, (0, 7, 0), collide=False)
    for k in range(10):
        mesh(f"AB_KT_Tin{k}", CYL, (cx + RNG.uniform(-300, 300), cy + RNG.uniform(-120, 120), 5),
             (10, 10, 12), steel, (RNG.choice((0, 90)), RNG.uniform(0, 360), 0), collide=False)
    debris("AB_KT_Crockery", cx + 60, cy - 40, 140, 22, _mat("/Game/CareHome/Materials/MI_CH_painted_plaster_wall"))
    documents("AB_KT_Menus", cx - 200, cy + 60, 60, 8)
    # Dead pendant over the table; light only leaks in from the jadalnia door.
    cable("AB_KT_Cord", (cx - 30, cy + 40, h), (cx - 20, cy + 50, h - 90), sag=8)
    print("CH_KITCHEN built")


def run(**dims):
    enable_volumetric_fog()
    # Primitive stand-ins retired (pendant_lamps, kitchen, dress_furniture, dress_corridor_rooms,
    # wheelchair, dress_decay, dead_plant): replaced by real imported models in the model pass.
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
