# EventLogORM — Лабораторна робота №8 (ТПП 2026)

**Тема:** Робота з БД через ORM (SQLite + sqlite_orm, Repository, транзакції).
**Варіант 1:** Система обробки журналів подій — `EventSource` (1) → `LogEntry` (N).

## Вимоги
- Visual Studio 2022/2026 з компонентом «Розробка настільних застосунків на C++» (CMake, Ninja)
- vcpkg (змінна середовища `VCPKG_ROOT` вказує на каталог vcpkg)
- C++20

## Збирання та запуск
Командний рядок (Developer PowerShell for VS):
```
cmake --preset default
cmake --build --preset default
build\EventLogORM.exe
```
Або Visual Studio: **File → Open → Folder**, вибрати каталог проєкту, обрати конфігурацію `default`, запустити `EventLogORM.exe`.

> Для відтворюваності можна зафіксувати версію реєстру: `vcpkg x-update-baseline --add-initial-baseline`
> (додасть `builtin-baseline` у `vcpkg.json`).

Програма щоразу створює БД заново (`eventlog*.db`), тому повторні запуски не накопичують записи.

## Структура
| Файл | Призначення |
|---|---|
| `include/EventSource.h`, `LogEntry.h` | моделі даних (без залежностей від SQLite) |
| `include/Database.h`, `src/Database.cpp` | ORM-відображення, `configureStorage` (PRAGMA foreign_keys, sync_schema) |
| `include/IEventSourceRepository.h` | інтерфейс Repository |
| `include/SQLiteEventSourceRepository.h`, `src/...cpp` | реалізація через sqlite_orm |
| `include/LogEntryRepository.h`, `src/...cpp` | доступ до `LogEntry` + запити (фільтр, сортування, агрегати, JOIN) |
| `src/ComparisonDemo.cpp` | порівняння SQLite C API і sqlite_orm |
| `src/TestData.cpp` | 5 джерел + 15 записів журналу |
| `src/Demos.cpp` | сценарії: Repository, запити, транзакції |
| `src/main.cpp` | послідовний запуск усіх демонстрацій |

## Очікувані результати (для перевірки)
- Тестові дані: EventSource = 5, LogEntry = 15
- ERROR з 2026-11-01: записи id 3, 5, 9, 11
- Топ-3 за часом відгуку: id 7 (15200), 5 (5000), 15 (3100)
- COUNT = 15, AVG(responseTimeMs) ≈ 2113.05
- Групування за рівнем: CRITICAL 2, ERROR 5, INFO 5, WARNING 3
- JOIN (> 1000 мс): 6 рядків
- Транзакція COMMIT: 5/15 → 6/16; ROLLBACK (виняток) і `return false`: стан не змінюється (6/16)
- Без транзакції: джерело `mail-relay` лишається (1/0) — часткове збереження

## GitHub
```
git init
git add .
git commit -m "Lab 8: EventLogORM"
git branch -M main
git remote add origin <URL вашого репозиторію>
git push -u origin main
```
