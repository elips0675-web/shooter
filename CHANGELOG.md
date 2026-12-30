# CHANGELOG — DEAD ZONE

Формат: дата → что изменилось. Свежее сверху.

## 2026-12-31 — v0.7 «Текстуры, автомат и HUD»
- `Tools/build_textures.py`: 14 оригинальных процедурных PNG-текстур
  (`/Game/Textures/T_*`) и трипланарные материалы `M_Grey_*`, `M_Sirocco_*`,
  `M_Weapon_Metal`, `M_Weapon_Polymer` — карты `Blockout`, `Blockout_Night`,
  `Blockout_Sirocco` больше не одноцветные.
- `PDZWeaponBase`: процедурный автомат из 19 частей engine-примитивов
  (Cube/Cylinder), собственные материалы, `MuzzlePoint`, автоогонь 0.1 с,
  магазин 30 / запас 120; видимый от первого лица через `WeaponSocket`.
- `PDZHUD`: прицел-точка и боезапас; REC-оверлей сохранён.
- `Tools/test_textures.py` — 108/108 OK; `test_sirocco.py` 74/74,
  `test_blockout.py` 45/45, `test_visual.py` 60/60; сборка и `-game`
  (Blockout, Blockout_Sirocco) — exit 0, скриншоты проверены.
- `docs/ASSET_LICENSES.md`: текстуры, материалы, автомат — «Оригинал».

## 2026-12-31 — v0.6 «Сирокко: оригинальный blockout в духе Dust II»
- P1-05: карта `/Game/Maps/DeadDistrict/Blockout_Sirocco` — оригинальная
  планировка A/B, Long, Mid, Tunnels (два прохода), Short A/B, Connector CT A/B,
  спавны T/CT; геометрия из `/Engine/BasicShapes/Cube`, собственные материалы
  `M_Sirocco_*`, свет `Sun_Sirocco`, PPV `SiroccoGrade`, NavMeshBounds, 9 ящиков
  `PDZ_Wood`; без ассетов BC_MOD/CS2/Bodycam.
- `Tools/build_sirocco.py` (генератор), `Tools/test_sirocco.py` (74/74 OK),
  запись «Оригинал» в `docs/ASSET_LICENSES.md`.

## 2026-12-31 — v0.5 «бодикам-камера и свет Заброшенного цеха»
- P1-03: `BodycamSocket`/`WeaponSocket`, лаг камеры, FOV 105°, тряска
  покой/шаг/бег/отдача, микродвижение и roll, оружие с задержкой; пост-процесс
  камеры (CA, виньетка, зерно, блюм, резкость), PP-материал `M_PP_Bodycam`
  (дисторсия); HUD `APDZHUD` с опциональным REC-оверлеем.
- P1-04: включены Lumen и Virtual Shadow Maps; карты `Blockout` (день) и
  `Blockout_Night` (ночь): DirectionalLight, SkyAtmosphere, VolumetricCloud,
  SkyLight Real Time Capture, объёмный туман, ночные лампы, PPV `GreyGrade`
  с Auto Exposure Histogram и грейдингом по ТЗ.
- Тесты: `test_blockout.py` — 45/45, новый `test_visual.py` — 60/60.

## 2026-12-31 — v0.4 «второй маршрут, NavMesh, реверс мыши»
- `PDZCharacter::Look`: вертикаль мыши инвертирована — `AddControllerPitchInput(-Axis.Y)`.
- Карта: склад-пристройка с двумя проходами в восточной стене (второй маршрут),
  `NavMeshBoundsVolume` на зал + склад, 2 потолочные лампы склада, PlayerStart
  перенесён на свободное место (300, -1050).
- `Tools/test_blockout.py` расширен до 45 проверок (маршруты, коллизии, NavMesh),
  все проходят; `Tools/build_blockout.py` обновлён.

## 2026-12-31 — v0.3 «blockout-карта и фикс подбора топора»
- `WeaponThrowComponent`: подбор топора сферой 12 см на 400 см вместо линии 250 см;
  `ThrownAxe`: порог покоя по угловой скорости 360°/с.
- Добавлена карта `/Game/Maps/DeadDistrict/Blockout` (зона D «Центральный завод»,
  «Заброшенный цех»): greybox, серые материалы, 8 окон, свет из окон, туман,
  серый пост-процесс, PlayerStart, `PDZGameMode`; генератор `Tools/build_blockout.py`.
- `EditorStartupMap`/`GameDefaultMap` переключены на новую карту; исправлен
  `ProjectID` в `Config/DefaultGame.ini`.
- Добавлен UE Python-тест `Tools/test_blockout.py` (29 проверок, все проходят).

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
