# -*- coding: utf-8 -*-
"""
Проверка P1-05/v0.7: процедурные текстуры, текстурированные материалы и
процедурный автомат (PDZWeaponBase).
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone1/Tools/test_textures.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import os
import unreal

checks = 0
failed = 0


def check(cond, msg):
    global checks, failed
    checks += 1
    if cond:
        unreal.log("PDZ_TTEST: OK   " + msg)
    else:
        failed += 1
        unreal.log_error("PDZ_TTEST: FAIL " + msg)


TEX_DIR = "D:/DEAD ZONE/ProjectDeadZone1/Tools/Textures"
TEXTURES = [
    "T_ConcreteWall", "T_ConcreteFloor", "T_ConcreteCeiling", "T_ConcreteProp",
    "T_MetalRust", "T_WoodCrate", "T_SandstoneWall", "T_SandstoneFloor",
    "T_RockSandstone", "T_WoodPlank", "T_MetalDark", "T_ClothRed",
    "T_GunMetal", "T_GunPolymer",
]
MATERIALS = [
    "M_Grey_Wall", "M_Grey_Floor", "M_Grey_Ceiling", "M_Grey_Metal",
    "M_Grey_Prop", "M_Grey_Wood",
    "M_Sirocco_Wall", "M_Sirocco_Floor", "M_Sirocco_Rock", "M_Sirocco_Wood",
    "M_Sirocco_Metal", "M_Sirocco_Cloth",
    "M_Weapon_Metal", "M_Weapon_Polymer",
]

# --- текстуры ---------------------------------------------------------------
for name in TEXTURES:
    png = TEX_DIR + "/" + name + ".png"
    check(os.path.isfile(png) and os.path.getsize(png) > 1000, "PNG generated: " + name)
    asset_path = "/Game/Textures/" + name
    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    check(exists, "texture asset exists: " + asset_path)
    if exists:
        tex = unreal.load_asset(asset_path)
        check(tex is not None and isinstance(tex, unreal.Texture2D), "texture is Texture2D: " + name)
        check(not tex.get_path_name().startswith("/Game/BC_MOD"), "texture is own asset: " + name)

# --- материалы --------------------------------------------------------------
mel = unreal.MaterialEditingLibrary
for name in MATERIALS:
    path = "/Game/Materials/" + name
    exists = unreal.EditorAssetLibrary.does_asset_exist(path)
    check(exists, "material exists: " + path)
    if not exists:
        continue
    mat = unreal.load_asset(path)
    num = mel.get_num_material_expressions(mat)
    check(num >= 15, "material has triplanar texture graph (expr=%d): %s" % (num, name))
    errs = []
    try:
        errs = list(mel.get_material_error_expressions(mat))
    except Exception:
        pass
    check(len(errs) == 0, "material compiles without errors: %s" % name)

# --- карта и оружие ---------------------------------------------------------
MAP_PATH = "/Game/Maps/DeadDistrict/Blockout_Sirocco"
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
check(les.load_level(MAP_PATH), "Sirocco map loaded")

weapon_cls = unreal.load_class(None, "/Script/ProjectDeadZone.PDZWeaponBase")
check(weapon_cls is not None, "PDZWeaponBase class registered")
if weapon_cls:
    cdo = unreal.get_default_object(weapon_cls)
    check(abs(cdo.get_editor_property("fire_interval") - 0.1) < 0.001,
          "weapon is automatic (fire_interval=0.1)")
    check(cdo.get_editor_property("magazine_capacity") == 30, "magazine capacity = 30")
    check(cdo.get_editor_property("muzzle_point") is not None, "weapon has MuzzlePoint")

    actor = eas.spawn_actor_from_class(weapon_cls, unreal.Vector(0.0, -3000.0, 150.0),
                                       unreal.Rotator(0.0, 0.0, 0.0))
    check(actor is not None, "PDZWeaponBase spawns in level")
    if actor:
        comps = list(actor.get_components_by_class(unreal.StaticMeshComponent))
        check(len(comps) >= 15, "rifle assembled from >= 15 parts (got %d)" % len(comps))
        origin = actor.get_actor_location()
        extent = actor.get_actor_bounds(False)[1]
        check(extent.x >= 40.0, "rifle length >= 80 cm (extent.x=%.1f)" % extent.x)
        muzzle = actor.get_editor_property("muzzle_point")
        check(muzzle is not None and muzzle.get_world_location().x > origin.x + 60.0,
              "muzzle point is at the barrel end")
        mat_names = set()
        for c in comps:
            m = c.get_material(0)
            if m:
                mat_names.add(m.get_name())
        check(mat_names.issubset({"M_Weapon_Metal", "M_Weapon_Polymer"}) and len(mat_names) == 2,
              "rifle uses own weapon materials: %s" % sorted(mat_names))
        eas.destroy_actor(actor)

unreal.log("PDZ_TTEST: SUMMARY checks=%d failed=%d" % (checks, failed))
if failed == 0:
    unreal.log("PDZ_TTEST: ALL PASSED")
else:
    unreal.log_error("PDZ_TTEST: FAILED")
