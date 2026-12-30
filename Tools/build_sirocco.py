# -*- coding: utf-8 -*-
"""
Генератор оригинальной blockout-карты «Сирокко» (P1-05).
Планировка в духе Dust II (две точки A/B, Long, Mid, Tunnels, спавны T/CT,
Short-коннекторы), но геометрия, материалы, свет и названия — собственные.
Никакие ассеты BC_MOD / CS2 / Bodycam не используются: только /Engine/BasicShapes/Cube
и процедурные материалы /Game/Materials/M_Sirocco_*.

Карта: /Game/Maps/DeadDistrict/Blockout_Sirocco
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone1/Tools/build_sirocco.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import unreal

MAP_PATH = "/Game/Maps/DeadDistrict/Blockout_Sirocco"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
if not cube:
    raise RuntimeError("Cube mesh not found")

# --- собственные материалы «Сирокко» ----------------------------------------
MAT_PREFIX = "M_Sirocco_"


def make_material(name, color, roughness, metallic=0.0):
    path = "/Game/Materials"
    if unreal.EditorAssetLibrary.does_asset_exist(path + "/" + name):
        return unreal.load_asset(path + "/" + name)
    mat = assets.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    col = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
    col.set_editor_property("constant", unreal.LinearColor(color[0], color[1], color[2], 1.0))
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 200)
    rough.set_editor_property("r", roughness)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if metallic > 0.0:
        met = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 320)
        met.set_editor_property("r", metallic)
        mel.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, False)
    return mat


M_WALL = make_material("M_Sirocco_Wall", (0.44, 0.36, 0.26), 0.88)
M_FLOOR = make_material("M_Sirocco_Floor", (0.27, 0.22, 0.17), 0.92)
M_ROCK = make_material("M_Sirocco_Rock", (0.34, 0.29, 0.22), 0.90)
M_WOOD = make_material("M_Sirocco_Wood", (0.25, 0.17, 0.10), 0.85)
M_METAL = make_material("M_Sirocco_Metal", (0.21, 0.21, 0.23), 0.55, 0.5)
M_CLOTH = make_material("M_Sirocco_Cloth", (0.40, 0.17, 0.12), 0.95)

# --- план: прямоугольники проходимых зон (см) -------------------------------
# x0, x1, y0, y1; пересечения прямоугольников образуют проёмы/стыки.
WALKABLE = [
    ("Spawn_T", -1000.0, 1000.0, -3300.0, -2500.0),
    ("Lane_West_S", -2800.0, -900.0, -3150.0, -2650.0),
    ("Tunnels", -2800.0, -2200.0, -3150.0, 1450.0),
    ("Lane_East_S", 900.0, 2800.0, -3150.0, -2650.0),
    ("Long", 2200.0, 2800.0, -3150.0, 1500.0),
    ("Mid", -450.0, 450.0, -2650.0, 2550.0),
    ("Site_A", 1600.0, 3200.0, 1350.0, 2650.0),
    ("Site_B", -3200.0, -1600.0, 1350.0, 2650.0),
    ("Short_A", 350.0, 1700.0, 1550.0, 1950.0),
    ("Short_B_H", -1900.0, -350.0, 750.0, 1150.0),
    ("Short_B_V", -1900.0, -1500.0, 750.0, 1550.0),
    ("Spawn_CT", -1000.0, 1000.0, 2500.0, 3300.0),
    ("Connector_CT_A", 900.0, 2500.0, 2400.0, 2750.0),
    ("Connector_CT_B", -2500.0, -900.0, 2400.0, 2750.0),
]

X0, X1, Y0, Y1 = -3600.0, 3600.0, -3400.0, 3400.0
CELL = 50.0
WALL_H = 500.0


def build_solid_rects():
    """Сетка 50 см: всё вне проходимых зон — сплошные блоки-здания."""
    nx = int(round((X1 - X0) / CELL))
    ny = int(round((Y1 - Y0) / CELL))
    grid = [[False] * nx for _ in range(ny)]
    for _name, rx0, rx1, ry0, ry1 in WALKABLE:
        i0 = max(0, int(round((rx0 - X0) / CELL)))
        i1 = min(nx, int(round((rx1 - X0) / CELL)))
        j0 = max(0, int(round((ry0 - Y0) / CELL)))
        j1 = min(ny, int(round((ry1 - Y0) / CELL)))
        for j in range(j0, j1):
            row = grid[j]
            for i in range(i0, i1):
                row[i] = True

    rects = []
    prev = {}
    for j in range(ny):
        runs = []
        i = 0
        while i < nx:
            if grid[j][i]:
                i += 1
                continue
            i0 = i
            while i < nx and not grid[j][i]:
                i += 1
            runs.append((i0, i))
        cur = {}
        for key in runs:
            if key in prev:
                r = prev[key]
                r[3] = Y0 + (j + 1) * CELL
            else:
                r = [X0 + key[0] * CELL, X0 + key[1] * CELL, Y0 + j * CELL, Y0 + (j + 1) * CELL]
                rects.append(r)
            cur[key] = r
        prev = cur
    return rects


def build_map():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        # delete_asset для .umap в commandlet не убирает ассет из реестра,
        # поэтому пересборку делаем через загрузку и очистку актёров
        if not les.load_level(MAP_PATH):
            raise RuntimeError("load_level failed: " + MAP_PATH)
        for old_actor in list(eas.get_all_level_actors()):
            eas.destroy_actor(old_actor)
    elif not les.new_level(MAP_PATH):
        raise RuntimeError("new_level failed: " + MAP_PATH)

    spawned = []

    def box(label, center, size, material, collision=True, tags=None):
        a = eas.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(center[0], center[1], center[2]),
            unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
        a.set_actor_label(label)
        smc = a.static_mesh_component
        smc.set_static_mesh(cube)
        smc.set_material(0, material)
        a.set_actor_scale3d(unreal.Vector(size[0] / 100.0, size[1] / 100.0, size[2] / 100.0))
        if not collision:
            smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if tags:
            smc.set_editor_property("component_tags", [unreal.Name(t) for t in tags])
        spawned.append(a)
        return a

    # пол на всю площадку
    box("Floor", ((X0 + X1) / 2.0, (Y0 + Y1) / 2.0, -25.0),
        (X1 - X0 + 80.0, Y1 - Y0 + 80.0, 50.0), M_FLOOR)

    # сплошные блоки-здания вокруг улиц и площадок
    solid = build_solid_rects()
    for idx, (sx0, sx1, sy0, sy1) in enumerate(solid):
        mat = M_ROCK if idx % 3 else M_WALL
        box("Block_%03d" % idx,
            ((sx0 + sx1) / 2.0, (sy0 + sy1) / 2.0, WALL_H / 2.0),
            (sx1 - sx0, sy1 - sy0, WALL_H), mat)
    unreal.log("PDZ_SIROCCO: solid blocks=%d" % len(solid))

    # --- тоннели: крыша и продольная стена-разделитель (два прохода) ---------
    box("Tunnel_Roof", (-2500.0, -500.0, 400.0), (680.0, 2480.0, 40.0), M_ROCK)
    box("Tunnel_Divider", (-2500.0, -600.0, 180.0), (80.0, 2200.0, 360.0), M_ROCK)

    # --- пропсы (коллизия включена), деревянные — с тегом PDZ_Wood -----------
    props = [
        ("A_Crate_0", (2950.0, 2500.0, 60.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("A_Crate_1", (2950.0, 2500.0, 180.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("B_Crate_0", (-2950.0, 2500.0, 60.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("B_Crate_1", (-2950.0, 2500.0, 180.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("B_Crate_2", (-2830.0, 2500.0, 60.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("Long_Crate_0", (2690.0, -300.0, 60.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("Long_Barrel_0", (2250.0, 600.0, 45.0), (90.0, 90.0, 90.0), M_METAL, None),
        ("Mid_Crate_0", (340.0, 250.0, 60.0), (120.0, 120.0, 120.0), M_WOOD, ["PDZ_Wood"]),
        ("Mid_Barrel_0", (-340.0, -700.0, 45.0), (90.0, 90.0, 90.0), M_METAL, None),
        ("T_Crate_0", (850.0, -3200.0, 50.0), (100.0, 100.0, 100.0), M_WOOD, ["PDZ_Wood"]),
        ("T_Barrel_0", (-850.0, -3200.0, 45.0), (90.0, 90.0, 90.0), M_METAL, None),
        ("CT_Crate_0", (-850.0, 3200.0, 50.0), (100.0, 100.0, 100.0), M_WOOD, ["PDZ_Wood"]),
        ("CT_Barrel_0", (850.0, 3200.0, 45.0), (90.0, 90.0, 90.0), M_METAL, None),
        ("A_Cloth_0", (3050.0, 1500.0, 40.0), (160.0, 160.0, 80.0), M_CLOTH, None),
        ("B_Cloth_0", (-3050.0, 1500.0, 40.0), (160.0, 160.0, 80.0), M_CLOTH, None),
    ]
    for label, c, s, m, tags in props:
        box(label, c, s, m, collision=True, tags=tags)

    # --- маркеры зон (TargetPoint) -------------------------------------------
    zones = [
        ("Zone_Site_A", (2400.0, 1950.0, 100.0)),
        ("Zone_Site_B", (-2400.0, 1950.0, 100.0)),
        ("Zone_Long", (2500.0, 0.0, 100.0)),
        ("Zone_Mid", (0.0, 0.0, 100.0)),
        ("Zone_Tunnels", (-2330.0, -1000.0, 100.0)),
        ("Zone_Short_A", (1000.0, 1750.0, 100.0)),
        ("Zone_Short_B", (-1000.0, 950.0, 100.0)),
        ("Zone_CT_A", (1700.0, 2600.0, 100.0)),
        ("Zone_CT_B", (-1700.0, 2600.0, 100.0)),
    ]
    for label, pos in zones:
        tp = eas.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(*pos),
                                        unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
        tp.set_actor_label(label)

    # --- спавны T/CT ----------------------------------------------------------
    ps_t = eas.spawn_actor_from_class(unreal.PlayerStart,
                                      unreal.Vector(0.0, -3000.0, 110.0),
                                      unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0))
    ps_t.set_actor_label("PlayerStart_T")
    ps_ct = eas.spawn_actor_from_class(unreal.PlayerStart,
                                       unreal.Vector(0.0, 3000.0, 110.0),
                                       unreal.Rotator(roll=0.0, pitch=0.0, yaw=-90.0))
    ps_ct.set_actor_label("PlayerStart_CT")

    # --- свет: солнечный день, пустынный посёлок ------------------------------
    sun = eas.spawn_actor_from_class(unreal.DirectionalLight,
                                     unreal.Vector(0.0, 0.0, 3000.0),
                                     unreal.Rotator(roll=0.0, pitch=-38.0, yaw=35.0))
    sun.set_actor_label("Sun_Sirocco")
    sc = sun.light_component
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("intensity", 4.0)
    sc.set_editor_property("use_temperature", True)
    sc.set_editor_property("temperature", 6100.0)
    sc.set_editor_property("light_source_angle", 1.5)
    sc.set_editor_property("atmosphere_sun_light", True)

    sky_atmo = eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0),
                                          unreal.Rotator(0, 0, 0))
    sky_atmo.set_actor_label("SkyAtmosphere_Sirocco")

    clouds = eas.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0),
                                        unreal.Rotator(0, 0, 0))
    clouds.set_actor_label("VolumetricCloud_Sirocco")

    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2000),
                                     unreal.Rotator(0, 0, 0))
    sky.set_actor_label("SkyLight_Sirocco")
    skc = sky.light_component
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    skc.set_editor_property("real_time_capture", True)
    skc.set_editor_property("intensity", 1.2)

    fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 100),
                                     unreal.Rotator(0, 0, 0))
    fog.set_actor_label("Fog_Sirocco")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if fc:
        def _try_set(obj, names, value):
            for n in names:
                if hasattr(obj, n):
                    try:
                        obj.set_editor_property(n, value)
                        return True
                    except Exception:
                        pass
            return False
        _try_set(fc, ["enable_volumetric_fog"], True)
        _try_set(fc, ["fog_density", "density"], 0.008)
        _try_set(fc, ["fog_height_falloff", "height_falloff"], 0.02)
        _try_set(fc, ["volumetric_fog_distance"], 8000.0)
        _try_set(fc, ["volumetric_fog_extinction_scale"], 1.0)
        _try_set(fc, ["volumetric_fog_albedo"], unreal.Color(r=235, g=220, b=195, a=255))

    # --- Post Process Volume: собственная цветокоррекция «SiroccoGrade» ------
    ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0),
                                     unreal.Rotator(0, 0, 0))
    ppv.set_actor_label("SiroccoGrade")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")

    def pp_set(name, value):
        s.set_editor_property(name, value)
        try:
            s.set_editor_property("override_" + name, True)
        except Exception:
            pass

    pp_set("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
    pp_set("auto_exposure_min_brightness", -1.0)
    pp_set("auto_exposure_max_brightness", 3.0)
    pp_set("auto_exposure_speed_up", 3.0)
    pp_set("auto_exposure_speed_down", 1.0)
    pp_set("auto_exposure_bias", 0.2)
    pp_set("color_saturation", unreal.Vector4(0.92, 0.92, 0.92, 1.0))
    pp_set("vignette_intensity", 0.42)
    pp_set("film_grain_intensity", 0.18)
    pp_set("bloom_intensity", 0.30)
    pp_set("scene_fringe_intensity", 0.8)
    pp_set("chromatic_aberration_start_offset", 0.2)
    pp_set("sharpen", 0.35)
    ppv.set_editor_property("settings", s)

    # --- NavMeshBoundsVolume на всю площадку ----------------------------------
    nav = eas.spawn_actor_from_class(unreal.NavMeshBoundsVolume,
                                     unreal.Vector((X0 + X1) / 2.0, (Y0 + Y1) / 2.0, 300.0),
                                     unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    nav.set_actor_label("NavMeshBounds_Sirocco")
    nav.set_actor_scale3d(unreal.Vector((X1 - X0) / 200.0, (Y1 - Y0) / 200.0, 600.0 / 200.0))

    # --- GameMode по умолчанию ------------------------------------------------
    try:
        ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
        world = ues.get_editor_world() if ues else unreal.EditorLevelLibrary.get_editor_world()
        ws = world.get_world_settings()
        gm = unreal.load_class(None, "/Script/ProjectDeadZone.PDZGameMode")
        if gm:
            ws.set_editor_property("default_game_mode", gm)
    except Exception as e:
        unreal.log("PDZ_SIROCCO: world settings game mode skipped: %s" % e)

    saved = les.save_current_level()
    unreal.log("PDZ_SIROCCO: saved=%s actors=%d zones=%d" % (saved, len(spawned), len(zones)))


build_map()
