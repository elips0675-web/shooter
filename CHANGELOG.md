# CHANGELOG — DEAD ZONE

Формат: дата → что изменилось. Свежее сверху.

## 2026-12-30 — v0.2 «первая сборка»
- Окружение: VS Build Tools 2022 + Windows SDK 10.0.26100 + .NET Framework
  4.8.1 Dev Pack (требование SwarmInterface).
- Target.cs → `BuildSettingsVersion.V8`; `Build.cs`: +`PublicIncludePaths.Add(ModuleDirectory)`,
  +`AIModule`.
- Код: +`Engine/DamageEvents.h`; `PDZGameState` — таймер по `MatchPhase`
  (в `AGameStateBase` нет `MatchState`).
- `Build.bat ProjectDeadZoneEditor Win64 Development` → exit 0,
  `UnrealEditor-ProjectDeadZone.dll` собран.

## 2026-12-30 — v0.1 «завод проекта»
- Создан C++-проект `ProjectDeadZone` под UE 5.9 из паков
  `DEAD_ZONE_Full_Staged_Source_UE5_9` + `DEAD_ZONE_Combat_Expansion_v1`
  (38 исходников).
- Проект размещён в `D:\DEAD ZONE\ProjectDeadZone`.
- Заведён канон-набор документации по практикам
  `D:\info-main\00-Общее\Как-вести-документацию.md`.
- Окружение сборки: VS Build Tools 2022 + Windows SDK 10.0.22621 в `D:\`.
