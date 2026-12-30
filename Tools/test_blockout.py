# -*- coding: utf-8 -*-
"""
Тест blockout-карты /Game/Maps/DeadDistrict/Blockout средствами UE Python.
Запуск (из корня проекта, PowerShell):
  & "D:\\Epic Games\\UE_5.9\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" `
    "D:/DEAD ZONE/ProjectDeadZone/ProjectDeadZone.uproject" `
    -run=pythonscript -script="D:/DEAD ZONE/ProjectDeadZone/Tools/test_blockout.py" `
    -unattended -nop4 -AllowCommandletRendering -nosplash
Результат: в логе строки PDZ_TEST: OK/FAIL; при провале commandlet вернёт ошибку.
"""
import unreal

MAP_PATH = "/Game/Maps/DeadDistrict/Blockout"
EXPECT_PLAYER_STARTS = 1
EXPECT_WINDOW_LIGHTS = 8
EXPECT_ANNEX_LIGHTS = 2
EXPECT_PIERS = 9
PLAYER_RADIUS = 40.0
WALK_Z_MIN, WALK_Z_MAX = 5.0, 190.0

failures = []
checks = 0


def check(cond, msg):
    global checks
    checks += 1
    if cond:
        unreal.log("PDZ_TEST: OK   " + msg)
    else:
        unreal.log("PDZ_TEST: FAIL " + msg)
        failures.append(msg)


les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

# --- 1. ассет карты существует ------------------------------------------------
check(unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH), "map asset exists: " + MAP_PATH)

loaded = les.load_level(MAP_PATH)
check(bool(loaded), "level loaded")

actors = eas.get_all_level_actors()
by_label = {}
for a in actors:
    by_label[a.get_actor_label()] = a

def has(label):
    return label in by_label

def static_mesh_colliders():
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
    return colliders

# --- 2. геометрия цеха и склада ----------------------------------------------
check(len(actors) >= 60, "actor count >= 60 (got %d)" % len(actors))
check(has("Floor"), "Floor exists")
check(has("Ceiling"), "Ceiling exists")
check(has("N_Wall_Sill"), "north wall sill exists")
check(has("N_Wall_Top"), "north wall top exists")

piers = [l for l in by_label if l.startswith("N_Pier_")]
check(len(piers) == EXPECT_PIERS, "north wall piers == %d (got %d)" % (EXPECT_PIERS, len(piers)))

# оконные проёмы: между sill (верх z=150) и top (низ z=600) — пустота
if has("N_Wall_Sill") and has("N_Wall_Top"):
    sill = by_label["N_Wall_Sill"]
    top = by_label["N_Wall_Top"]
    sill_top = sill.get_actor_location().z + sill.get_actor_scale3d().z * 50.0
    top_bottom = top.get_actor_location().z - top.get_actor_scale3d().z * 50.0
    check(top_bottom - sill_top >= 400.0,
          "window opening height >= 400 cm (got %.0f)" % (top_bottom - sill_top))

# склад-пристройка и два проёма в восточной стене (второй маршрут)
for nm in ["E_Wall_Seg0", "E_Wall_Seg1", "E_Wall_Seg2",
           "E_DoorS_Lintel", "E_DoorN_Lintel",
           "Annex_Floor", "Annex_Ceiling", "Annex_E_Wall",
           "Annex_N_Wall", "Annex_S_Wall"]:
    check(has(nm), nm + " exists")

# --- 3. спавн ------------------------------------------------------------------
ps = [a for a in actors if isinstance(a, unreal.PlayerStart)]
check(len(ps) == EXPECT_PLAYER_STARTS, "exactly %d PlayerStart (got %d)" % (EXPECT_PLAYER_STARTS, len(ps)))
if ps:
    loc = ps[0].get_actor_location()
    check(-2000 < loc.x < 2000 and -1200 < loc.y < 1200, "PlayerStart inside hall bounds")
    check(abs(loc.z - 110.0) < 60.0, "PlayerStart near floor (z=%.0f)" % loc.z)

# --- 4. освещение --------------------------------------------------------------
dir_lights = [a for a in actors if isinstance(a, unreal.DirectionalLight)]
check(len(dir_lights) >= 1, "DirectionalLight exists")
if dir_lights:
    lc = dir_lights[0].light_component
    check(lc.get_editor_property("intensity") > 1.0,
          "sun intensity > 1 (got %.1f)" % lc.get_editor_property("intensity"))

rect_lights = [a for a in actors if isinstance(a, unreal.RectLight)]
win_lights = [a for a in rect_lights if a.get_actor_label().startswith("WindowLight_")]
annex_lights = [a for a in rect_lights if a.get_actor_label().startswith("AnnexLight_")]
check(len(win_lights) == EXPECT_WINDOW_LIGHTS,
      "WindowLight in every window == %d (got %d)" % (EXPECT_WINDOW_LIGHTS, len(win_lights)))
check(len(annex_lights) == EXPECT_ANNEX_LIGHTS,
      "AnnexLight in annex == %d (got %d)" % (EXPECT_ANNEX_LIGHTS, len(annex_lights)))
if win_lights:
    ok_pos = True
    for rl in win_lights:
        l = rl.get_actor_location()
        # за северной стеной (y>1200), на высоте окна (150..600)
        if not (l.y > 1200.0 and 150.0 < l.z < 600.0):
            ok_pos = False
    check(ok_pos, "all WindowLights placed at north window openings")
    ok_face = True
    for rl in win_lights:
        # лампа должна смотреть в цех (на -Y): yaw ~ -90
        yaw = rl.get_actor_rotation().yaw
        if not (-120.0 < yaw < -60.0):
            ok_face = False
    check(ok_face, "all WindowLights face into the hall (yaw ~ -90)")

check(any(isinstance(a, unreal.SkyLight) for a in actors), "SkyLight exists")
fogs = [a for a in actors if isinstance(a, unreal.ExponentialHeightFog)]
check(len(fogs) >= 1, "ExponentialHeightFog exists")
if fogs:
    fc = fogs[0].get_component_by_class(unreal.ExponentialHeightFogComponent)
    check(bool(fc.get_editor_property("enable_volumetric_fog")),
          "volumetric fog enabled (light shafts from windows)")

ppv = [a for a in actors if isinstance(a, unreal.PostProcessVolume)]
check(len(ppv) >= 1, "PostProcessVolume (grey grade) exists")

# --- 5. серые материалы --------------------------------------------------------
for name in ["M_Grey_Wall", "M_Grey_Floor", "M_Grey_Ceiling", "M_Grey_Metal", "M_Grey_Prop", "M_Grey_Wood"]:
    check(unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/" + name), "material exists: " + name)

# --- 6. деревянные ящики с тегом PDZ_Wood (для втыкания топора) ----------------
wood = 0
for a in actors:
    if isinstance(a, unreal.StaticMeshActor):
        tags = [str(t) for t in a.static_mesh_component.get_editor_property("component_tags")]
        if "PDZ_Wood" in tags:
            wood += 1
check(wood >= 1, "PDZ_Wood tagged props exist (got %d)" % wood)

# --- 7. NavMeshBoundsVolume ----------------------------------------------------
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
    check(min_x <= -1990.0 and max_x >= 3070.0 and min_y <= -1190.0 and max_y >= 1190.0,
          "NavMesh bounds cover hall + annex (x %.0f..%.0f, y %.0f..%.0f)" % (min_x, max_x, min_y, max_y))

# --- 8. проходимость: PlayerStart и два маршрута между спавном и целью ---------
colliders = static_mesh_colliders()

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

if ps:
    pl = ps[0].get_actor_location()
    # капсула игрока в точке спавна (без коллизии с полом/потолком)
    hit = point_blocked(pl.x, pl.y, zmin=pl.z - 80.0, zmax=pl.z + 80.0)
    check(hit is None, "PlayerStart is clear of colliders%s" % (" (blocked by %s)" % hit if hit else ""))

OBJECTIVE = (1450.0, 620.0)
ROUTE_HALL = [(300.0, -1050.0), (300.0, -680.0), (600.0, -680.0), (600.0, -200.0),
              (1000.0, -200.0), (1000.0, 620.0), OBJECTIVE]
ROUTE_ANNEX = [(300.0, -1050.0), (300.0, -750.0), (2020.0, -750.0), (2440.0, -750.0),
               (2440.0, 750.0), (2020.0, 750.0), (1450.0, 750.0), OBJECTIVE]

for rname, route in [("hall", ROUTE_HALL), ("annex loop", ROUTE_ANNEX)]:
    b = route_blocked(route)
    check(b is None, "route '%s' is collision-free for player capsule%s" %
          (rname, "" if b is None else " (blocked by %s)" % b))

# --- 9. GameMode карты ---------------------------------------------------------
try:
    world = unreal.EditorLevelLibrary.get_editor_world()
    ws = world.get_world_settings()
    gm = ws.get_editor_property("default_game_mode")
    check(gm is not None and "PDZGameMode" in gm.get_name(),
          "map default GameMode = PDZGameMode (got %s)" % (gm.get_name() if gm else "None"))
except Exception as e:
    check(False, "world settings readable: %s" % e)

# --- итог ----------------------------------------------------------------------
unreal.log("PDZ_TEST: SUMMARY checks=%d failed=%d" % (checks, len(failures)))
if failures:
    raise RuntimeError("Blockout tests failed: " + "; ".join(failures))
unreal.log("PDZ_TEST: ALL PASSED")
