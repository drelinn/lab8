#pragma once

#include <string>

// Основна (батьківська) сутність: джерело подій
// (застосунок, сервіс, мережевий вузол, СУБД тощо).
struct EventSource
{
    int id = 0;
    std::string name;    // назва джерела, напр. "auth-service"
    std::string type;    // тип: Application / Network / Database / Batch
    std::string host;    // вузол, на якому працює джерело
    std::string status;  // active / maintenance / inactive
};
