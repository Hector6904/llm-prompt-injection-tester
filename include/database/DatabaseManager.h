#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <memory>
#include <string>

#ifdef HAVE_MYSQL
#include <cppconn/connection.h>
#endif

class DatabaseManager {
public:
    DatabaseManager();
    bool connect();
    // Returns the new run ID, or 0 on failure.
    int createTestRun(int modelId);
bool completeTestRun(int runId, int totalTests);
    bool createTestResult(
        int runId,
        int testId,
        const std::string& response,
        const std::string& status,
        const std::string& severity,
        const std::string& analysis,
        double executionTime,
        const std::string& prompt,
        bool isCustom
    );

private:
    std::string host_;
    std::string username_;
    std::string password_;
    std::string database_;

#ifdef HAVE_MYSQL
    std::unique_ptr<sql::Connection> connection_;
#endif
};

#endif
