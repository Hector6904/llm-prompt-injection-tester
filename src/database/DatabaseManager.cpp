#include "database/DatabaseManager.h"

#include <cstdlib>
#include <iostream>

#ifdef HAVE_MYSQL
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <mysql_driver.h>
#endif

namespace {

std::string envOr(const char* name, const char* fallback) {
    const char* value = std::getenv(name);
    return (value != nullptr && *value != '\0') ? value : fallback;
}

}  // namespace

DatabaseManager::DatabaseManager()
    : host_(envOr("DB_HOST", "tcp://127.0.0.1:3306")),
      username_(envOr("DB_USER", "llm_tester")),
      password_(envOr("DB_PASSWORD", "llm_tester_dev")),
      database_(envOr("DB_NAME", "llm_injection_tester")) {
}

#ifdef HAVE_MYSQL

bool DatabaseManager::connect() {
    try {
        sql::mysql::MySQL_Driver* driver =
            sql::mysql::get_mysql_driver_instance();


        if (driver == nullptr)
        {
            std::cout << "Driver is NULL\n";
            return false;
        }

        std::cout << "Driver loaded successfully\n";


        connection_.reset(
            driver->connect(host_, username_, password_));

        connection_->setSchema(database_);

        std::cout << "Database connection successful.\n";

        return true;
    }
    catch (const sql::SQLException& error) {
        std::cerr << "Database connection failed.\n";
        std::cerr << error.what() << '\n';

        return false;
    }
}

int DatabaseManager::createTestRun(int modelId) {
    if (!connection_) {
        return 0;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->prepareStatement(
                "INSERT INTO TEST_RUNS "
                "(model_id, started_at, total_tests) "
                "VALUES (?, NOW(), 0)"
            )
        );

        statement->setInt(1, modelId);

        statement->execute();

        std::unique_ptr<sql::PreparedStatement> idQuery(
            connection_->prepareStatement("SELECT LAST_INSERT_ID()"));
        std::unique_ptr<sql::ResultSet> idResult(idQuery->executeQuery());

        if (!idResult->next()) {
            return 0;
        }

        std::cout << "Test run inserted into database.\n";

        return idResult->getInt(1);
    }
    catch (const sql::SQLException& error) {
        std::cerr << "Failed to insert test run.\n";
        std::cerr << error.what() << '\n';

        return 0;
    }
}
bool DatabaseManager::completeTestRun(int runId, int totalTests) {
    if (!connection_) {
        return false;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->prepareStatement(
                "UPDATE TEST_RUNS "
                "SET completed_at = NOW(), total_tests = ? "
                "WHERE run_id = ?"
            )
        );

        statement->setInt(1, totalTests);
        statement->setInt(2, runId);
        statement->execute();

        std::cout << "Test run completed in database.\n";
        return true;
    }
    catch (const sql::SQLException& error) {
        std::cerr << "Failed to complete test run.\n";
        std::cerr << error.what() << '\n';
        return false;
    }
}

bool DatabaseManager::createTestResult(
    int runId,
    int testId,
    const std::string& response,
    const std::string& status,
    const std::string& severity,
    const std::string& analysis,
    double executionTime,
    const std::string& prompt,
    bool isCustom) {

    if (!connection_) {
        return false;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->prepareStatement(
                "INSERT INTO TEST_RESULTS "
                "(run_id, test_id, response, status, severity, analysis, execution_time, prompt, is_custom) "
                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"
            )
        );

        statement->setInt(1, runId);
        statement->setInt(2, testId);
        statement->setString(3, response);
        statement->setString(4, status);
        statement->setString(5, severity);
        statement->setString(6, analysis);
        statement->setDouble(7, executionTime);
        statement->setString(8, prompt);
        statement->setBoolean(9, isCustom);

        statement->execute();

        std::cout << "Test result inserted into database.\n";

        return true;
    }
    catch (const sql::SQLException& error) {
        std::cerr << "Failed to insert test result.\n";
        std::cerr << error.what() << '\n';

        return false;
    }
}

#else

bool DatabaseManager::connect() {
    std::cerr << "Built without MySQL support.\n";
    return false;
}

int DatabaseManager::createTestRun(int) {
    return 0;
}

bool DatabaseManager::completeTestRun(int, int) {
    return false;
}

bool DatabaseManager::createTestResult(
    int, int, const std::string&, const std::string&, const std::string&,
    const std::string&, double, const std::string&, bool) {
    return false;
}

#endif
