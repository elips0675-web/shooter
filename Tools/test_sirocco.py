# -*- coding: utf-8 -*-
"""
Тест P1-05: оригинальная blockout-карта «Сирокко»
/Game/Maps/DeadDistrict/Blockout_Sirocco (в духе Dust II, без ассетов BC_MOD).
Проверяет зоны A/B, Long, Mid, Tunnels, спавны T/CT, собственные материалы,
свет/PPV, NavMeshBounds и проходимость маршрутов капсулой игрока (r=40 см).
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone1/Tools/test_sirocco.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import unreal

MAP_PATH = "/Game/Maps/DeadDistrict/Blockout_Sirocco"
PLAYER_RADIUS = 40.0
WALK_Z_MIN, WALK_Z_MAX = 5.0, 190.0
MATERIALS = ["M_Sirocco_Wall", "M_Sirocco_Floor", "M_Sirocco_Rock",
             "M_Sirocco_Wood", "M_Sirocco_Metal", "M_Sirocco_Cloth"]

failures = []
checks = 0


def check(cond, msg):
    global checks
    checks += 1
    if cond:
        unreal.log("PDZ_STEST: OK   " + msg)
    else:
        unreal.log("PDZ_STEST: FAIL " + msg)
        failures.append(msg)


def near(v, lo, hi):
    return v is not None and lo <= v <= hi


les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

# --- 1. ассет карты и загрузка ------------------------------------------------
check(unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH), "map asset exists: " + MAP_PATH)
check(bool(les.load_level(MAP_PATH)), "level loaded")

actors = eas.get_all_level_actors()
by_label = {a.get_actor_label(): a for a in actors}

# --- 2. оригинальность: нет контента BC_MOD и чужих материалов ---------------
check(not unreal.EditorAssetLibrary.does_directory_exist("/Game/BC_MOD"),
      "no /Game/BC_MOD content imported")
bad_labels = [l for l in by_label if "BC_MOD" in l.upper() or "BCMOD" in l.upper()]
check(not bad_labels, "no BC_MOD actor labels%s" % (": " + str(bad_labels) if bad_labels else ""))

# --- 3. геометрия: пол, блоки, тоннели ----------------------------------------
check("Floor" in by_label, "Floor exists")
blocks = [l for l in by_label if l.startswith("Block_")]
check(len(blocks) >= 20, "solid blocks >= 20 (got %d)" % len(blocks))
check(len(actors) >= 55, "actor count >= 55 (got %d)" % len(actors))
for nm in ["Tunnel_Roof", "Tunnel_Divider"]:
    check(nm in by_label, nm + " exists")

# все StaticMeshActor — только /Engine/BasicShapes/Cube и материалы M_Sirocco_*
bad_mesh, bad_mat = [], []
for a in actors:
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    smc = a.static_mesh_component
    mesh = smc.get_editor_property("static_mesh")
    mpath = mesh.get_path_name() if mesh else ""
    if "/Engine/BasicShapes/Cube" not in mpath:
        bad_mesh.append(a.get_actor_label())
    mat = smc.get_material(0)
    mname = mat.get_name() if mat else ""
    if not mname.startswith("M_Sirocco_"):
        bad_mat.append("%s:%s" % (a.get_actor_label(), mname))
check(not bad_mesh, "all mesh actors use engine Cube only%s" % (": " + str(bad_mesh[:3]) if bad_mesh else ""))
check(not bad_mat, "all mesh actors use own M_Sirocco_* materials%s" % (": " + str(bad_mat[:3]) if bad_mat else ""))

# --- 4. зоны и спавны ---------------------------------------------------------
ZONES = ["Zone_Site_A", "Zone_Site_B", "Zone_Long", "Zone_Mid", "Zone_Tunnels",
         "Zone_Short_A", "Zone_Short_B", "Zone_CT_A", "Zone_CT_B"]
for nm in ZONES:
    check(isinstance(by_label.get(nm), unreal.TargetPoint), "zone marker exists: " + nm)

for nm in ["PlayerStart_T", "PlayerStart_CT"]:
    check(isinstance(by_label.get(nm), unreal.PlayerStart), "spawn exists: " + nm)
ps_t = by_label.get("PlayerStart_T")
ps_ct = by_label.get("PlayerStart_CT")
if isinstance(ps_t, unreal.PlayerStart):
    lo = ps_t.get_actor_location()
    check(abs(lo.x) < 500.0 and near(lo.y, -3300.0, -2600.0) and near(lo.z, 60.0, 160.0),
          "PlayerStart_T in south spawn (%.0f, %.0f, %.0f)" % (lo.x, lo.y, lo.z))
if isinstance(ps_ct, unreal.PlayerStart):
    lo = ps_ct.get_actor_location()
    check(abs(lo.x) < 500.0 and near(lo.y, 2600.0, 3300.0) and near(lo.z, 60.0, 160.0),
          "PlayerStart_CT in north spawn (%.0f, %.0f, %.0f)" % (lo.x, lo.y, lo.z))
starts = [a for a in actors if isinstance(a, unreal.PlayerStart)]
check(len(starts) == 2, "exactly 2 PlayerStarts T/CT (got %d)" % len(starts))

# --- 5. материалы -------------------------------------------------------------
for name in MATERIALS:
    check(unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/" + name),
          "material exists: " + name)

# --- 6. деревянные ящики под топор --------------------------------------------
wood = 0
for a in actors:
    if isinstance(a, unreal.StaticMeshActor):
        tags = [str(t) for t in a.static_mesh_component.get_editor_property("component_tags")]
        if "PDZ_Wood" in tags:
            wood += 1
check(wood >= 5, "PDZ_Wood tagged crates >= 5 (got %d)" % wood)

# --- 7. свет и пост-обработка -------------------------------------------------
sun = by_label.get("Sun_Sirocco")
check(isinstance(sun, unreal.DirectionalLight), "Sun_Sirocco exists")
if isinstance(sun, unreal.DirectionalLight):
    lc = sun.light_component
    check(near(lc.get_editor_property("intensity"), 1.5, 8.0),
          "sun intensity %.2f in 1.5..8 lux" % lc.get_editor_property("intensity"))
    check(bool(lc.get_editor_property("use_temperature")) and
          near(lc.get_editor_property("temperature"), 5500.0, 6500.0),
          "sun temperature %.0f K in 5500..6500" % lc.get_editor_property("temperature"))
    check(near(lc.get_editor_property("light_source_angle"), 0.5, 8.0),
          "sun source angle %.1f in 0.5..8" % lc.get_editor_property("light_source_angle"))

for nm, cls in [("SkyAtmosphere_Sirocco", unreal.SkyAtmosphere),
                ("VolumetricCloud_Sirocco", unreal.VolumetricCloud),
                ("SkyLight_Sirocco", unreal.SkyLight),
                ("Fog_Sirocco", unreal.ExponentialHeightFog)]:
    check(isinstance(by_label.get(nm), cls), nm + " exists")
sky = by_label.get("SkyLight_Sirocco")
if isinstance(sky, unreal.SkyLight):
    check(bool(sky.light_component.get_editor_property("real_time_capture")),
          "SkyLight Real Time Capture")
fog = by_label.get("Fog_Sirocco")
if isinstance(fog, unreal.ExponentialHeightFog):
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    check(bool(fc.get_editor_property("enable_volumetric_fog")), "volumetric fog enabled")

ppv = by_label.get("SiroccoGrade")
check(isinstance(ppv, unreal.PostProcessVolume), "PostProcessVolume SiroccoGrade exists")
if isinstance(ppv, unreal.PostProcessVolume):
    check(bool(ppv.get_editor_property("unbound")), "PPV unbound")
    s = ppv.get_editor_property("settings")
    check(s.get_editor_property("auto_exposure_method") == unreal.AutoExposureMethod.AEM_HISTOGRAM,
          "Auto Exposure Histogram")
    check(near(s.get_editor_property("color_saturation").x, 0.85, 0.95),
          "saturation %.2f in 0.85..0.95" % s.get_editor_property("color_saturation").x)
    check(near(s.get_editor_property("vignette_intensity"), 0.35, 0.55),
          "vignette %.2f in 0.35..0.55" % s.get_editor_property("vignette_intensity"))
    check(near(s.get_editor_property("film_grain_intensity"), 0.12, 0.25),
          "film grain %.2f in 0.12..0.25" % s.get_editor_property("film_grain_intensity"))
    check(bool(s.get_editor_property("override_auto_exposure_min_brightness")) and
          bool(s.get_editor_property("override_vignette_intensity")),
          "PPV override flags set")

# --- 8. NavMeshBoundsVolume ---------------------------------------------------
navs = [a for a in actors if isinstance(a, unreal.NavMeshBoundsVolume)]
check(len(navs) == 1, "exactly 1 NavMeshBoundsVolume (got %d)" % len(navs))
if navs:
    nav = navs[0]
    try:
        origin, ext = nav.get_actor_bounds(False)
        min_x, max_x = origin.x - ext.x, origin.x + ext.x
        min_y, max_y = origin.y - ext.y, origin.y + ext.y
    except Exception:
        nloc, nsc = nav.get_actor_location(), nav.get_actor_scale3d()
        min_x, max_x = nloc.x - nsc.x * 50.0, nloc.x + nsc.x * 50.0
        min_y, max_y = nloc.y - nsc.y * 50.0, nloc.y + nsc.y * 50.0
    check(min_x <= -3590.0 and max_x >= 3590.0 and min_y <= -3390.0 and max_y >= 3390.0,
          "NavMesh bounds cover whole arena (x %.0f..%.0f, y %.0f..%.0f)" % (min_x, max_x, min_y, max_y))

# --- 9. проходимость капсулой игрока (r=40, рост ~180) ------------------------
colliders = []
for a in actors:
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    smc = a.static_mesh_component
    try:
        if smc.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION:
            continue
    except Exception:
        pass
    loc = a.get_actor_location()
    sc = a.get_actor_scale3d()
    hx, hy, hz = sc.x * 50.0, sc.y * 50.0, sc.z * 50.0
    colliders.append((a.get_actor_label(),
                      loc.x - hx, loc.x + hx,
                      loc.y - hy, loc.y + hy,
                      loc.z - hz, loc.z + hz))


def point_blocked(x, y, zmin=WALK_Z_MIN, zmax=WALK_Z_MAX, radius=PLAYER_RADIUS):
    for (label, x0, x1, y0, y1, z0, z1) in colliders:
        if z1 <= zmin or z0 >= zmax:
            continue
        if x0 - radius <= x <= x1 + radius and y0 - radius <= y <= y1 + radius:
            return label
    return None


def route_blocked(points, radius=PLAYER_RADIUS, step=10.0):
    for i in range(len(points) - 1):
        ax, ay = points[i]
        bx, by = points[i + 1]
        seg = ((bx - ax) ** 2 + (by - ay) ** 2) ** 0.5
        n = max(1, int(seg / step))
        for k in range(n + 1):
            t = k / float(n)
            x = ax + (bx - ax) * t
            y = ay + (by - ay) * t
            hit = point_blocked(x, y, radius=radius)
            if hit:
                return "%s at (%.0f, %.0f) seg %d" % (hit, x, y, i)
    return None


# спавны и маркеры зон свободны от коллайдеров
for nm in ["PlayerStart_T", "PlayerStart_CT"] + ZONES:
    a = by_label.get(nm)
    if a is None:
        continue
    lo = a.get_actor_location()
    hit = point_blocked(lo.x, lo.y, zmin=lo.z - 80.0, zmax=lo.z + 80.0)
    check(hit is None, "%s is clear of colliders%s" % (nm, " (blocked by %s)" % hit if hit else ""))

# крыша тоннеля выше капсулы игрока
roof = by_label.get("Tunnel_Roof")
if isinstance(roof, unreal.StaticMeshActor):
    rl = roof.get_actor_location()
    rz = roof.get_actor_scale3d()
    bottom = rl.z - rz.z * 50.0
    check(bottom >= 220.0, "Tunnel_Roof bottom %.0f >= capsule height 220" % bottom)

T = (0.0, -3000.0)
CT = (0.0, 3000.0)
A = (2400.0, 1950.0)
B = (-2400.0, 1950.0)

ROUTES = [
    ("T -> A via Long",
     [T, (950.0, -2900.0), (2500.0, -2900.0), (2500.0, 1400.0), A]),
    ("T -> A via Mid + Short_A",
     [T, (0.0, 1750.0), (400.0, 1750.0), (1650.0, 1750.0), A]),
    ("T -> B via Tunnels (east passage)",
     [T, (-950.0, -2900.0), (-2330.0, -2900.0), (-2330.0, -1600.0),
      (-2330.0, 600.0), (-2330.0, 1200.0), (-2330.0, 1400.0), B]),
    ("T -> B via Tunnels (west passage)",
     [T, (-950.0, -2900.0), (-2670.0, -2900.0), (-2670.0, -1600.0),
      (-2670.0, 600.0), (-2670.0, 1200.0), (-2670.0, 1400.0), B]),
    ("T -> B via Mid + Short_B",
     [T, (0.0, 950.0), (-400.0, 950.0), (-1700.0, 950.0),
      (-1700.0, 1450.0), B]),
    ("CT -> A direct",
     [CT, (0.0, 2600.0), (950.0, 2600.0), (2400.0, 2600.0), A]),
    ("CT -> B direct",
     [CT, (0.0, 2600.0), (-950.0, 2600.0), (-2400.0, 2600.0), B]),
    ("CT -> A via Mid + Short_A",
     [CT, (0.0, 1750.0), (400.0, 1750.0), (1650.0, 1750.0), A]),
    ("CT -> B via Mid + Short_B",
     [CT, (0.0, 950.0), (-400.0, 950.0), (-1700.0, 950.0),
      (-1700.0, 1450.0), B]),
    ("T -> CT via Mid",
     [T, CT]),
]
for rname, route in ROUTES:
    b = route_blocked(route)
    check(b is None, "route '%s' collision-free for player capsule%s" %
          (rname, "" if b is None else " (blocked by %s)" % b))

# --- 10. GameMode карты -------------------------------------------------------
try:
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = ues.get_editor_world() if ues else unreal.EditorLevelLibrary.get_editor_world()
    ws = world.get_world_settings()
    gm = ws.get_editor_property("default_game_mode")
    check(gm is not None and "PDZGameMode" in gm.get_name(),
          "map default GameMode = PDZGameMode (got %s)" % (gm.get_name() if gm else "None"))
except Exception as e:
    check(False, "world settings readable: %s" % e)

# --- итог ---------------------------------------------------------------------
unreal.log("PDZ_STEST: SUMMARY checks=%d failed=%d" % (checks, len(failures)))
if failures:
    raise RuntimeError("Sirocco tests failed: " + "; ".join(failures))
unreal.log("PDZ_STEST: ALL PASSED")
