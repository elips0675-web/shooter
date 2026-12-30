# -*- coding: utf-8 -*-
"""
Генератор оригинальных процедурных PNG-текстур и обновление материалов (v0.7).
- Рисует 14 бесшовных текстур 256x256 в Tools/Textures/ (чистый Python, без
  внешних библиотек и без чужих ассетов; лицензия — «Оригинал»).
- Импортирует их в /Game/Textures/.
- Пересобирает материалы M_Grey_* и M_Sirocco_* с world-aligned трипланарной
  проекцией (без растяжения на масштабированных кубах), создаёт материалы
  оружия M_Weapon_Metal / M_Weapon_Polymer.
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone1/Tools/build_textures.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import os
import math
import struct
import zlib
import unreal

TEX_DIR = "D:/DEAD ZONE/ProjectDeadZone1/Tools/Textures"
SIZE = 256


# --- PNG + бесшовный процедурный шум -----------------------------------------
def write_png(path, width, height, rgb):
    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)
        raw.extend(rgb[y * stride:(y + 1) * stride])

    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        c += struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
        return c

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def hashv(ix, iy, seed):
    n = (ix * 374761393 + iy * 668265263 + seed * 1013904223) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) & 0xFFFFFFFF
    n = (n * 1274126177) & 0xFFFFFFFF
    n = (n ^ (n >> 16)) & 0xFFFFFFFF
    return n / 4294967295.0


def vnoise(x, y, period, seed):
    fx = x * period
    fy = y * period
    ix = int(math.floor(fx))
    iy = int(math.floor(fy))
    tx = fx - ix
    ty = fy - iy
    sx = tx * tx * (3.0 - 2.0 * tx)
    sy = ty * ty * (3.0 - 2.0 * ty)
    x0 = ix % period
    x1 = (ix + 1) % period
    y0 = iy % period
    y1 = (iy + 1) % period
    a = hashv(x0, y0, seed)
    b = hashv(x1, y0, seed)
    c = hashv(x0, y1, seed)
    d = hashv(x1, y1, seed)
    top = a + (b - a) * sx
    bot = c + (d - c) * sx
    return top + (bot - top) * sy


def fbm(x, y, period, seed, octaves=3):
    amp = 1.0
    tot = 0.0
    norm = 0.0
    p = period
    for o in range(octaves):
        tot += amp * vnoise(x, y, p, seed + o * 31)
        norm += amp
        amp *= 0.5
        p *= 2
    return tot / norm


def lerp(a, b, t):
    return a + (b - a) * t


def clamp_byte(v):
    if v < 0.0:
        return 0
    if v > 255.0:
        return 255
    return int(v)


def brick_field(u, v, cols, rows, seed, mortar_x=0.035, mortar_y=0.09):
    fy = v * rows
    row = int(math.floor(fy))
    ty = fy - row
    fx = u * cols + (0.5 if (row % 2) else 0.0)
    col = int(math.floor(fx))
    tx = fx - col
    ex = min(tx, 1.0 - tx)
    ey = min(ty, 1.0 - ty)
    mortar = ex < mortar_x or ey < mortar_y
    shade = hashv(col % cols, row % rows, seed)
    return mortar, shade, tx, ty


def gen_texture(kind):
    S = SIZE
    rgb = bytearray(S * S * 3)
    i = 0

    def put(u, v):
        nonlocal i
        if kind == "concrete_wall":
            mortar, shade, tx, ty = brick_field(u, v, 4, 8, 11, 0.025, 0.06)
            grain = fbm(u, v, 12, 3)
            base = 122.0 + 18.0 * shade + 34.0 * (grain - 0.5)
            if mortar:
                base *= 0.62
            r, g, b = base * 1.00, base * 1.01, base * 0.99
        elif kind == "concrete_floor":
            mortar, shade, tx, ty = brick_field(u, v, 4, 4, 21, 0.018, 0.018)
            grain = fbm(u, v, 14, 5)
            stain = fbm(u, v, 3, 9)
            base = 96.0 + 12.0 * shade + 36.0 * (grain - 0.5) + 18.0 * (stain - 0.5)
            if mortar:
                base *= 0.55
            r, g, b = base * 1.00, base * 1.00, base * 0.98
        elif kind == "concrete_ceiling":
            mortar, shade, tx, ty = brick_field(u, v, 4, 6, 31, 0.025, 0.06)
            grain = fbm(u, v, 10, 7)
            base = 100.0 + 34.0 * shade + 30.0 * (grain - 0.5)
            if mortar:
                base *= 0.6
            r, g, b = base * 0.98, base * 1.00, base * 1.00
        elif kind == "concrete_prop":
            grain = fbm(u, v, 9, 13)
            speck = vnoise(u, v, 48, 17)
            base = 126.0 + 46.0 * (grain - 0.5) + 18.0 * (speck - 0.5)
            r, g, b = base * 1.02, base * 1.00, base * 0.94
        elif kind == "metal_rust":
            grain = fbm(u, v, 16, 23)
            rust = fbm(u, v, 4, 29)
            rivet = False
            cu = (u * 4.0) % 1.0 - 0.5
            cv = (v * 4.0) % 1.0 - 0.5
            d = (cu * cu + cv * cv) ** 0.5
            if 0.10 < d < 0.17:
                rivet = True
            base = 94.0 + 34.0 * (grain - 0.5)
            r, g, b = base * 0.98, base * 1.00, base * 1.04
            if rust > 0.53:
                t = min(1.0, (rust - 0.53) * 4.0)
                r = lerp(r, 128.0 + 30.0 * (grain - 0.5), t)
                g = lerp(g, 74.0 + 20.0 * (grain - 0.5), t)
                b = lerp(b, 40.0 + 12.0 * (grain - 0.5), t)
            if rivet:
                r *= 0.65
                g *= 0.65
                b *= 0.65
        elif kind == "wood_crate":
            fx = u * 5.0
            col = int(math.floor(fx))
            tx = fx - col
            seam = min(tx, 1.0 - tx) < 0.045
            shade = hashv(col % 5, 0, 37)
            grain = fbm(u, v, 8, 41)
            lines = 0.5 + 0.5 * math.sin((u * 30.0 + v * 3.0 + grain * 2.5) * 2.0 * math.pi)
            t = 0.70 + 0.25 * shade + 0.22 * lines - 0.25 * grain
            r, g, b = 142.0 * t, 105.0 * t, 64.0 * t
            if seam:
                r *= 0.45
                g *= 0.45
                b *= 0.45
        elif kind == "sandstone_wall":
            mortar, shade, tx, ty = brick_field(u, v, 4, 8, 43, 0.030, 0.075)
            grain = fbm(u, v, 11, 47)
            base = 162.0 + 16.0 * shade + 42.0 * (grain - 0.5)
            if mortar:
                r, g, b = base * 0.58, base * 0.55, base * 0.50
            else:
                r, g, b = base * 1.18, base * 1.02, base * 0.76
        elif kind == "sandstone_floor":
            mortar, shade, tx, ty = brick_field(u, v, 4, 4, 53, 0.020, 0.020)
            grain = fbm(u, v, 13, 57)
            stain = fbm(u, v, 3, 59)
            base = 136.0 + 12.0 * shade + 36.0 * (grain - 0.5) + 20.0 * (stain - 0.5)
            if mortar:
                base *= 0.58
            r, g, b = base * 1.22, base * 1.03, base * 0.74
        elif kind == "rock_sandstone":
            grain = fbm(u, v, 8, 61)
            strata = 0.5 + 0.5 * math.sin((v * 7.0 + 0.45 * fbm(u, v, 3, 63)) * 2.0 * math.pi)
            t = 0.55 + 0.45 * grain + 0.25 * (strata - 0.5)
            r, g, b = 152.0 * t, 124.0 * t, 86.0 * t
        elif kind == "wood_plank":
            fx = u * 6.0
            col = int(math.floor(fx))
            tx = fx - col
            seam = min(tx, 1.0 - tx) < 0.05
            shade = hashv(col % 6, 0, 67)
            grain = fbm(u, v, 7, 71)
            lines = 0.5 + 0.5 * math.sin((u * 36.0 + v * 2.0 + grain * 2.0) * 2.0 * math.pi)
            t = 0.66 + 0.28 * shade + 0.24 * lines - 0.22 * grain
            r, g, b = 132.0 * t, 90.0 * t, 50.0 * t
            if seam:
                r *= 0.42
                g *= 0.42
                b *= 0.42
        elif kind == "metal_dark":
            grain = fbm(u, v, 18, 73)
            brushed = 0.5 + 0.5 * math.sin((v * 70.0 + grain * 0.6) * 2.0 * math.pi)
            cu = (u * 4.0) % 1.0 - 0.5
            cv = (v * 4.0) % 1.0 - 0.5
            d = (cu * cu + cv * cv) ** 0.5
            base = 72.0 + 26.0 * (grain - 0.5) + 14.0 * (brushed - 0.5)
            if 0.10 < d < 0.17:
                base *= 0.62
            r, g, b = base * 0.98, base * 1.00, base * 1.05
        elif kind == "cloth_red":
            weave = math.sin(u * 2.0 * math.pi * 24.0) * math.sin(v * 2.0 * math.pi * 24.0)
            grain = fbm(u, v, 9, 79)
            t = 0.78 + 0.12 * weave + 0.30 * (grain - 0.5)
            r, g, b = 138.0 * t, 56.0 * t, 40.0 * t
        elif kind == "gun_metal":
            grain = fbm(u, v, 20, 83)
            brushed = 0.5 + 0.5 * math.sin((v * 80.0 + grain * 0.8) * 2.0 * math.pi)
            base = 78.0 + 22.0 * (grain - 0.5) + 18.0 * (brushed - 0.5)
            r, g, b = base * 0.98, base * 1.00, base * 1.06
        else:  # gun_polymer
            grain = fbm(u, v, 24, 89)
            stipple = vnoise(u, v, 64, 97)
            base = 48.0 + 16.0 * (grain - 0.5) + 18.0 * (stipple - 0.5)
            r, g, b = base * 1.00, base * 1.00, base * 1.03
        rgb[i] = clamp_byte(r)
        rgb[i + 1] = clamp_byte(g)
        rgb[i + 2] = clamp_byte(b)
        i += 3

    for py in range(S):
        v = (py + 0.5) / S
        for px in range(S):
            put((px + 0.5) / S, v)
    return rgb


TEXTURES = [
    "concrete_wall", "concrete_floor", "concrete_ceiling", "concrete_prop",
    "metal_rust", "wood_crate", "sandstone_wall", "sandstone_floor",
    "rock_sandstone", "wood_plank", "metal_dark", "cloth_red",
    "gun_metal", "gun_polymer",
]


def tex_asset_name(kind):
    return "T_" + "".join(p.capitalize() for p in kind.split("_"))


def generate_and_import():
    if not os.path.isdir(TEX_DIR):
        os.makedirs(TEX_DIR)
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for kind in TEXTURES:
        name = tex_asset_name(kind)
        path = TEX_DIR + "/" + name + ".png"
        write_png(path, SIZE, SIZE, gen_texture(kind))
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", "/Game/Textures")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    assets.import_asset_tasks(tasks)
    ok = 0
    for kind in TEXTURES:
        name = tex_asset_name(kind)
        if unreal.EditorAssetLibrary.does_asset_exist("/Game/Textures/" + name):
            ok += 1
        else:
            unreal.log_error("PDZ_TEX: import failed: " + name)
    unreal.log("PDZ_TEX: generated=%d imported=%d" % (len(TEXTURES), ok))


# --- материалы с world-aligned трипланарной проекцией ------------------------
mel = unreal.MaterialEditingLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()


def make_textured_material(name, tex_name, tile_cm, roughness, metallic=0.0):
    path = "/Game/Materials/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mat = unreal.load_asset(path)
        # Повторный запуск идемпотентен: граф материалов не пересобираем.
        # delete_all_material_expressions падает с assert !IsRooted() на
        # M_Weapon_* (их держит CDO PDZWeaponBase), а текстуры обновляются
        # импортом PNG выше.
        if mat and mel.get_num_material_expressions(mat) > 0:
            unreal.log("PDZ_TEX: material %s already built (expr=%d), skip" %
                       (name, mel.get_num_material_expressions(mat)))
            return mat
        mel.delete_all_material_expressions(mat)
    else:
        mat = assets.create_asset(name, "/Game/Materials", unreal.Material,
                                  unreal.MaterialFactoryNew())
    tex = unreal.load_asset("/Game/Textures/" + tex_name)
    if not mat or not tex:
        unreal.log_error("PDZ_TEX: material/tex missing: %s / %s" % (name, tex_name))
        return None

    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1400, 0)
    scale = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -1400, 150)
    scale.set_editor_property("r", 1.0 / tile_cm)
    scaled = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -1200, 0)
    mel.connect_material_expressions(wp, "XYZ", scaled, "A")
    mel.connect_material_expressions(scale, "", scaled, "B")

    # три плоскости проекции: XY (пол/крыши), XZ (стены по Y), YZ (стены по X)
    planes = [
        ("XY", (True, True, False, False), -1000, -300),
        ("XZ", (True, False, True, False), -1000, 0),
        ("YZ", (False, True, True, False), -1000, 300),
    ]
    normal = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -1400, 500)
    absn = mel.create_material_expression(mat, unreal.MaterialExpressionAbs, -1200, 500)
    mel.connect_material_expressions(normal, "", absn, "Input")

    sum_node = None
    for idx, (plane, mask, px, py) in enumerate(planes):
        m = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, px, py)
        m.set_editor_property("r", mask[0])
        m.set_editor_property("g", mask[1])
        m.set_editor_property("b", mask[2])
        m.set_editor_property("a", mask[3])
        mel.connect_material_expressions(scaled, "", m, "Input")

        ts = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, px + 300, py)
        ts.set_editor_property("texture", tex)
        mel.connect_material_expressions(m, "", ts, "UVs")

        wmask = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, px + 300, py + 180)
        wmask.set_editor_property("r", idx == 0)
        wmask.set_editor_property("g", idx == 1)
        wmask.set_editor_property("b", idx == 2)
        wmask.set_editor_property("a", False)
        mel.connect_material_expressions(absn, "", wmask, "Input")

        mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, px + 650, py)
        mel.connect_material_expressions(ts, "RGB", mul, "A")
        mel.connect_material_expressions(wmask, "", mul, "B")

        if sum_node is None:
            sum_node = mul
        else:
            add = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, px + 850, py)
            mel.connect_material_expressions(sum_node, "", add, "A")
            mel.connect_material_expressions(mul, "", add, "B")
            sum_node = add

    mel.connect_material_property(sum_node, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 500)
    rough.set_editor_property("r", roughness)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if metallic > 0.0:
        met = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 620)
        met.set_editor_property("r", metallic)
        mel.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)

    mel.recompile_material(mat)
    errs = []
    try:
        errs = list(mel.get_material_error_expressions(mat))
    except Exception:
        pass
    unreal.log("PDZ_TEX: material %s <- %s tile=%.0fcm errors=%d" %
               (name, tex_name, tile_cm, len(errs)))
    unreal.EditorAssetLibrary.save_loaded_asset(mat, False)
    return mat


# (имя материала, текстура, размер тайла в см, шероховатость, металличность)
MATERIALS = [
    ("M_Grey_Wall", "T_ConcreteWall", 200.0, 0.86, 0.0),
    ("M_Grey_Floor", "T_ConcreteFloor", 350.0, 0.90, 0.0),
    ("M_Grey_Ceiling", "T_ConcreteCeiling", 300.0, 0.92, 0.0),
    ("M_Grey_Metal", "T_MetalRust", 200.0, 0.55, 0.5),
    ("M_Grey_Prop", "T_ConcreteProp", 150.0, 0.82, 0.0),
    ("M_Grey_Wood", "T_WoodCrate", 160.0, 0.85, 0.0),
    ("M_Sirocco_Wall", "T_SandstoneWall", 220.0, 0.88, 0.0),
    ("M_Sirocco_Floor", "T_SandstoneFloor", 400.0, 0.92, 0.0),
    ("M_Sirocco_Rock", "T_RockSandstone", 300.0, 0.90, 0.0),
    ("M_Sirocco_Wood", "T_WoodPlank", 160.0, 0.85, 0.0),
    ("M_Sirocco_Metal", "T_MetalDark", 180.0, 0.55, 0.5),
    ("M_Sirocco_Cloth", "T_ClothRed", 120.0, 0.95, 0.0),
    ("M_Weapon_Metal", "T_GunMetal", 40.0, 0.40, 0.8),
    ("M_Weapon_Polymer", "T_GunPolymer", 30.0, 0.75, 0.0),
]

generate_and_import()
for args in MATERIALS:
    make_textured_material(*args)
unreal.log("PDZ_TEX: DONE")
