#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "Database.h"
#include "LogEntry.h"

// Результат агрегації за джерелом (GROUP BY sourceId).
struct SourceStats
{
    int sourceId = 0;
    int entryCount = 0;
    double averageResponseMs = 0.0;
};

// Результат агрегації за рівнем (GROUP BY level).
struct LevelCount
{
    std::string level;
    int count = 0;
};

// Результат JOIN: поля обох сутностей.
struct LogJoinRow
{
    std::string sourceName;
    std::string timestamp;
    std::string level;
    std::string message;
    double responseTimeMs = 0.0;
};

// Компонент доступу до залежної сутності LogEntry
// (окремий абстрактний інтерфейс не вимагається).
class LogEntryRepository
{
public:
    explicit LogEntryRepository(Storage& storage);

    // CRUD
    int add(const LogEntry& entry);
    std::optional<LogEntry> findById(int id);
    std::vector<LogEntry> findBySource(int sourceId);
    bool remove(int id);

    // Фільтрація за кількома полями
    std::vector<LogEntry> findByLevelSince(const std::string& level,
                                           const std::string& sinceTimestamp);
    // Сортування + обмеження кількості
    std::vector<LogEntry> slowest(int n);

    // Агрегація
    std::size_t totalCount();
    double averageResponseTime();
    std::vector<SourceStats> statsBySource();
    std::vector<LevelCount> countByLevel();

    // INNER JOIN EventSource + LogEntry
    std::vector<LogJoinRow> joinWithSource(double minResponseMs);

private:
    Storage& storage_;
};
