#include <filesystem>
#include <iostream>
#include <string>

#include "Database.h"
#include "Demos.h"
#include "TestData.h"

int main()
{
    try
    {
        // Повторний запуск без накопичення тестових записів:
        // демонстраційні БД створюються заново.
        for (const char* file : {"eventlog_compare.db", "eventlog.db",
                                 "eventlog_no_transaction.db"})
        {
            std::filesystem::remove(file);
        }

        runComparisonDemo();

        {
            auto storage = createStorage("eventlog.db");
            configureStorage(storage);

            seedTestData(storage);
            runRepositoryDemo(storage);
            runQueryDemo(storage);
            runTransactionDemo(storage);
        }

        runWithoutTransactionDemo();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Application error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
