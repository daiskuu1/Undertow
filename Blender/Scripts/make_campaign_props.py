"""Model the furniture, books and radio equipment touched in the new campaign."""

import math
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).parent))
from make_panel_van import assign, cube, material


BASE = Path(__file__).resolve().parents[2] / "Blender" / "Props" / "Campaign"


def round_detail(name, at, radius, length, substance, axis="Z"):
    angles = {"X": (0, math.pi / 2, 0), "Y": (math.pi / 2, 0, 0), "Z": (0, 0, 0)}
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=radius, depth=length, location=at, rotation=angles[axis])
    part = assign(name, substance, min(radius * .12, length * .35))
    for poly in part.data.polygons:
        poly.use_smooth = len(poly.vertices) == 4
    return part


def desk(p):
    cube("Sanded writing surface", (0, 0, .809), (1.42, .69, .047), p["wood"], .012)
    for x in (-.626, .622):
        for y in (-.277, .271):
            cube("Desk leg", (x, y, .404), (.071, .075, .805), p["wood"], .009)
        cube("Desk side apron", (x, 0, .710), (.044, .542, .142), p["wood"], .006)
    for y in (-.257, .272):
        cube("Desk apron cross brace", (0, y, .712), (1.19, .038, .132), p["wood"], .005)
    for x in (-.34, .0, .34):
        cube("Desk drawer face", (x, -.282, .695), (.306, .039, .112), p["wood"], .008)
        cube("Drawer name clip", (x, -.304, .725), (.101, .006, .021), p["brass"], .002)
        for side in (-1, 1):
            round_detail("Handle bracket", (x + .033 * side, -.310, .675), .012, .012, p["iron"], "Y")
        cube("Drawer pull", (x, -.320, .675), (.078, .012, .009), p["brass"], .002)
    cube("Rear knee brace", (0, .258, .205), (1.222, .052, .044), p["wood"], .006)


def ledger(p):
    cube("Warm pages", (0, 0, .026), (.239, .324, .041), p["paper"], .006)
    for y in (-.159, .159):
        for z in (.016, .021, .031, .037):
            cube("Worn page edges", (0, y, z), (.224, .007, .0014), p["dust"], .0005)
    for z in (.004, .048):
        cube("Board cover", (0, -.003, z), (.264, .347, .009), p["leather"], .006)
    cube("Cloth spine", (-.127, 0, .028), (.030, .350, .048), p["leather"], .008)
    for y in (-.105, -.038, .039, .107):
        cube("Spine stitching", (-.139, y, .025), (.003, .005, .044), p["brass"], .001)
    cube("Yellow cover label", (.021, .034, .055), (.145, .087, .003), p["paper"], .0014)
    for y in (-.025, -.009, .008):
        cube("Cover deboss rule", (.026, y, .054), (.129, .0015, .0012), p["dust"], .0004)


def receiver(p):
    cube("Radio steel shell", (0, 0, .297), (.592, 1.171, .586), p["iron"], .026)
    cube("Receiver pressed face", (.299, 0, .299), (.043, 1.103, .518), p["black"], .014)
    for y in (-.512, .512):
        cube("Coastal radio carry handle", (.289, y, .311), (.078, .030, .336), p["iron"], .006)
        for z in (.121, .488):
            round_detail("Panel mount screw", (.326, y, z), .012, .012, p["iron"], "X")
    for y in (-.287, -.074):
        cube("Meter bezel", (.333, y, .423), (.032, .161, .115), p["brass"], .009)
        cube("Meter card", (.351, y, .423), (.007, .132, .089), p["paper"], .005)
        needle = cube("Meter needle", (.358, y - .018, .432), (.006, .053, .004), p["red"], .001)
        needle.rotation_euler.x = math.radians(35 if y < -.10 else 71)
    for y in (-.307, -.068, .322):
        size = .066 if y > .1 else .043
        round_detail("Machined dial bezel", (.338, y, .228), size * 1.22, .028, p["iron"], "X")
        round_detail("Bakelite dial", (.375, y, .228), size, .065, p["black"], "X")
        cube("Dial mark", (.409, y, .248), (.003, .007, .023), p["paper"], .001)
    for z in (.363, .398, .433, .468):
        cube("Speaker grille vent", (.324, .262, z), (.018, .235, .011), p["iron"], .003)
    for y in (.057, .121, .192):
        bulb = p["red"] if y == .057 else p["glow"]
        round_detail("Status lens", (.339, y, .123), .012, .021, bulb, "X")
    for y in (-.320, -.093, .322):
        cube("Control tag", (.326, y, .152), (.006, .108, .018), p["brass"], .002)
    for x in (-.199, .197):
        for y in (-.414, .411):
            cube("Rubber foot", (x, y, .025), (.107, .077, .042), p["black"], .007)


def stove(p):
    round_detail("Cast iron stove", (0, .01, .398), .251, .741, p["iron"])
    round_detail("Stove ring lid", (0, .01, .783), .265, .038, p["iron"])
    round_detail("Chimney collar", (0, .074, .830), .080, .103, p["black"])
    round_detail("Chimney", (0, .074, 1.245), .071, .783, p["iron"])
    cube("Ash door", (0, -.239, .166), (.238, .024, .142), p["black"], .019)
    cube("Firebox door", (0, -.239, .453), (.331, .024, .249), p["black"], .017)
    cube("Stove warning label", (-.054, -.254, .465), (.105, .004, .062), p["brass"], .002)
    round_detail("Stove release", (.118, -.262, .462), .031, .038, p["iron"], "Y")
    round_detail("Stove release grip", (.118, -.290, .462), .019, .025, p["black"], "Y")


def export(name):
    bpy.ops.object.select_by_type(type="MESH")
    bpy.ops.export_scene.fbx(filepath=str(BASE / f"{name}.fbx"), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_unit_scale=True, use_mesh_modifiers=True, mesh_smooth_type="FACE")
    bpy.ops.object.delete(use_global=False)
    print(f"UNDERTOW_CAMPAIGN_PROP {name}")


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    BASE.mkdir(parents=True, exist_ok=True)
    p = {
        "wood": material("Campaign_Wood", (.28, .13, .052), .65),
        "iron": material("Campaign_Iron", (.18, .22, .23), .59, .42),
        "black": material("Campaign_Black", (.021, .028, .031), .73),
        "brass": material("Campaign_Brass", (.31, .213, .103), .51, .33),
        "leather": material("Campaign_Leather", (.092, .035, .028), .91),
        "paper": material("Campaign_Paper", (.64, .54, .38), .94),
        "dust": material("Campaign_Dust", (.32, .25, .16), .93),
        "red": material("Campaign_Red", (.262, .033, .02), .34, 0, .3),
        "glow": material("Campaign_Glow", (.66, .40, .12), .38, 0, .72),
    }
    for name, builder in (("SM_ArchiveDesk", desk), ("SM_DutyLedger", ledger),
                          ("SM_CoastalReceiver", receiver), ("SM_CabinStove", stove)):
        builder(p)
        export(name)


if __name__ == "__main__":
    main()
