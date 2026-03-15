#include "../headers/veldra_c_api.h"
#include "../headers/planner.h"
#include "../headers/executor.h"
#include <string>
#include <iostream>
#include <sstream>

// Simulating a DB and Result context since the current system is mostly stateless
struct VeldraDB {
    // In the future this wraps buffer pools, page managers, and worlds
    int dummy = 1;
};

struct VeldraResult {
    std::string text_output;
};

// Global thread-local error message
static thread_local std::string g_last_error;

// Helper to capture std::cout output from Executor
class RedirectCout {
    std::streambuf* old_buf;
    std::ostringstream ss;
public:
    RedirectCout() {
        old_buf = std::cout.rdbuf(ss.rdbuf());
    }
    ~RedirectCout() {
        std::cout.rdbuf(old_buf);
    }
    std::string get_string() const { return ss.str(); }
};

extern "C" {

VELDRA_API VeldraDB* veldra_init() {
    try {
        return new VeldraDB();
    } catch(const std::exception& e) {
        g_last_error = e.what();
        return nullptr;
    }
}

VELDRA_API VeldraResult* veldra_query(VeldraDB* db, const char* sql) {
    if (!db || !sql) {
        g_last_error = "Invalid arguments to veldra_query";
        return nullptr;
    }

    try {
        veldradb::query::Planner planner(sql);
        auto plan = planner.plan();
        
        // We capture cout to return the executor's output string to the wrapper.
        RedirectCout rc;
        veldradb::query::Executor executor;
        executor.execute(plan);

        VeldraResult* res = new VeldraResult();
        res->text_output = rc.get_string();
        return res;
        
    } catch(const std::exception& e) {
        g_last_error = e.what();
        return nullptr;
    }
}

VELDRA_API const char* veldra_result_get_text(VeldraResult* result) {
    if (!result) return "";
    return result->text_output.c_str();
}

VELDRA_API void veldra_free_result(VeldraResult* result) {
    if (result) {
        delete result;
    }
}

VELDRA_API void veldra_close(VeldraDB* db) {
    if (db) {
        delete db;
    }
}

VELDRA_API const char* veldra_get_last_error() {
    return g_last_error.c_str();
}

} // extern "C"
