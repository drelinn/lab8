#include "TestData.h"

#include <iostream>
#include <vector>

void seedTestData(Storage& storage)
{
    storage.transaction([&]()
    {
        const std::vector<EventSource> sources = {
            {0, "auth-service",   "Application", "srv-app-01",  "active"},
            {0, "nginx-gateway",  "Network",     "srv-edge-01", "active"},
            {0, "postgres-main",  "Database",    "srv-db-01",   "active"},
            {0, "payment-worker", "Application", "srv-app-02",  "maintenance"},
            {0, "legacy-batch",   "Batch",       "srv-old-01",  "inactive"}
        };

        std::vector<int> ids;
        for (const auto& source : sources)
        {
            ids.push_back(storage.insert(source));
        }

        const std::vector<LogEntry> entries = {
            // auth-service
            {0, ids[0], "2026-11-01 08:15:00", "INFO",     "User login successful",           120.5},
            {0, ids[0], "2026-11-03 14:02:10", "WARNING",  "Slow token validation",           850.0},
            {0, ids[0], "2026-11-10 09:45:30", "ERROR",    "Invalid credentials burst",       300.0},
            // nginx-gateway
            {0, ids[1], "2026-11-02 10:00:00", "INFO",     "Request routed",                   45.2},
            {0, ids[1], "2026-11-05 16:20:45", "ERROR",    "Upstream timeout",               5000.0},
            {0, ids[1], "2026-11-12 11:11:11", "WARNING",  "High connection count",           210.0},
            // postgres-main
            {0, ids[2], "2026-11-01 00:30:00", "INFO",     "Nightly backup completed",      15200.0},
            {0, ids[2], "2026-11-08 13:40:00", "CRITICAL", "Disk space below 5 percent",       90.0},
            {0, ids[2], "2026-11-15 17:05:25", "ERROR",    "Deadlock detected",              1800.0},
            // payment-worker
            {0, ids[3], "2026-11-04 12:00:00", "INFO",     "Payment processed",               230.0},
            {0, ids[3], "2026-11-09 18:30:15", "ERROR",    "Gateway rejected transaction",    640.0},
            {0, ids[3], "2026-11-16 08:10:05", "WARNING",  "Retry limit approaching",         410.0},
            // legacy-batch
            {0, ids[4], "2026-10-20 03:00:00", "INFO",     "Batch started",                  1200.0},
            {0, ids[4], "2026-10-20 03:45:00", "ERROR",    "Batch aborted: file not found",  2500.0},
            {0, ids[4], "2026-11-18 03:00:00", "CRITICAL", "Batch crashed",                  3100.0}
        };

        for (const auto& entry : entries)
        {
            storage.insert(entry);
        }
        return true;
    });

    std::cout << "Test database prepared\n";
    std::cout << "EventSource records: " << storage.count<EventSource>() << '\n';
    std::cout << "LogEntry records: " << storage.count<LogEntry>() << '\n';
}
