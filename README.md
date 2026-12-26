# BakuUnreal

Игра в открытом мире Баку и Абшерона на **Unreal Engine 5.9** (C++). Карта строится по открытым данным: 86 районов, реальные улицы, здания, деревья, светофоры, метро и автобусы по часам. В разработке.

Подробности, управление и порядок сборки города: [OXU.md](OXU.md) (на азербайджанском). Правила для участников и ИИ-агентов: [AGENTS.md](AGENTS.md).

## Что здесь есть
- `Baku/Source`, `Baku/Config`, `Baku/Scripts`: код игры, настройки, скрипты импорта.
- `Generator/Tools`: генератор города на Node.js и часть открытых исходных данных.
- `*.ps1`, `*.sh`: сборка, импорт, проверки. Пути в них рассчитаны на `D:\BakuUnreal` и `D:\Unreal\UE_5.9`.

## Чего здесь нет
**Одного этого репозитория недостаточно, чтобы запустить игру.** Не загружены:
- `Baku/Content` (готовые ассеты, около 8 ГБ);
- купленная модель с CGTrader (`Generator/Tools/data/purchased`) и всё, что из неё сделано: её нельзя выкладывать в открытый доступ;
- модели машин и людей, чужие фотографии, тяжёлые промежуточные данные.

## Данные и лицензии
- Карта, маршруты автобусов: © OpenStreetMap contributors, ODbL.
- Здания: Overture Maps Foundation, Microsoft ML Buildings (ODbL). Высоты: 3D-GloBFP (CC BY 4.0). Рельеф: Mapzen Terrain Tiles.
- Кроны деревьев: карта высоты растительности Meta / WRI (CC BY 4.0).
- Машины: CC BY 4.0, авторы в `Generator/Assets/StreamingAssets/VehicleCredits.txt`. Люди: Microsoft Rocketbox (MIT).
- `Generator/Tools/vendor`: meshoptimizer (MIT), Earcut (ISC).

Для собственного кода лицензия не выдана: все права сохранены.
