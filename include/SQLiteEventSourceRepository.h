#pragma once

#include "Database.h"
#include "IEventSourceRepository.h"

// Реалізація репозиторію через sqlite_orm.
// Сховище належить викликаючому коду (спільне для всіх репозиторіїв),
// тому всі компоненти працюють з одним з'єднанням.
class SQLiteEventSourceRepository : public IEventSourceRepository
{
public:
    explicit SQLiteEventSourceRepository(Storage& storage);

    int add(const EventSource& source) override;
    std::optional<EventSource> findById(int id) override;
    std::vector<EventSource> findAll() override;
    bool update(const EventSource& source) override;
    bool remove(int id) override;

private:
    Storage& storage_;
};
