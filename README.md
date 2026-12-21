<div align="center">
  <img src="doc/assets/mode-ix-banner.svg" alt="Mode-IX Engine — форк IX-Ray 1.3.4, мастерская s1lwin" width="960" />
  <h1>Mode-IX Engine</h1>
  <p><strong>Глобальная переработка IX-Ray 1.3.4 под проекты модмейкера s1lwin</strong></p>
  <p>
    <a href="https://github.com/ixray-team/ixray-1.6-stcop"><img alt="Основа: IX-Ray 1.3.4" src="https://img.shields.io/badge/IX--Ray-1.3.4-d4a15a?style=for-the-badge&amp;logo=github" /></a>
    <a href="https://github.com/modexteam/modeix_engine/actions/workflows/build-engine.yml"><img alt="Сборки Mode-IX" src="https://img.shields.io/badge/Actions-%D0%A1%D0%B1%D0%BE%D1%80%D0%BA%D0%B8-51695a?style=for-the-badge&amp;logo=githubactions&amp;logoColor=white" /></a>
    <a href="LICENSE.md"><img alt="Лицензия и условия распространения" src="https://img.shields.io/badge/License-%D0%A3%D1%81%D0%BB%D0%BE%D0%B2%D0%B8%D1%8F-89554d?style=for-the-badge&amp;logo=bookstack&amp;logoColor=white" /></a>
  </p>
  <p><a href="#назначение">◈ О движке</a> · <a href="#механики">⚙ Механики</a> · <a href="#сборка">🛠 Сборка</a> · <a href="#проекты">🎮 Проекты</a></p>
</div>

<a id="назначение"></a>

## 🎯 Назначение

**Mode-IX Engine** — самостоятельный форк **IX-Ray 1.3.4** для **S.T.A.L.K.E.R.: Зов Припяти**, существенно переработанный под личные задачи модмейкера **s1lwin**. Это не официальный релиз IX-Ray и не универсальная платформа для всех модов: решения здесь принимаются под конкретные проекты, их игровые системы и пайплайн разработки.

Репозиторий содержит исходники движка и сопутствующие файлы `gamedata`. Он не заменяет оригинальную игру или комплект ресурсов конкретного мода. Совместимость со сторонними модами и сборками не гарантируется.

<a id="механики"></a>

## ⚙️ Механики и документация

| | Возможность | Материалы |
|:--:|:--|:--|
| 🧗 | Паркур и захват уступов | [Настройка и диагностика](doc/ledge-grabbing.rus.md) |
| 📟 | Интерактивный 3D-ПДА | [Подключение и режимы](doc/pda-3d-port.rus.md) |
| 🗺️ | Квестовые маркеры | [Story ID и конфигурация](doc/quest-markers.rus.md) |
| 🧬 | Исследования и прогрессия | [Навыки, специализации, награды](doc/pda-progression.rus.md) |
| 👣 | Маршруты NPC | [`walker_type`: ходьба и бег](doc/walker-type.rus.md) |
| 🧱 | Физические коллизии | [`ignore_dynamic` и `ignore_static`](doc/physics-collision-flags.rus.md) |
| 🔧 | Ремонт оружия в инвентаре | Временное окно подтверждения бесплатного ремонта |
| 🔍 | Осмотр предметов в 3D | [Выбор модели и управление](doc/item-inspection.rus.md) |

Статус отдельных возможностей и ограничения описаны в их документации. Старые [журналы изменений](.github/CHANGELOG.md) и [список участников](.github/CONTRIBUTORS.md) содержат в том числе историю upstream.

<a id="сборка"></a>

## 🛠️ Сборка

Для Windows x64 используйте Visual Studio 2022 с компонентами C++ и CMake. Из корня репозитория:

```sh
cmake --preset Engine-x64-Windows
cmake --build --preset Engine-x64-Windows-Release
```

Другие варианты перечислены в [`CMakePresets.json`](CMakePresets.json). [GitHub Actions](https://github.com/modexteam/modeix_engine/actions/workflows/build-engine.yml) показывает статус сборок движка. Готовый движок и ресурсы конкретного проекта следует проверять вместе: успешная сборка не подтверждает игровую совместимость.

## 🔗 Мои источники

<a href="https://ap-pro.ru/profile/165876-s1lvvin/"><img alt="Профиль s1lwin на AP-PRO" src="https://img.shields.io/badge/AP--PRO-s1lwin-d4a15a?style=for-the-badge" /></a>
<a href="https://t.me/Propoved_Greha"><img alt="Telegram-канал «Проповедь Грешника»" src="https://img.shields.io/badge/Telegram-%D0%9F%D1%80%D0%BE%D0%BF%D0%BE%D0%B2%D0%B5%D0%B4%D1%8C_%D0%93%D1%80%D0%B5%D1%88%D0%BD%D0%B8%D0%BA%D0%B0-229ED9?style=for-the-badge&amp;logo=telegram&amp;logoColor=white" /></a>

<a id="проекты"></a>

## 🎮 Мои проекты

- 🕯️ **[Проповедь Грешника: Начало](https://ap-pro.ru/forums/topic/13707-propoved-greshnika-nachalo/)** — тема проекта на AP-PRO.
- ☢️ **[Fate Of Stalker: Redemption](https://ap-pro.ru/forums/topic/11439-fate-of-stalker-redemption-v-razrabotke/)** — тема разработки на AP-PRO.

## 📜 Лицензия и авторство

**Основа:** [IX-Ray Team и участники IX-Ray](https://github.com/ixray-team/ixray-1.6-stcop), на базе X-Ray от GSC Game World. **Mode-IX:** переработка под задачи **s1lwin**.

Исходное лицензионное уведомление IX-Ray сохранено в [`LICENSE.md`](LICENSE.md) ([русский текст](doc/LICENSE.rus.md)). Оно не разрешает продажу копий. Отдельные материалы могут иметь собственные условия: см. [`NOTICE.md`](NOTICE.md) и уведомления в соответствующих файлах. Mode-IX не является официальным продуктом IX-Ray Team или GSC Game World.
