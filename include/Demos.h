#pragma once

#include "Database.h"

// Завдання 2: порівняння SQLite C API та sqlite_orm
void runComparisonDemo();

// Завдання 4: CRUD через інтерфейс IEventSourceRepository
void runRepositoryDemo(Storage& storage);

// Завдання 5: фільтрація, сортування, агрегація, JOIN
void runQueryDemo(Storage& storage);

// Завдання 6: транзакції (COMMIT, ROLLBACK)
void runTransactionDemo(Storage& storage);

// Порівняння: ті самі дії без явної транзакції (окрема БД)
void runWithoutTransactionDemo();
