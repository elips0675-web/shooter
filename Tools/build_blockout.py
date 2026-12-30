# -*- coding: utf-8 -*-
"""
Генератор blockout-карт «Заброшенный цех» (зона D «Центральный завод»).
Создаёт два уровня:
  /Game/Maps/DeadDistrict/Blockout        — пасмурный день (основная)
  /Game/Maps/DeadDistrict/Blockout_Night  — ночь
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone/Tools/build_blockout.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import unreal

MAP_DAY = "/Game/Maps/DeadDistrict/Blockout"
MAP_NIGHT = "/Game/Maps/DeadDistrict/Blockout_Night"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
if not cube:
    raise RuntimeError("Cube mesh not found")


# --- материалы (серые тона, разная шероховатость) ----------------------------
def make_grey_material(name, color, roughness, metallic=0.0):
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


M_WALL = make_grey_material("M_Grey_Wall", (0.30, 0.31, 0.32), 0.85)
M_FLOOR = make_grey_material("M_Grey_Floor", (0.14, 0.145, 0.15), 0.90)
M_CEIL = make_grey_material("M_Grey_Ceiling", (0.20, 0.205, 0.21), 0.90)
M_METAL = make_grey_material("M_Grey_Metal", (0.24, 0.25, 0.27), 0.55, 0.6)
M_PROP = make_grey_material("M_Grey_Prop", (0.34, 0.34, 0.35), 0.80)
M_WOOD = make_grey_material("M_Grey_Wood", (0.27, 0.24, 0.21), 0.85)


# --- P1-03: пост-процесс материал «лёгкий рыбий глаз» ------------------------
def make_bodycam_pp_material():
    path = "/Game/Materials/M_PP_Bodycam"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    try:
        mat = assets.create_asset("M_PP_Bodycam", "/Game/Materials",
                                  unreal.Material, unreal.MaterialFactoryNew())
        mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
        mat.set_editor_property("blendable_location",
                                unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
        sp = mel.create_material_expression(mat, unreal.MaterialExpressionScreenPosition, -900, 0)
        custom = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -600, 0)
        custom.set_editor_property(
            "code",
            "float2 c = UV - 0.5; float r2 = dot(c, c); "
            "return 0.5 + c * (1.0 + 0.10 * r2);")
        custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", "UV")
        custom.set_editor_property("inputs", [ci])
        ok1 = mel.connect_material_expressions(sp, "ViewportUV", custom, "UV")
        st = mel.create_material_expression(mat, unreal.MaterialExpressionSceneTexture, -300, 0)
        st.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
        ok2 = mel.connect_material_expressions(custom, "", st, "UVs")
        ok3 = mel.connect_material_property(st, "Color", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        unreal.log("PDZ_MAP: PP material links uv=%s scene=%s emissive=%s" % (ok1, ok2, ok3))
        mel.recompile_material(mat)
        unreal.EditorAssetLibrary.save_loaded_asset(mat, False)
        return mat
    except Exception as e:
        unreal.log("PDZ_MAP: PP material skipped: %s" % e)
        return None


M_PP_BODYCAM = make_bodycam_pp_material()


def build_map(map_path, mode):
    # чистим старый уровень, если пересобираем
    if unreal.EditorAssetLibrary.does_asset_exist(map_path):
        unreal.EditorAssetLibrary.delete_asset(map_path)
    if not les.new_level(map_path):
        raise RuntimeError("new_level failed: " + map_path)

    spawned = []

    def box(label, center, size, material, collision=True, tags=None):
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor,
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

    # размеры цеха (см): интерьер 4000 x 2400, высота 900
    HX, HY, H = 2000.0, 1200.0, 900.0
    T = 40.0  # толщина стен
    # пристройка-склад с востока: интерьер x 2040..3040, y -1200..1200
    AX0, AX1 = HX + T, HX + T + 1000.0

    # пол, потолок (зал + склад)
    box("Floor", (0, 0, -25), (4500, 2900, 50), M_FLOOR)
    box("Ceiling", (0, 0, H + 25), (4080, 2480, 50), M_CEIL)
    box("Annex_Floor", ((AX0 + AX1) / 2.0, 0, -25), (AX1 - AX0 + 80.0, 2900, 50), M_FLOOR)
    box("Annex_Ceiling", ((AX0 + AX1) / 2.0, 0, H + 25), (AX1 - AX0 + 80.0, 2480, 50), M_CEIL)

    # --- северная стена (y=+1220) с 8 оконными проёмами ---------------------
    box("N_Wall_Sill", (0, HY + 20, 75), (4080, T, 150), M_WALL)
    box("N_Wall_Top", (0, HY + 20, 750), (4080, T, 300), M_WALL)
    bay_w, pier_w = 500.0, 140.0
    for i in range(9):
        x = -HX + i * bay_w
        box("N_Pier_%d" % i, (x, HY + 20, 300), (pier_w, T, 600), M_WALL)

    # --- южная стена (y=-1220): дверной проём 500x450 ------------------------
    door_w, door_h = 500.0, 450.0
    side_w = ((2 * HX) - door_w) / 2.0
    box("S_Wall_L", (-(door_w / 2.0 + side_w / 2.0), -HY - 20, H / 2.0), (side_w, T, H), M_WALL)
    box("S_Wall_R", ((door_w / 2.0 + side_w / 2.0), -HY - 20, H / 2.0), (side_w, T, H), M_WALL)
    box("S_Wall_OverDoor", (0, -HY - 20, door_h + (H - door_h) / 2.0), (door_w + 80, T, H - door_h), M_WALL)

    # --- восточная стена: два прохода в склад (y=-750 и y=+750) --------------
    box("E_Wall_Seg0", (HX + 20, -1075, H / 2.0), (T, 250, H), M_WALL)
    box("E_Wall_Seg1", (HX + 20, 0, H / 2.0), (T, 1100, H), M_WALL)
    box("E_Wall_Seg2", (HX + 20, 1075, H / 2.0), (T, 250, H), M_WALL)
    box("E_DoorS_Lintel", (HX + 20, -750, 700), (T, 400, 400), M_WALL)
    box("E_DoorN_Lintel", (HX + 20, 750, 700), (T, 400, 400), M_WALL)
    box("W_Wall", (-HX - 20, 0, H / 2.0), (T, 2480, H), M_WALL)

    # --- склад-пристройка (второй маршрут вокруг цеха) -----------------------
    box("Annex_E_Wall", (AX1 + 20, 0, H / 2.0), (T, 2480, H), M_WALL)
    box("Annex_N_Wall", (2560, HY + 20, H / 2.0), (1040, T, H), M_WALL)
    box("Annex_S_Wall", (2560, -HY - 20, H / 2.0), (1040, T, H), M_WALL)

    # --- балки под потолком --------------------------------------------------
    for i, x in enumerate([-1600, -800, 0, 800, 1600]):
        box("Beam_%d" % i, (x, 0, H - 35), (4000, 30, 70), M_METAL)

    # --- колонны ------------------------------------------------------------
    col_i = 0
    for x in [-1600, -800, 0, 800, 1600]:
        for y in [-450, 450]:
            box("Column_%d" % col_i, (x, y, H / 2.0), (70, 70, H), M_METAL)
            col_i += 1

    # --- пропсы (серые коробки), часть — деревянные ящики с тегом PDZ_Wood --
    props = [
        ("Crate_0", (-1300, 550, 60), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Crate_1", (-1160, 570, 60), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Crate_2", (-1230, 560, 180), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Crate_3", (900, -520, 60), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Crate_4", (900, -520, 180), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Crate_5", (1300, 780, 60), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
        ("Machine_A", (1400, 350, 130), (500, 280, 260), M_METAL, None),
        ("Machine_B", (1400, -200, 90), (340, 300, 180), M_METAL, None),
        ("Container_0", (700, 950, 130), (600, 240, 260), M_METAL, None),
        ("Container_1", (-1500, -800, 130), (600, 240, 260), M_METAL, None),
        ("Barrel_0", (-300, 900, 45), (90, 90, 90), M_PROP, None),
        ("Barrel_1", (-190, 930, 45), (90, 90, 90), M_PROP, None),
        ("Barrel_2", (-300, 800, 45), (90, 90, 90), M_PROP, None),
        ("Table_A", (300, 700, 45), (220, 90, 90), M_PROP, None),
        ("Table_B", (550, 700, 45), (220, 90, 90), M_PROP, None),
        ("BigBox_0", (-500, -900, 140), (300, 300, 280), M_PROP, None),
        ("BigBox_1", (0, -900, 110), (260, 260, 220), M_PROP, None),
        ("Rack_0", (2850, -300, 200), (200, 700, 400), M_METAL, None),
        ("Rack_1", (2850, 500, 200), (200, 600, 400), M_METAL, None),
        ("Annex_Crate_0", (2750, -950, 60), (120, 120, 120), M_WOOD, ["PDZ_Wood"]),
    ]
    for label, c, s, m, tags in props:
        box(label, c, s, m, collision=True, tags=tags)

    # --- свет (P1-04): пасмурный день / ночь ---------------------------------
    night = (mode == "night")
    if night:
        sun_intensity = 0.08
        sun_temp = 9000.0
        sun_angle = 2.0
        sun_pitch = -34.0
        sky_intensity = 0.15
        window_intensity = 15.0
        annex_intensity = 2.5
        fog_density = 0.03
    else:
        sun_intensity = 2.2
        sun_temp = 6800.0
        sun_angle = 6.0
        sun_pitch = -14.0
        sky_intensity = 1.0
        window_intensity = 180.0
        annex_intensity = 120.0
        fog_density = 0.018

    sun = eas.spawn_actor_from_class(unreal.DirectionalLight,
                                     unreal.Vector(0, 3500, 2000),
                                     unreal.Rotator(roll=0.0, pitch=sun_pitch, yaw=-90.0))
    sun.set_actor_label("Sun_WindowLight")
    sc = sun.light_component
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("intensity", sun_intensity)
    sc.set_editor_property("use_temperature", True)
    sc.set_editor_property("temperature", sun_temp)
    sc.set_editor_property("light_source_angle", sun_angle)
    sc.set_editor_property("atmosphere_sun_light", True)

    # rect-лампы в каждом оконном проёме (свет «из окна» вовнутрь цеха)
    for i in range(8):
        x = -HX + 250.0 + i * bay_w
        rl = eas.spawn_actor_from_class(unreal.RectLight,
                                        unreal.Vector(x, HY + 70, 375),
                                        unreal.Rotator(roll=0.0, pitch=-14.0, yaw=-90.0))
        rl.set_actor_label("WindowLight_%d" % i)
        rc = rl.rect_light_component
        rc.set_mobility(unreal.ComponentMobility.MOVABLE)
        rc.set_editor_property("intensity", window_intensity)
        rc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        rc.set_editor_property("source_width", 360.0)
        rc.set_editor_property("source_height", 450.0)
        rc.set_editor_property("attenuation_radius", 3000.0)
        rc.set_editor_property("light_color", unreal.Color(r=215, g=228, b=255, a=255))

    # свет в складе-пристройке (2 потолочные rect-лампы)
    for i, y in enumerate([-600.0, 600.0]):
        al = eas.spawn_actor_from_class(unreal.RectLight,
                                        unreal.Vector((AX0 + AX1) / 2.0, y, 830),
                                        unreal.Rotator(roll=0.0, pitch=-90.0, yaw=0.0))
        al.set_actor_label("AnnexLight_%d" % i)
        ac = al.rect_light_component
        ac.set_mobility(unreal.ComponentMobility.MOVABLE)
        ac.set_editor_property("intensity", annex_intensity)
        ac.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        ac.set_editor_property("source_width", 700.0)
        ac.set_editor_property("source_height", 200.0)
        ac.set_editor_property("attenuation_radius", 1800.0)
        ac.set_editor_property("light_color", unreal.Color(r=215, g=220, b=228, a=255))

    if night:
        # уличный фонарь за окном: натриевый тёплый SpotLight 12 cd, 3400 K
        lamp = eas.spawn_actor_from_class(unreal.SpotLight,
                                          unreal.Vector(-250, 1500, 520),
                                          unreal.Rotator(roll=0.0, pitch=-25.0, yaw=-90.0))
        lamp.set_actor_label("StreetLamp")
        lc = lamp.spot_light_component
        lc.set_mobility(unreal.ComponentMobility.MOVABLE)
        lc.set_editor_property("intensity", 12.0)
        lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        lc.set_editor_property("use_temperature", True)
        lc.set_editor_property("temperature", 3400.0)
        lc.set_editor_property("outer_cone_angle", 38.0)
        lc.set_editor_property("inner_cone_angle", 22.0)
        lc.set_editor_property("attenuation_radius", 2500.0)

    # атмосфера
    sky_atmo = eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    sky_atmo.set_actor_label("SkyAtmosphere")

    clouds = eas.spawn_actor_from_class(unreal.VolumetricCloud, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    clouds.set_actor_label("VolumetricCloud")

    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2000), unreal.Rotator(0, 0, 0))
    sky.set_actor_label("SkyLight")
    skc = sky.light_component
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    skc.set_editor_property("real_time_capture", True)
    skc.set_editor_property("intensity", sky_intensity)

    fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 100), unreal.Rotator(0, 0, 0))
    fog.set_actor_label("Fog")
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
        _try_set(fc, ["fog_density", "density"], fog_density)
        _try_set(fc, ["fog_height_falloff", "height_falloff"], 0.02)
        _try_set(fc, ["volumetric_fog_distance"], 5000.0)
        _try_set(fc, ["volumetric_fog_extinction_scale"], 1.2)
        _try_set(fc, ["volumetric_fog_scattering_distribution"], 0.35)
        _try_set(fc, ["volumetric_fog_albedo"], unreal.Color(r=210, g=215, b=220, a=255))

    # Post Process Volume (Unbound): экспозиция, цветокор, линза, зерно
    ppv = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    ppv.set_actor_label("GreyGrade")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")

    def pp_set(name, value):
        s.set_editor_property(name, value)
        try:
            s.set_editor_property("override_" + name, True)
        except Exception:
            pass

    if night:
        pp_set("auto_exposure_min_brightness", -3.5)
        pp_set("auto_exposure_max_brightness", 0.5)
        pp_set("auto_exposure_speed_up", 2.5)
        pp_set("auto_exposure_speed_down", 0.8)
        pp_set("auto_exposure_bias", -0.5)
        pp_set("color_saturation", unreal.Vector4(0.88, 0.88, 0.88, 1.0))
        pp_set("vignette_intensity", 0.50)
        pp_set("film_grain_intensity", 0.20)
        pp_set("bloom_intensity", 0.40)
    else:
        pp_set("auto_exposure_min_brightness", -1.0)
        pp_set("auto_exposure_max_brightness", 2.5)
        pp_set("auto_exposure_speed_up", 3.5)
        pp_set("auto_exposure_speed_down", 1.2)
        pp_set("auto_exposure_bias", 0.0)
        pp_set("color_saturation", unreal.Vector4(0.90, 0.90, 0.90, 1.0))
        pp_set("vignette_intensity", 0.45)
        pp_set("film_grain_intensity", 0.20)
        pp_set("bloom_intensity", 0.35)
    pp_set("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
    pp_set("scene_fringe_intensity", 1.0)
    pp_set("chromatic_aberration_start_offset", 0.2)
    pp_set("sharpen", 0.40)
    ppv.set_editor_property("settings", s)

    # --- NavMeshBoundsVolume на зал + склад (для AI) -------------------------
    nav = eas.spawn_actor_from_class(unreal.NavMeshBoundsVolume,
                                     unreal.Vector(540, 0, 450),
                                     unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    nav.set_actor_label("NavMeshBounds")
    nav.set_actor_scale3d(unreal.Vector(5080.0 / 200.0, 2440.0 / 200.0, 900.0 / 200.0))

    # --- PlayerStart (свободное место в южной части цеха, лицом на север) ----
    ps = eas.spawn_actor_from_class(unreal.PlayerStart,
                                    unreal.Vector(300, -1050, 110),
                                    unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0))
    ps.set_actor_label("PlayerStart")

    # --- GameMode по умолчанию для карты ------------------------------------
    try:
        world = unreal.EditorLevelLibrary.get_editor_world()
        ws = world.get_world_settings()
        gm = unreal.load_class(None, "/Script/ProjectDeadZone.PDZGameMode")
        if gm:
            ws.set_editor_property("default_game_mode", gm)
    except Exception as e:
        unreal.log("PDZ_MAP: world settings game mode skipped: %s" % e)

    saved = les.save_current_level()
    unreal.log("PDZ_MAP[%s]: saved=%s actors=%d" % (mode, saved, len(spawned)))


build_map(MAP_DAY, "day")
build_map(MAP_NIGHT, "night")
