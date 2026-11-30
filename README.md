Лабораторна робота №8 з дисципліни «Технології програмування та проєктування»
**Тема:** робота з БД через ORM (SQLite + sqlite_orm, патерн Repository, транзакції).
**Варіант 1:** система обробки журналів подій — `EventSource` (1) → `LogEntry` (N).
## Що реалізовано
- ORM-відображення двох сутностей на таблиці SQLite (`make_storage`, `make_table`, `make_column`, `foreign_key`, `sync_schema`)
- Перевірка зовнішніх ключів для кожного з'єднання (`PRAGMA foreign_keys = ON`)
- Патерн Repository: інтерфейс `IEventSourceRepository` + реалізація `SQLiteEventSourceRepository`; окремий `LogEntryRepository`
- Запити: фільтрація, сортування з `LIMIT`, `COUNT`/`AVG`, `GROUP BY`, `INNER JOIN`
- Транзакції: COMMIT, ROLLBACK (виняток і `return false`) та порівняння з виконанням без транзакції
- Порівняння SQLite C API (prepared statements) і sqlite_orm
## Збирання та запуск
Вимоги: Windows, Visual Studio з компонентом «Розробка настільних застосунків на C++» (CMake, Ninja, vcpkg), C++20.

### Крок 1. Вибір варіанта та проєктування моделі
За номером варіанта (1) предметна область — «Система обробки журналів подій». Основна сутність — **EventSource** (джерело подій), залежна — **LogEntry** (запис журналу). Зв'язок 1:N: одне джерело має багато записів, кожен запис належить одному джерелу.

- `EventSource`: `id` (PK), `name`, `type`, `host`, `status`
- `LogEntry`: `id` (PK), `sourceId` (FK → `EventSource.id`), `timestamp`, `level`, `message`, `responseTimeMs` (числове поле для агрегатів)

### Крок 2. Створення каталогу та структури проєкту
Створено порожню папку `EventLogORM` із підкаталогами `include` (заголовки) і `src` (реалізація).

### Крок 3. Залежності через vcpkg (manifest mode)
Створено `vcpkg.json` із залежностями `sqlite3` та `sqlite-orm`.

> Під час першої конфігурації vcpkg повернув помилку: потрібно вказати `builtin-baseline`. Команда `vcpkg x-update-baseline --add-initial-baseline` не спрацювала, бо vcpkg із Visual Studio не є git-репозиторієм. Тому хеш коміту реєстру, який вивела команда, було вписано у `vcpkg.json` вручну. Це також фіксує версії бібліотек і робить збірку відтворюваною.

### Крок 4. Налаштування CMake
- `CMakeLists.txt`: стандарт C++20, `find_package(SqliteOrm CONFIG REQUIRED)` і `find_package(unofficial-sqlite3 CONFIG REQUIRED)`, лінкування з `sqlite_orm::sqlite_orm` та `unofficial::sqlite3::sqlite3`
- `CMakePresets.json`: пресет `default` (Ninja, Debug, MSVC `cl`, тулчейн vcpkg через `VCPKG_ROOT`)

### Крок 5. Відкриття у Visual Studio та перевірка конфігурації
Папку відкрито командою **File → Open → Folder**. Visual Studio автоматично запустила CMake, vcpkg встановив залежності. У вікні «Output → CMake» з'явилось повідомлення про успішне завершення конфігурації.

### Крок 6. Моделі даних
Створено `EventSource.h` і `LogEntry.h` — прості структури без залежностей від SQLite.

### Крок 7. ORM-відображення
У `Database.h` описано функцію `createStorage()`, яка за допомогою `make_storage`, `make_table`, `make_column` відображає структури на таблиці. Для `LogEntry` додано `foreign_key(&LogEntry::sourceId).references(&EventSource::id)`. У `Database.cpp` функція `configureStorage()` вмикає `PRAGMA foreign_keys = ON` в обробнику `on_open`, викликає `open_forever()` і `sync_schema()`.

### Крок 8. Порівняння SQLite C API та sqlite_orm (`ComparisonDemo.cpp`)
Однакові операції (додавання запису і пошук за id) реалізовано двома способами: через SQLite C API (`sqlite3_prepare_v2`, `bind`, `step`, `column`, RAII-обгортки) і через `storage.insert()` та `storage.get_optional()`.

### Крок 9. Патерн Repository
- `IEventSourceRepository.h` — абстрактний інтерфейс (add, findById, findAll, update, remove)
- `SQLiteEventSourceRepository` — реалізація через sqlite_orm; пошук за id через `get_optional()`
- `LogEntryRepository` — окремий компонент для залежної сутності

### Крок 10. Тестові дані
У `TestData.cpp` функція `seedTestData()` додає 5 джерел і 15 записів журналу (в одній транзакції).

### Крок 11. Запити
У `LogEntryRepository` реалізовано: фільтрацію за рівнем і часом, сортування за часом відгуку з `LIMIT`, `COUNT` і `AVG`, `GROUP BY` за джерелом і рівнем, `INNER JOIN` з таблицею `EventSource`.

### Крок 12. Транзакції
У `Demos.cpp` реалізовано дію «реєстрація джерела разом з початковим записом журналу» через `storage.transaction()`. Протестовано сценарії: COMMIT; ROLLBACK через порушення зовнішнього ключа (виняток); ROLLBACK при `return false`; та ті самі дії без транзакції в окремій БД.

### Крок 13. Збирання та запуск
**Build → Build All**, потім запуск `EventLogORM.exe` без налагодження (Ctrl+F5). Результати виводяться в консоль і зафіксовані у звіті.

### Крок 14. Публікація на GitHub
```
git init
git add .
git commit -m "Lab 8: EventLogORM"
git branch -M main
git remote add origin <URL репозиторію>
git push -u origin main
```

## Структура проєкту

| Файл | Призначення |
|---|---|
| `include/EventSource.h`, `include/LogEntry.h` | моделі даних |
| `include/Database.h`, `src/Database.cpp` | ORM-відображення, налаштування з'єднання |
| `include/IEventSourceRepository.h` | інтерфейс репозиторію |
| `include/SQLiteEventSourceRepository.h`, `src/SQLiteEventSourceRepository.cpp` | реалізація через sqlite_orm |
| `include/LogEntryRepository.h`, `src/LogEntryRepository.cpp` | доступ до `LogEntry` і запити |
| `include/TestData.h`, `src/TestData.cpp` | тестові дані |
| `src/ComparisonDemo.cpp` | SQLite C API проти sqlite_orm |
| `src/Demos.cpp` | сценарії Repository, запитів і транзакцій |
| `src/main.cpp` | запуск усіх демонстрацій |

- `COUNT(*)` = 15, `AVG(responseTimeMs)` ≈ 2113.05
- за рівнями: CRITICAL 2, ERROR 5, INFO 5, WARNING 3
- COMMIT: 5/15 → 6/16; обидва ROLLBACK залишають 6/16
- без транзакції: `mail-relay` залишається в БД (1/0), записів журналу немає
