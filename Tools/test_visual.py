# -*- coding: utf-8 -*-
"""
Тест P1-04 (свет/экспозиция/постобработка) и P1-03 (материал PP) для карт
/Game/Maps/DeadDistrict/Blockout (пасмурный день) и Blockout_Night (ночь).
Запуск:
  UnrealEditor-Cmd.exe ProjectDeadZone.uproject -run=pythonscript ^
    -script="D:/DEAD ZONE/ProjectDeadZone/Tools/test_visual.py" ^
    -unattended -nop4 -AllowCommandletRendering -nosplash
"""
import unreal

MAP_DAY = "/Game/Maps/DeadDistrict/Blockout"
MAP_NIGHT = "/Game/Maps/DeadDistrict/Blockout_Night"

failures = []
checks = 0


def check(cond, msg):
    global checks
    checks += 1
    if cond:
        unreal.log("PDZ_VTEST: OK   " + msg)
    else:
        unreal.log("PDZ_VTEST: FAIL " + msg)
        failures.append(msg)


def near(v, lo, hi):
    return v is not None and lo <= v <= hi


les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def load_actors(path):
    check(unreal.EditorAssetLibrary.does_asset_exist(path), "map exists: " + path)
    check(bool(les.load_level(path)), "level loaded: " + path)
    actors = eas.get_all_level_actors()
    by_label = {a.get_actor_label(): a for a in actors}
    return actors, by_label


def check_ppv(by_label, mode, lo_ev, hi_ev, up, down, bias, sat, vig, grain):
    ppvs = [a for a in by_label.values() if isinstance(a, unreal.PostProcessVolume)]
    check(len(ppvs) >= 1, "%s: PostProcessVolume exists" % mode)
    if not ppvs:
        return
    check(bool(ppvs[0].get_editor_property("unbound")), "%s: PPV unbound" % mode)
    s = ppvs[0].get_editor_property("settings")
    check(s.get_editor_property("auto_exposure_method") == unreal.AutoExposureMethod.AEM_HISTOGRAM,
          "%s: Auto Exposure Histogram" % mode)
    check(near(s.get_editor_property("auto_exposure_min_brightness"), lo_ev - 0.01, lo_ev + 0.01),
          "%s: Min EV100 = %.1f" % (mode, s.get_editor_property("auto_exposure_min_brightness")))
    check(near(s.get_editor_property("auto_exposure_max_brightness"), hi_ev - 0.01, hi_ev + 0.01),
          "%s: Max EV100 = %.1f" % (mode, s.get_editor_property("auto_exposure_max_brightness")))
    check(near(s.get_editor_property("auto_exposure_speed_up"), up - 0.01, up + 0.01),
          "%s: Speed Up = %.1f" % (mode, s.get_editor_property("auto_exposure_speed_up")))
    check(near(s.get_editor_property("auto_exposure_speed_down"), down - 0.01, down + 0.01),
          "%s: Speed Down = %.1f" % (mode, s.get_editor_property("auto_exposure_speed_down")))
    check(near(s.get_editor_property("auto_exposure_bias"), bias - 0.01, bias + 0.01),
          "%s: Exposure Compensation = %.1f" % (mode, s.get_editor_property("auto_exposure_bias")))
    cs = s.get_editor_property("color_saturation")
    check(near(cs.x, 0.85, 0.92) and near(cs.y, 0.85, 0.92) and near(cs.z, 0.85, 0.92),
          "%s: saturation %.2f in 0.85..0.92" % (mode, cs.x))
    check(near(s.get_editor_property("vignette_intensity"), 0.40, 0.55),
          "%s: vignette %.2f in 0.4..0.55" % (mode, s.get_editor_property("vignette_intensity")))
    check(near(s.get_editor_property("film_grain_intensity"), 0.15, 0.25),
          "%s: film grain %.2f in 0.15..0.25" % (mode, s.get_editor_property("film_grain_intensity")))
    check(s.get_editor_property("bloom_intensity") > 0.0, "%s: bloom enabled" % mode)
    check(s.get_editor_property("scene_fringe_intensity") > 0.0, "%s: chromatic aberration enabled" % mode)
    check(s.get_editor_property("sharpen") > 0.0, "%s: sharpen enabled" % mode)
    check(bool(s.get_editor_property("override_auto_exposure_min_brightness")) and
          bool(s.get_editor_property("override_vignette_intensity")) and
          bool(s.get_editor_property("override_color_saturation")),
          "%s: PPV override flags set" % mode)


# --- ПАСМУРНЫЙ ДЕНЬ -----------------------------------------------------------
actors, by_label = load_actors(MAP_DAY)
sun = by_label.get("Sun_WindowLight")
check(isinstance(sun, unreal.DirectionalLight), "day: Sun_WindowLight exists")
if sun:
    lc = sun.light_component
    check(near(lc.get_editor_property("intensity"), 1.5, 3.0),
          "day: sun intensity %.2f in 1.5..3.0 lux" % lc.get_editor_property("intensity"))
    check(near(lc.get_editor_property("light_source_angle"), 4.0, 8.0),
          "day: Source Angle %.1f in 4..8" % lc.get_editor_property("light_source_angle"))
    check(bool(lc.get_editor_property("use_temperature")) and
          near(lc.get_editor_property("temperature"), 6500.0, 7200.0),
          "day: temperature %.0f K in 6500..7200" % lc.get_editor_property("temperature"))

check(any(isinstance(a, unreal.SkyAtmosphere) for a in actors), "day: SkyAtmosphere exists")
check(any(isinstance(a, unreal.VolumetricCloud) for a in actors), "day: VolumetricCloud exists")
sky = by_label.get("SkyLight")
check(isinstance(sky, unreal.SkyLight), "day: SkyLight exists")
if sky:
    skc = sky.light_component
    check(bool(skc.get_editor_property("real_time_capture")), "day: SkyLight Real Time Capture")
check_ppv(by_label, "day", -1.0, 2.5, 3.5, 1.2, 0.0, 0.90, 0.45, 0.20)
check(not any(isinstance(a, unreal.SpotLight) for a in actors), "day: no night StreetLamp")

# --- НОЧЬ ---------------------------------------------------------------------
actors, by_label = load_actors(MAP_NIGHT)
sun = by_label.get("Sun_WindowLight")
check(isinstance(sun, unreal.DirectionalLight), "night: Sun_WindowLight exists")
if sun:
    lc = sun.light_component
    check(near(lc.get_editor_property("intensity"), 0.05, 0.12),
          "night: moon intensity %.2f in 0.05..0.12 lux" % lc.get_editor_property("intensity"))
    check(bool(lc.get_editor_property("use_temperature")) and
          near(lc.get_editor_property("temperature"), 8000.0, 9500.0),
          "night: temperature %.0f K in 8000..9500" % lc.get_editor_property("temperature"))

lamp = by_label.get("StreetLamp")
check(isinstance(lamp, unreal.SpotLight), "night: StreetLamp exists")
if lamp:
    lc = lamp.spot_light_component
    check(near(lc.get_editor_property("intensity"), 8.0, 20.0),
          "night: StreetLamp intensity %.1f in 8..20 cd" % lc.get_editor_property("intensity"))
    check(bool(lc.get_editor_property("use_temperature")) and
          near(lc.get_editor_property("temperature"), 3200.0, 4000.0),
          "night: StreetLamp temperature %.0f K in 3200..4000" % lc.get_editor_property("temperature"))

annex_lights = [a for a in actors
                if isinstance(a, unreal.RectLight) and a.get_actor_label().startswith("AnnexLight_")]
check(len(annex_lights) == 2, "night: 2 annex interior lights (got %d)" % len(annex_lights))
for al in annex_lights:
    inten = al.rect_light_component.get_editor_property("intensity")
    check(near(inten, 1.5, 4.0), "night: interior light %.1f cd in 1.5..4" % inten)

check(any(isinstance(a, unreal.SkyAtmosphere) for a in actors), "night: SkyAtmosphere exists")
check(any(isinstance(a, unreal.VolumetricCloud) for a in actors), "night: VolumetricCloud exists")
check_ppv(by_label, "night", -3.5, 0.5, 2.5, 0.8, -0.5, 0.88, 0.50, 0.20)

# --- общее для обеих карт -----------------------------------------------------
for nm in ["Floor", "Annex_Floor", "NavMeshBounds", "PlayerStart"]:
    check(nm in by_label, "night: %s exists" % nm)

# --- P1-03: материал PP для рыбьего глаза -------------------------------------
check(unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/M_PP_Bodycam"),
      "P1-03: material M_PP_Bodycam exists")
mat = unreal.load_asset("/Game/Materials/M_PP_Bodycam")
check(mat is not None, "P1-03: M_PP_Bodycam loads")

# --- итог ---------------------------------------------------------------------
unreal.log("PDZ_VTEST: SUMMARY checks=%d failed=%d" % (checks, len(failures)))
if failures:
    raise RuntimeError("Visual tests failed: " + "; ".join(failures))
unreal.log("PDZ_VTEST: ALL PASSED")
