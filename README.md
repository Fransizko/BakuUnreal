# BakuUnreal

Игра в открытом мире Баку и Абшерона на **Unreal Engine 5.9** (C++). Карта строится по открытым данным: 86 районов, реальные улицы, здания, деревья, светофоры, метро и автобусы по часам. В разработке.

Подробности, управление и порядок сборки города: [OXU.md](OXU.md) (на азербайджанском). Правила для участников и ИИ-агентов: [AGENTS.md](AGENTS.md).

## Что здесь есть
- `Baku/Source`, `Baku/Config`, `Baku/Scripts`: код игры, настройки, скрипты импорта.
- `Generator/Tools`: генератор города на Node.js и часть открытых исходных данных.
- `*.ps1`, `*.sh`: сборка, импорт, проверки. Пути в них рассчитаны на `D:\BakuUnreal` и `D:\Unreal\UE_5.9`.

## Установка
Нужны Windows 10/11, около 25 ГБ свободного места для проекта (плюс место для самого Unreal) и приглашение в закрытый репозиторий с ассетами.

1. Прими приглашение: https://github.com/Fransizko/BakuContent/invitations
2. Установи **Unreal Engine 5.9** (Epic Games Launcher) и **Visual Studio 2022** с компонентом «Game development with C++» («Разработка игр на C++»).
3. Установи Git и GitHub CLI, затем открой новое окно PowerShell:
   ```powershell
   winget install Git.Git GitHub.cli
   ```
4. Войди в GitHub тем аккаунтом, который получил приглашение:
   ```powershell
   gh auth login
   ```
5. Скачай проект (путь лучше короткий и без кириллицы, например `D:\`):
   ```powershell
   git clone https://github.com/Fransizko/BakuUnreal
   ```
6. Скачай ассеты (около 7 ГБ). Если связь оборвалась, просто запусти команду ещё раз:
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\BakuUnreal\setup.ps1
   ```
7. Открой `BakuUnreal\Baku\Baku.uproject`. На предложение собрать модули ответь **Yes**. Первый запуск долгий: собирается код и шейдеры. Окно с предупреждениями о `/Game/Landmarks/...` можно закрыть: это семь зданий, которых здесь нет (см. ниже). Игра запускается кнопкой Play.

## Чего здесь нет
- `Baku/Content` (около 8 ГБ): лежит в закрытом репозитории BakuContent, его скачивает `setup.ps1`.
- Купленной модели с CGTrader: её нельзя распространять. Поэтому на месте семи зданий (Flame Towers, Crystal Hall, Baku Eye, телебашня, администрация президента, Four Seasons, DTX) пусто, а генератор целиком без неё не отработает.
- Исходных моделей машин и людей, чужих фотографий, тяжёлых промежуточных данных генератора.

## Данные и лицензии
- Карта, маршруты автобусов: © OpenStreetMap contributors, ODbL.
- Здания: Overture Maps Foundation, Microsoft ML Buildings (ODbL). Высоты: 3D-GloBFP (CC BY 4.0). Рельеф: Mapzen Terrain Tiles.
- Кроны деревьев: карта высоты растительности Meta / WRI (CC BY 4.0).
- Машины: CC BY 4.0, авторы в `Generator/Assets/StreamingAssets/VehicleCredits.txt`. Люди: Microsoft Rocketbox (MIT).
- `Generator/Tools/vendor`: meshoptimizer (MIT), Earcut (ISC).

Для собственного кода лицензия не выдана: все права сохранены.
