#include "LogEntryRepository.h"

LogEntryRepository::LogEntryRepository(Storage& storage)
    : storage_(storage)
{
}

int LogEntryRepository::add(const LogEntry& entry)
{
    return storage_.insert(entry);
}

std::optional<LogEntry> LogEntryRepository::findById(int id)
{
    return storage_.get_optional<LogEntry>(id);
}

std::vector<LogEntry> LogEntryRepository::findBySource(int sourceId)
{
    using namespace sqlite_orm;
    return storage_.get_all<LogEntry>(
        where(c(&LogEntry::sourceId) == sourceId),
        order_by(&LogEntry::timestamp).asc());
}

bool LogEntryRepository::remove(int id)
{
    if (!storage_.get_optional<LogEntry>(id))
    {
        return false;
    }
    storage_.remove<LogEntry>(id);
    return true;
}

// WHERE level = ? AND timestamp >= ?
std::vector<LogEntry> LogEntryRepository::findByLevelSince(
    const std::string& level, const std::string& sinceTimestamp)
{
    using namespace sqlite_orm;
    return storage_.get_all<LogEntry>(
        where(c(&LogEntry::level) == level &&
              c(&LogEntry::timestamp) >= sinceTimestamp),
        order_by(&LogEntry::timestamp).asc());
}

// ORDER BY responseTimeMs DESC LIMIT n
std::vector<LogEntry> LogEntryRepository::slowest(int n)
{
    using namespace sqlite_orm;
    return storage_.get_all<LogEntry>(
        order_by(&LogEntry::responseTimeMs).desc(),
        limit(n));
}

// COUNT(*)
std::size_t LogEntryRepository::totalCount()
{
    return static_cast<std::size_t>(storage_.count<LogEntry>());
}

// AVG(responseTimeMs)
double LogEntryRepository::averageResponseTime()
{
    return storage_.avg(&LogEntry::responseTimeMs);
}

// SELECT sourceId, COUNT(*), AVG(responseTimeMs) FROM LogEntry GROUP BY sourceId
std::vector<SourceStats> LogEntryRepository::statsBySource()
{
    using namespace sqlite_orm;
    auto rows = storage_.select(
        columns(&LogEntry::sourceId,
                sqlite_orm::count(),
                avg(&LogEntry::responseTimeMs)),
        group_by(&LogEntry::sourceId),
        order_by(&LogEntry::sourceId));

    std::vector<SourceStats> result;
    for (const auto& [sourceId, cnt, average] : rows)
    {
        result.push_back(SourceStats{
            static_cast<int>(sourceId),
            static_cast<int>(cnt),
            static_cast<double>(average)});
    }
    return result;
}

// SELECT level, COUNT(*) FROM LogEntry GROUP BY level
std::vector<LevelCount> LogEntryRepository::countByLevel()
{
    using namespace sqlite_orm;
    auto rows = storage_.select(
        columns(&LogEntry::level, sqlite_orm::count()),
        group_by(&LogEntry::level),
        order_by(&LogEntry::level));

    std::vector<LevelCount> result;
    for (const auto& [level, cnt] : rows)
    {
        result.push_back(LevelCount{level, static_cast<int>(cnt)});
    }
    return result;
}

// SELECT ... FROM EventSource INNER JOIN LogEntry ON EventSource.id = LogEntry.sourceId
std::vector<LogJoinRow> LogEntryRepository::joinWithSource(double minResponseMs)
{
    using namespace sqlite_orm;
    auto rows = storage_.select(
        columns(&EventSource::name,
                &LogEntry::timestamp,
                &LogEntry::level,
                &LogEntry::message,
                &LogEntry::responseTimeMs),
        inner_join<LogEntry>(
            on(c(&EventSource::id) == &LogEntry::sourceId)),
        where(c(&LogEntry::responseTimeMs) > minResponseMs),
        order_by(&LogEntry::responseTimeMs).desc());

    std::vector<LogJoinRow> result;
    for (const auto& [name, timestamp, level, message, ms] : rows)
    {
        result.push_back(LogJoinRow{name, timestamp, level, message, ms});
    }
    return result;
}
