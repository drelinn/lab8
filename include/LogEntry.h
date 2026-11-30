#pragma once

#include <string>

// Залежна (дочірня) сутність: запис журналу подій.
struct LogEntry
{
    int id = 0;
    int sourceId = 0;            // зовнішній ключ -> EventSource.id
    std::string timestamp;       // формат YYYY-MM-DD HH:MM:SS
    std::string level;           // INFO / WARNING / ERROR / CRITICAL
    std::string message;
    double responseTimeMs = 0.0; // числове поле для агрегатних обчислень
};
