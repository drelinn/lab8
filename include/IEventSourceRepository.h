#pragma once

#include <optional>
#include <vector>

#include "EventSource.h"

// Інтерфейс доступу до основної сутності. Не містить типів SQLite/sqlite_orm.
class IEventSourceRepository
{
public:
    virtual ~IEventSourceRepository() = default;

    // Create
    virtual int add(const EventSource& source) = 0;

    // Read
    virtual std::optional<EventSource> findById(int id) = 0;
    virtual std::vector<EventSource> findAll() = 0;

    // Update: true - запис існував і оновлений, false - запис не знайдено
    virtual bool update(const EventSource& source) = 0;

    // Delete: true - запис видалено, false - запис не знайдено
    virtual bool remove(int id) = 0;
};
