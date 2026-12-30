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
EXPECT_RECT_LIGHTS = 8
EXPECT_PIERS = 9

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

check(len(actors) >= 40, "actor count >= 40 (got %d)" % len(actors))

# --- 2. геометрия цеха ---------------------------------------------------------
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

# --- 3. спавн ------------------------------------------------------------------
ps = [a for a in actors if isinstance(a, unreal.PlayerStart)]
check(len(ps) == EXPECT_PLAYER_STARTS, "exactly %d PlayerStart (got %d)" % (EXPECT_PLAYER_STARTS, len(ps)))
if ps:
    loc = ps[0].get_actor_location()
    check(-2000 < loc.x < 2000 and -1500 < loc.y < 1500, "PlayerStart inside hall bounds")
    check(abs(loc.z - 110.0) < 60.0, "PlayerStart near floor (z=%.0f)" % loc.z)

# --- 4. освещение --------------------------------------------------------------
dir_lights = [a for a in actors if isinstance(a, unreal.DirectionalLight)]
check(len(dir_lights) >= 1, "DirectionalLight exists")
if dir_lights:
    lc = dir_lights[0].light_component
    check(lc.get_editor_property("intensity") > 1.0,
          "sun intensity > 1 (got %.1f)" % lc.get_editor_property("intensity"))

rect_lights = [a for a in actors if isinstance(a, unreal.RectLight)]
check(len(rect_lights) == EXPECT_RECT_LIGHTS,
      "RectLight in every window == %d (got %d)" % (EXPECT_RECT_LIGHTS, len(rect_lights)))
if rect_lights:
    ok_pos = True
    for rl in rect_lights:
        l = rl.get_actor_location()
        # за северной стеной (y>1200), на высоте окна (150..600)
        if not (l.y > 1200.0 and 150.0 < l.z < 600.0):
            ok_pos = False
    check(ok_pos, "all RectLights placed at north window openings")
    ok_face = True
    for rl in rect_lights:
        # лампа должна смотреть в цех (на -Y): yaw ~ -90
        yaw = rl.get_actor_rotation().yaw
        if not (-120.0 < yaw < -60.0):
            ok_face = False
    check(ok_face, "all RectLights face into the hall (yaw ~ -90)")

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

# --- 7. GameMode карты ---------------------------------------------------------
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
