// Завдання 2: однакові операції (додавання та отримання за id)
// двома способами: SQLite C API (prepared statements) і sqlite_orm.

#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <sqlite3.h>

#include "Database.h"
#include "Demos.h"

namespace
{
    // RAII-обгортки, щоб не викликати sqlite3_close/finalize вручну
    // на кожному шляху виконання.
    struct DbCloser
    {
        void operator()(sqlite3* db) const { sqlite3_close(db); }
    };
    struct StmtFinalizer
    {
        void operator()(sqlite3_stmt* stmt) const { sqlite3_finalize(stmt); }
    };
    using DbPtr = std::unique_ptr<sqlite3, DbCloser>;
    using StmtPtr = std::unique_ptr<sqlite3_stmt, StmtFinalizer>;

    // ---------- Варіант 1: SQLite C API ----------

    int insertEventSourceRaw(sqlite3* db, const EventSource& source)
    {
        const char* sql =
            "INSERT INTO EventSource (name, type, host, status) "
            "VALUES (?, ?, ?, ?);";

        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        StmtPtr stmt(raw);

        const std::string* values[] = {
            &source.name, &source.type, &source.host, &source.status};
        for (int i = 0; i < 4; ++i)
        {
            if (sqlite3_bind_text(stmt.get(), i + 1, values[i]->c_str(),
                                  -1, SQLITE_TRANSIENT) != SQLITE_OK)
            {
                throw std::runtime_error(sqlite3_errmsg(db));
            }
        }

        if (sqlite3_step(stmt.get()) != SQLITE_DONE)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        return static_cast<int>(sqlite3_last_insert_rowid(db));
    }

    std::string columnText(sqlite3_stmt* stmt, int index)
    {
        const unsigned char* text = sqlite3_column_text(stmt, index);
        return text ? reinterpret_cast<const char*>(text) : std::string{};
    }

    std::optional<EventSource> findEventSourceByIdRaw(sqlite3* db, int id)
    {
        const char* sql =
            "SELECT id, name, type, host, status "
            "FROM EventSource WHERE id = ?;";

        sqlite3_stmt* raw = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &raw, nullptr) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        StmtPtr stmt(raw);

        if (sqlite3_bind_int(stmt.get(), 1, id) != SQLITE_OK)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }

        const int rc = sqlite3_step(stmt.get());
        if (rc == SQLITE_ROW)
        {
            EventSource source;
            source.id = sqlite3_column_int(stmt.get(), 0);
            source.name = columnText(stmt.get(), 1);
            source.type = columnText(stmt.get(), 2);
            source.host = columnText(stmt.get(), 3);
            source.status = columnText(stmt.get(), 4);
            return source;
        }
        if (rc != SQLITE_DONE)
        {
            throw std::runtime_error(sqlite3_errmsg(db));
        }
        return std::nullopt;
    }

    void printSource(const EventSource& source)
    {
        std::cout << "ID: " << source.id << '\n'
                  << "Name: " << source.name << '\n'
                  << "Type: " << source.type << '\n'
                  << "Host: " << source.host << '\n'
                  << "Status: " << source.status << '\n';
    }

    void rawPart(const std::string& file)
    {
        std::cout << "\n--- SQLite C API ---\n";

        sqlite3* rawDb = nullptr;
        if (sqlite3_open(file.c_str(), &rawDb) != SQLITE_OK)
        {
            std::string error = sqlite3_errmsg(rawDb);
            sqlite3_close(rawDb);
            throw std::runtime_error("Cannot open database: " + error);
        }
        DbPtr db(rawDb);

        // Схема має збігатися з ORM-відображенням (див. Database.h)
        const char* createSql =
            "CREATE TABLE IF NOT EXISTS EventSource ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " name TEXT NOT NULL,"
            " type TEXT NOT NULL,"
            " host TEXT NOT NULL,"
            " status TEXT NOT NULL);";
        char* errorMessage = nullptr;
        if (sqlite3_exec(db.get(), createSql, nullptr, nullptr,
                         &errorMessage) != SQLITE_OK)
        {
            std::string error = errorMessage ? errorMessage : "unknown error";
            sqlite3_free(errorMessage);
            throw std::runtime_error("SQL error: " + error);
        }

        const int id = insertEventSourceRaw(
            db.get(), {0, "raw-source", "Application", "srv-raw-01", "active"});
        std::cout << "Inserted EventSource ID: " << id << '\n';

        if (auto found = findEventSourceByIdRaw(db.get(), id))
        {
            std::cout << "EventSource found:\n";
            printSource(*found);
        }
        else
        {
            std::cout << "EventSource not found\n";
        }
    }

    // ---------- Варіант 2: sqlite_orm ----------

    void ormPart(const std::string& file)
    {
        std::cout << "\n--- sqlite_orm ---\n";

        auto storage = createStorage(file);
        configureStorage(storage);

        const int id = storage.insert(
            EventSource{0, "orm-source", "Application", "srv-orm-01", "active"});
        std::cout << "Inserted EventSource ID: " << id << '\n';

        if (auto found = storage.get_optional<EventSource>(id))
        {
            std::cout << "EventSource found:\n";
            printSource(*found);
        }
        else
        {
            std::cout << "EventSource not found\n";
        }
    }
}

void runComparisonDemo()
{
    std::cout << "\n=== SQLITE C API vs SQLITE_ORM ===\n";
    const std::string file = "eventlog_compare.db";
    rawPart(file);
    ormPart(file);
}
