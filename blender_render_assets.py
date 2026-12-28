import bpy, bmesh, math, os, sys
from mathutils import Vector

OUT = "/workspace/nsb-wiretap/Assets/_blender_raw"
os.makedirs(OUT, exist_ok=True)
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["all"]

def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def setup_cycles(samples, rx, ry, transparent=True):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.glossy_bounces = 4
    sc.render.resolution_x = rx
    sc.render.resolution_y = ry
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = transparent
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    sc.view_settings.view_transform = 'AgX'
    try:
        sc.view_settings.look = 'AgX - Punchy'
    except Exception:
        pass
    w = bpy.data.worlds.new("W")
    sc.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes["Background"]
    bg.inputs["Color"].default_value = (0.05, 0.055, 0.065, 1)
    bg.inputs["Strength"].default_value = 0.8
    return sc

def cam(ortho_scale, loc=(0, 0, 8)):
    cd = bpy.data.cameras.new("C"); cd.type = 'ORTHO'; cd.ortho_scale = ortho_scale
    co = bpy.data.objects.new("C", cd); bpy.context.collection.objects.link(co)
    co.location = loc; bpy.context.scene.camera = co
    return co

def area(name, loc, rot, energy, size, color=(1, 1, 1), size_y=None):
    ld = bpy.data.lights.new(name, 'AREA'); ld.energy = energy; ld.color = color
    if size_y: ld.shape = 'RECTANGLE'; ld.size = size; ld.size_y = size_y
    else: ld.size = size
    lo = bpy.data.objects.new(name, ld); bpy.context.collection.objects.link(lo)
    lo.location = loc; lo.rotation_euler = tuple(math.radians(a) for a in rot)
    return lo

def brushed(name, color, rough=0.32, stretch=18.0, bump=0.12, vertical=False):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    b = nt.nodes.new("ShaderNodeBsdfPrincipled")
    b.inputs["Base Color"].default_value = (*color, 1)
    b.inputs["Metallic"].default_value = 1.0
    b.inputs["Roughness"].default_value = rough
    if "Anisotropic" in b.inputs:
        b.inputs["Anisotropic"].default_value = 0.75
    tc = nt.nodes.new("ShaderNodeTexCoord")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (1.0, stretch, 1.0) if vertical else (stretch, 1.0, 1.0)
    nt.links.new(tc.outputs["Object"], mp.inputs["Vector"])
    n = nt.nodes.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = 60.0
    n.inputs["Detail"].default_value = 6.0
    n.inputs["Roughness"].default_value = 0.7
    nt.links.new(mp.outputs["Vector"], n.inputs["Vector"])
    bp = nt.nodes.new("ShaderNodeBump")
    bp.inputs["Strength"].default_value = bump
    bp.inputs["Distance"].default_value = 0.002
    nt.links.new(n.outputs["Fac"], bp.inputs["Height"])
    nt.links.new(bp.outputs["Normal"], b.inputs["Normal"])
    # roughness variation along the brush
    rr = nt.nodes.new("ShaderNodeMapRange")
    rr.inputs["To Min"].default_value = rough * 0.7
    rr.inputs["To Max"].default_value = rough * 1.35
    nt.links.new(n.outputs["Fac"], rr.inputs["Value"])
    nt.links.new(rr.outputs["Result"], b.inputs["Roughness"])
    nt.links.new(b.outputs["BSDF"], out.inputs["Surface"])
    return m

def plain(name, color, metallic=0.9, rough=0.4):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*color, 1)
    b.inputs["Metallic"].default_value = metallic
    b.inputs["Roughness"].default_value = rough
    return m

def emit(name, color, strength):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    e = nt.nodes.new("ShaderNodeEmission")
    e.inputs["Color"].default_value = (*color, 1)
    e.inputs["Strength"].default_value = strength
    nt.links.new(e.outputs["Emission"], out.inputs["Surface"])
    return m

def box(name, loc, dims, mat, bevel=0.0, segs=3):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object; o.name = name
    o.scale = dims
    bpy.ops.object.transform_apply(scale=True)
    if bevel > 0:
        bv = o.modifiers.new("B", 'BEVEL'); bv.width = bevel; bv.segments = segs
        bv.limit_method = 'ANGLE'
    o.data.materials.append(mat)
    return o

def cyl(name, loc, r, depth, mat, verts=48):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=depth, location=loc)
    o = bpy.context.active_object; o.name = name
    o.data.materials.append(mat)
    for p in o.data.polygons: p.use_smooth = True
    return o

# Pixel -> world mapping for 1920x1240 chassis. ortho_scale = 19.2 across width
PX = 19.2 / 1920.0
def P(px, py):
    return ((px - 960.0) * PX, (620.0 - py) * PX)

# ---------------------------------------------------------------- CHASSIS
def render_chassis():
    clear_scene()
    sc = setup_cycles(96, 1920, 1240, transparent=False)
    cam(19.2)
    area("Key", (-6, 7, 9), (-32, -25, 0), 2600, 9, (1.0, 0.97, 0.93), 5)
    area("Fill", (8, -5, 7), (35, 40, 0), 900, 8, (0.75, 0.84, 1.0), 5)
    area("Top", (0, 0, 10), (0, 0, 0), 500, 14, (0.95, 0.97, 1.0), 8)
    area("Strip", (-2, 9, 3.0), (-70, 0, 0), 700, 16, (1, 1, 1), 0.6)

    steel = brushed("BrushedDark", (0.085, 0.09, 0.10), 0.34, 22.0, 0.18)
    steel_ear = brushed("Ear", (0.035, 0.037, 0.042), 0.42, 14.0, 0.15, vertical=True)
    panel = brushed("Panel", (0.05, 0.053, 0.06), 0.40, 18.0, 0.12)
    recess = plain("Recess", (0.012, 0.013, 0.016), 0.6, 0.55)
    edge = plain("Edge", (0.22, 0.23, 0.25), 1.0, 0.25)
    screw = plain("Screw", (0.35, 0.36, 0.39), 1.0, 0.22)
    slot = plain("Slot", (0.004, 0.004, 0.005), 0.3, 0.7)

    box("Base", (0, 0, -0.1), (19.4, 12.6, 0.2), steel, 0.0)

    def plate(px0, py0, px1, py1, z, h, mat, bev=0.012):
        (x0, y1) = P(px0, py0); (x1, y0) = P(px1, py1)
        return box("plate", ((x0 + x1) / 2, (y0 + y1) / 2, z + h / 2), (x1 - x0, y1 - y0, h), mat, bev, 2)

    # Rack ears (raised slightly, vertical brush)
    plate(0, 0, 52, 1240, 0.0, 0.05, steel_ear)
    plate(1868, 0, 1920, 1240, 0.0, 0.05, steel_ear)
    # header plate
    plate(54, 0, 1866, 146, 0.0, 0.025, panel)
    # recessed wells: cut look by lowered dark plates sitting in frames
    wells = [
        (76, 172, 636, 556),     # left VU
        (1284, 172, 1844, 556),  # right VU
        (656, 172, 1264, 556),   # smoked display
        (76, 576, 1844, 716),    # phone selector bank
        (76, 736, 1600, 1204),   # knob deck
        (1616, 736, 1844, 1204), # LED meters
    ]
    for (a, b, c, d) in wells:
        # frame lip
        plate(a - 8, b - 8, c + 8, d + 8, 0.0, 0.045, edge, 0.008)
        plate(a - 3, b - 3, c + 3, d + 3, 0.0, 0.05, recess, 0.004)
        plate(a, b, c, d, 0.0, 0.03, panel, 0.003)

    # rack slots
    for sx in (26, 1894):
        for sy in (330, 910):
            (x, y) = P(sx, sy)
            box("slot", (x, y, 0.05), (28 * PX, 64 * PX, 0.02), slot)
            box("slotlip", (x, y, 0.045), (36 * PX, 72 * PX, 0.012), edge)

    # small panel screws at corners of wells (chrome hex heads)
    for (a, b, c, d) in wells:
        for (sx, sy) in ((a - 5, b - 5), (c + 5, b - 5), (a - 5, d + 5), (c + 5, d + 5)):
            (x, y) = P(sx, sy)
            cyl("scr", (x, y, 0.055), 0.028, 0.02, screw, 6)

    # vent slots on header right? no, keep clean
    sc.render.filepath = os.path.join(OUT, "chassis_cycles.png")
    bpy.ops.render.render(write_still=True)

# ---------------------------------------------------------------- SELECTOR KEYS
def render_key(state):
    clear_scene()
    sc = setup_cycles(128, 300, 220, transparent=True)
    cam(3.3)
    area("Key", (-3, 3.2, 4.5), (-34, -30, 0), 420, 3.5, (1, 0.97, 0.93))
    area("Rim", (3.2, -2.6, 3), (42, 40, 0), 160, 3, (0.72, 0.85, 1.0))
    area("Top", (0, 0.5, 6), (-6, 0, 0), 120, 5, (1, 1, 1))
    bpy.ops.mesh.primitive_plane_add(size=12, location=(0, 0, 0))
    bpy.context.active_object.is_shadow_catcher = True

    housing = brushed("Housing", (0.06, 0.063, 0.07), 0.36, 10.0, 0.15)
    frame = plain("Frame", (0.30, 0.31, 0.34), 1.0, 0.24)
    dark = plain("Dark", (0.02, 0.02, 0.024), 0.7, 0.5)
    cap_off = brushed("CapOff", (0.10, 0.105, 0.115), 0.30, 8.0, 0.10)
    cap_on = plain("CapOn", (0.12, 0.10, 0.07), 0.2, 0.35)
    led_off = plain("LedOff", (0.05, 0.035, 0.02), 0.1, 0.3)
    amber = emit("Amber", (1.0, 0.55, 0.08), 14.0)
    amber_cap = emit("AmberCap", (1.0, 0.62, 0.18), 1.6)

    on = state == "on"
    box("housing", (0, 0, 0.08), (3.0, 2.0, 0.16), housing, 0.03)
    box("frame", (0, 0, 0.17), (2.72, 1.72, 0.06), frame, 0.015)
    box("gap", (0, 0, 0.20), (2.56, 1.56, 0.05), dark, 0.0)
    z = 0.20 if on else 0.27
    cap = box("cap", (0, 0, z + 0.08), (2.42, 1.42, 0.16), amber_cap if on else cap_off, 0.035, 4)
    # square LED indicator window in the cap (top strip)
    box("ledwell", (0, 0.46, z + 0.165), (1.7, 0.20, 0.012), dark)
    box("led", (0, 0.46, z + 0.172), (1.6, 0.13, 0.012), amber if on else led_off)
    # engraved horizontal grip lines on lower cap
    groove = plain("Groove", (0.03, 0.03, 0.035), 0.8, 0.5)
    for gy in (-0.12, -0.30, -0.48):
        box("grv", (0, gy, z + 0.162), (1.9, 0.035, 0.01), groove)
    if on:
        # glow spill light
        pl = bpy.data.lights.new("glow", 'AREA'); pl.energy = 6; pl.color = (1.0, 0.6, 0.15); pl.size = 2.0
        po = bpy.data.objects.new("glow", pl); bpy.context.collection.objects.link(po)
        po.location = (0, 0, 0.9)
    sc.render.filepath = os.path.join(OUT, f"key_{state}.png")
    bpy.ops.render.render(write_still=True)

# ---------------------------------------------------------------- BYPASS / SMALL SWITCH
def render_switch(state):
    clear_scene()
    sc = setup_cycles(96, 260, 120, transparent=True)
    cam(2.9)
    area("Key", (-3, 3.2, 4.5), (-34, -30, 0), 380, 3.5, (1, 0.97, 0.93))
    area("Rim", (3.2, -2.6, 3), (42, 40, 0), 140, 3, (0.72, 0.85, 1.0))
    bpy.ops.mesh.primitive_plane_add(size=12, location=(0, 0, 0))
    bpy.context.active_object.is_shadow_catcher = True
    housing = brushed("Housing", (0.06, 0.063, 0.07), 0.36, 10.0, 0.15)
    frame = plain("Frame", (0.30, 0.31, 0.34), 1.0, 0.24)
    dark = plain("Dark", (0.02, 0.02, 0.024), 0.7, 0.5)
    cap = brushed("Cap", (0.11, 0.115, 0.125), 0.30, 8.0, 0.10)
    red = emit("Red", (1.0, 0.12, 0.06), 16.0)
    ledoff = plain("LedOff", (0.06, 0.02, 0.02), 0.1, 0.3)
    on = state == "on"
    box("housing", (0, 0, 0.08), (2.7, 1.0, 0.16), housing, 0.03)
    box("frame", (0, 0, 0.17), (2.5, 0.84, 0.05), frame, 0.012)
    box("cap", (0, 0, 0.25 if not on else 0.21), (2.36, 0.70, 0.12), cap, 0.03, 4)
    box("led", (-0.92, 0, 0.315 if not on else 0.275), (0.16, 0.16, 0.012), red if on else ledoff)
    sc.render.filepath = os.path.join(OUT, f"switch_{state}.png")
    bpy.ops.render.render(write_still=True)

if "chassis" in ARGS or "all" in ARGS: render_chassis()
if "keys" in ARGS or "all" in ARGS:
    render_key("off"); render_key("on")
if "switch" in ARGS or "all" in ARGS:
    render_switch("off"); render_switch("on")
print("DONE")
