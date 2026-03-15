#include "../../core/veldra.h"

namespace veldradb {

Database::Database() {
    db_ = veldra_init();
    if (!db_) {
        throw std::runtime_error(std::string("Failed to initialize VeldraDB: ") + veldra_get_last_error());
    }
}

Database::~Database() {
    if (db_) {
        veldra_close(db_);
        db_ = nullptr;
    }
}

Database::Database(Database&& other) noexcept : db_(other.db_) {
    other.db_ = nullptr;
}

Database& Database::operator=(Database&& other) noexcept {
    if (this != &other) {
        if (db_) {
            veldra_close(db_);
        }
        db_ = other.db_;
        other.db_ = nullptr;
    }
    return *this;
}

std::string Database::query(const std::string& sql) {
    if (!db_) {
        throw std::runtime_error("Database is closed");
    }

    VeldraResult* result = veldra_query(db_, sql.c_str());
    if (!result) {
        throw std::runtime_error(std::string("Query failed: ") + veldra_get_last_error());
    }

    std::string output = veldra_result_get_text(result);
    veldra_free_result(result);
    return output;
}

} // namespace veldradb
