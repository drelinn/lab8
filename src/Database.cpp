#include "Database.h"

#include <stdexcept>
#include <string>

void configureStorage(Storage& storage)
{
    // on_open викликається при кожному відкритті з'єднання,
    // тому PRAGMA застосовується до відповідного з'єднання.
    storage.on_open = [](sqlite3* db)
    {
        char* errorMessage = nullptr;
        const int rc = sqlite3_exec(
            db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, &errorMessage);
        if (rc != SQLITE_OK)
        {
            std::string message = errorMessage ? errorMessage : "unknown error";
            sqlite3_free(errorMessage);
            throw std::runtime_error(
                "Cannot enable foreign keys: " + message);
        }
    };

    // Має викликатися ПІСЛЯ встановлення on_open.
    storage.open_forever();
    storage.sync_schema();
}
