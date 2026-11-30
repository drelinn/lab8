#pragma once

#include <string>

#include <sqlite_orm/sqlite_orm.h>

#include "EventSource.h"
#include "LogEntry.h"

// Опис відображення структур C++ на таблиці SQLite.
inline auto createStorage(const std::string& filename)
{
    using namespace sqlite_orm;

    return make_storage(
        filename,

        // Таблиця джерел подій (1)
        make_table(
            "EventSource",
            make_column("id", &EventSource::id,
                        primary_key().autoincrement()),
            make_column("name", &EventSource::name, not_null()),
            make_column("type", &EventSource::type, not_null()),
            make_column("host", &EventSource::host, not_null()),
            make_column("status", &EventSource::status, not_null())
        ),

        // Таблиця записів журналу (N)
        make_table(
            "LogEntry",
            make_column("id", &LogEntry::id,
                        primary_key().autoincrement()),
            make_column("sourceId", &LogEntry::sourceId, not_null()),
            make_column("timestamp", &LogEntry::timestamp, not_null()),
            make_column("level", &LogEntry::level, not_null()),
            make_column("message", &LogEntry::message, not_null()),
            make_column("responseTimeMs", &LogEntry::responseTimeMs,
                        not_null()),
            foreign_key(&LogEntry::sourceId).references(&EventSource::id)
        )
    );
}

// Тип сховища визначається автоматично; decltype не виконує createStorage.
using Storage = decltype(createStorage(""));

// Налаштування з'єднання: увімкнення зовнішніх ключів (для кожного
// з'єднання), утримання з'єднання відкритим та синхронізація схеми.
void configureStorage(Storage& storage);
