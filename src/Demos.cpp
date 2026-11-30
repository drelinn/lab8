#include "Demos.h"

#include <filesystem>
#include <iostream>
#include <string>

#include "EventSource.h"
#include "LogEntry.h"
#include "LogEntryRepository.h"
#include "SQLiteEventSourceRepository.h"

namespace
{
    void printSource(const EventSource& s)
    {
        std::cout << s.id << " | " << s.name << " | " << s.type << " | "
                  << s.host << " | " << s.status << '\n';
    }

    void printEntry(const LogEntry& e)
    {
        std::cout << e.id << " | src=" << e.sourceId << " | " << e.timestamp
                  << " | " << e.level << " | " << e.message << " | "
                  << e.responseTimeMs << " ms\n";
    }

    void printCounts(Storage& storage, const char* label)
    {
        std::cout << label << ": EventSource=" << storage.count<EventSource>()
                  << ", LogEntry=" << storage.count<LogEntry>() << '\n';
    }

    bool sourceExists(Storage& storage, const std::string& name)
    {
        using namespace sqlite_orm;
        return !storage
                    .get_all<EventSource>(where(c(&EventSource::name) == name))
                    .empty();
    }

    // Змістовна транзакційна операція предметної області:
    // реєстрація нового джерела подій разом з початковим записом журналу.
    //  - breakForeignKey: навмисно порушує зовнішній ключ другої операції;
    //  - commitResult: що повернути з функції транзакції (true/false).
    bool registerSourceWithInitialEntry(Storage& storage,
                                        const EventSource& source,
                                        const std::string& timestamp,
                                        bool breakForeignKey,
                                        bool commitResult)
    {
        return storage.transaction([&]()
        {
            const int sourceId = storage.insert(source);   // операція 1

            LogEntry entry{
                0,
                breakForeignKey ? -1 : sourceId,
                timestamp,
                "INFO",
                "Source registered: " + source.name,
                0.0};
            storage.insert(entry);                         // операція 2

            return commitResult;
        });
    }
}

// ---------------------------------------------------------------
// Завдання 4: Repository
// ---------------------------------------------------------------
void runRepositoryDemo(Storage& storage)
{
    std::cout << "\n=== REPOSITORY DEMONSTRATION ===\n";

    SQLiteEventSourceRepository sqliteRepository(storage);
    IEventSourceRepository& repository = sqliteRepository;   // через інтерфейс

    std::cout << "\nCREATE\n";
    const int id = repository.add(
        {0, "temp-source", "Application", "srv-temp-01", "active"});
    std::cout << "Inserted EventSource ID: " << id << '\n';

    std::cout << "\nREAD (findById)\n";
    auto found = repository.findById(id);
    if (found)
    {
        printSource(*found);
    }

    std::cout << "\nREAD (not existing id = 9999)\n";
    std::cout << "Found: " << std::boolalpha
              << repository.findById(9999).has_value() << '\n';

    std::cout << "\nUPDATE\n";
    if (found)
    {
        found->status = "maintenance";
        std::cout << "Updated: " << std::boolalpha
                  << repository.update(*found) << '\n';
        if (auto after = repository.findById(id))
        {
            std::cout << "New status: " << after->status << '\n';
        }
    }
    EventSource ghost{9999, "ghost", "Application", "none", "inactive"};
    std::cout << "Update of not existing record: " << std::boolalpha
              << repository.update(ghost) << '\n';

    std::cout << "\nREAD ALL\n";
    for (const auto& item : repository.findAll())
    {
        printSource(item);
    }

    std::cout << "\nDELETE of source with log entries (id = 1)\n";
    try
    {
        repository.remove(1);
        std::cout << "Unexpected: deletion succeeded\n";
    }
    catch (const std::exception& ex)
    {
        std::cout << "Deletion rejected: " << ex.what() << '\n';
    }

    std::cout << "\nDELETE of temporary source\n";
    std::cout << "Removed: " << std::boolalpha << repository.remove(id) << '\n';
    std::cout << "Record exists after deletion: " << std::boolalpha
              << repository.findById(id).has_value() << '\n';
    std::cout << "Remove again: " << std::boolalpha
              << repository.remove(id) << '\n';
}

// ---------------------------------------------------------------
// Завдання 5: запити
// ---------------------------------------------------------------
void runQueryDemo(Storage& storage)
{
    std::cout << "\n=== ORM QUERY DEMONSTRATION ===\n";
    LogEntryRepository logs(storage);

    std::cout << "\n1. Filtering: ERROR entries since 2026-11-01:\n";
    for (const auto& e : logs.findByLevelSince("ERROR", "2026-11-01 00:00:00"))
    {
        printEntry(e);
    }

    std::cout << "\n2. Sorting + LIMIT: 3 slowest entries:\n";
    for (const auto& e : logs.slowest(3))
    {
        printEntry(e);
    }

    std::cout << "\n3. Aggregation:\n";
    std::cout << "COUNT(*): " << logs.totalCount() << '\n';
    std::cout << "AVG(responseTimeMs): " << logs.averageResponseTime() << '\n';

    std::cout << "\n3a. GROUP BY sourceId (count, average):\n";
    for (const auto& s : logs.statsBySource())
    {
        std::cout << "Source ID: " << s.sourceId
                  << " | entries: " << s.entryCount
                  << " | avg ms: " << s.averageResponseMs << '\n';
    }

    std::cout << "\n3b. GROUP BY level:\n";
    for (const auto& l : logs.countByLevel())
    {
        std::cout << l.level << ": " << l.count << '\n';
    }

    std::cout << "\n4. INNER JOIN: entries slower than 1000 ms:\n";
    for (const auto& r : logs.joinWithSource(1000.0))
    {
        std::cout << r.sourceName << " | " << r.timestamp << " | " << r.level
                  << " | " << r.message << " | " << r.responseTimeMs << '\n';
    }

    std::cout << "\n5. Related records (history of source 3):\n";
    for (const auto& e : logs.findBySource(3))
    {
        printEntry(e);
    }
}

// ---------------------------------------------------------------
// Завдання 6: транзакції
// ---------------------------------------------------------------
void runTransactionDemo(Storage& storage)
{
    std::cout << "\n=== TRANSACTION DEMONSTRATION ===\n";
    printCounts(storage, "Initial state");

    // --- Сценарій 1: успішний (COMMIT) ---
    std::cout << "\nScenario 1: successful transaction (COMMIT)\n";
    printCounts(storage, "Before");
    const bool committed = registerSourceWithInitialEntry(
        storage, {0, "cache-redis", "Database", "srv-cache-01", "active"},
        "2026-11-20 09:00:00", false, true);
    std::cout << "Transaction committed: " << std::boolalpha << committed << '\n';
    printCounts(storage, "After");
    std::cout << "cache-redis exists: " << std::boolalpha
              << sourceExists(storage, "cache-redis") << '\n';

    // --- Сценарій 2: помилка другої операції (ROLLBACK через виняток) ---
    std::cout << "\nScenario 2: second operation violates FOREIGN KEY (ROLLBACK)\n";
    printCounts(storage, "Before");
    try
    {
        registerSourceWithInitialEntry(
            storage, {0, "mail-relay", "Network", "srv-mail-01", "active"},
            "2026-11-20 09:05:00", true, true);
        std::cout << "Unexpected: transaction succeeded\n";
    }
    catch (const std::exception& ex)
    {
        std::cout << "Transaction failed: " << ex.what() << '\n';
        std::cout << "Changes rolled back\n";
    }
    printCounts(storage, "After");
    std::cout << "mail-relay exists: " << std::boolalpha
              << sourceExists(storage, "mail-relay") << '\n';

    // --- Сценарій 3: функція транзакції повернула false (ROLLBACK) ---
    std::cout << "\nScenario 3: transaction function returns false (ROLLBACK)\n";
    printCounts(storage, "Before");
    const bool result = registerSourceWithInitialEntry(
        storage, {0, "proxy-cache", "Network", "srv-proxy-01", "active"},
        "2026-11-20 09:10:00", false, false);
    std::cout << "Transaction committed: " << std::boolalpha << result << '\n';
    printCounts(storage, "After");
    std::cout << "proxy-cache exists: " << std::boolalpha
              << sourceExists(storage, "proxy-cache") << '\n';
}

// ---------------------------------------------------------------
// Ті самі дії без транзакції (окрема БД)
// ---------------------------------------------------------------
void runWithoutTransactionDemo()
{
    std::cout << "\n=== WITHOUT TRANSACTION ===\n";

    const std::string file = "eventlog_no_transaction.db";
    std::filesystem::remove(file);

    auto storage = createStorage(file);
    configureStorage(storage);

    printCounts(storage, "Before");
    try
    {
        const int sourceId = storage.insert(
            EventSource{0, "mail-relay", "Network", "srv-mail-01", "active"});
        std::cout << "EventSource inserted, ID: " << sourceId << '\n';

        // Навмисно некоректний зовнішній ключ
        storage.insert(LogEntry{
            0, -1, "2026-11-20 09:05:00", "INFO",
            "Source registered: mail-relay", 0.0});
    }
    catch (const std::exception& ex)
    {
        std::cout << "Operation failed: " << ex.what() << '\n';
    }
    printCounts(storage, "After");
    std::cout << "mail-relay exists: " << std::boolalpha
              << sourceExists(storage, "mail-relay")
              << "  (partial result: no rollback)\n";
}
