#include "SQLiteEventSourceRepository.h"

SQLiteEventSourceRepository::SQLiteEventSourceRepository(Storage& storage)
    : storage_(storage)
{
}

int SQLiteEventSourceRepository::add(const EventSource& source)
{
    return storage_.insert(source);
}

std::optional<EventSource> SQLiteEventSourceRepository::findById(int id)
{
    return storage_.get_optional<EventSource>(id);
}

std::vector<EventSource> SQLiteEventSourceRepository::findAll()
{
    return storage_.get_all<EventSource>();
}

bool SQLiteEventSourceRepository::update(const EventSource& source)
{
    if (!storage_.get_optional<EventSource>(source.id))
    {
        return false;
    }
    storage_.update(source);
    return true;
}

bool SQLiteEventSourceRepository::remove(int id)
{
    if (!storage_.get_optional<EventSource>(id))
    {
        return false;
    }
    // Якщо існують пов'язані LogEntry, SQLite відхилить видалення
    // (виняток), бо каскадне видалення не налаштовано.
    storage_.remove<EventSource>(id);
    return true;
}
