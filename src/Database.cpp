#include "Database.hpp"
#include <iostream>
#include <sstream>

// Database constructor initializes the SQLite database connection.
Database::Database(const std::string &dbPath) : db(nullptr), dbPath(dbPath) {
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::cerr << "Can't open database: " << sqlite3_errmsg(db) << std::endl;
        db = nullptr;
    }
}

// Database destructor closes the SQLite database connection.
Database::~Database() {
    if (db) {
        sqlite3_close(db);
    }
}

// Executes a SQL statement and returns true if successful.
bool Database::executeSQL(const std::string &sql) {
    char *errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

// Initializes the database schema.
bool Database::init() {
    std::string sql = "CREATE TABLE IF NOT EXISTS files ("
                      "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "path TEXT UNIQUE,"
                      "hash TEXT,"
                      "last_modified TEXT"
                      ");";
    return executeSQL(sql);
}

// Inserts or updates a file record in the database.
bool Database::insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified) {
    std::string sql = "UPDATE files SET hash = '" + hash + "', last_modified = '" + lastModified +
                      "' WHERE path = '" + filePath + "';";
    if (!executeSQL(sql)) {
        return false;
    }
    if (sqlite3_changes(db) == 0) {
        sql = "INSERT INTO files (path, hash, last_modified) VALUES ('" +
              filePath + "', '" + hash + "', '" + lastModified + "');";
        return executeSQL(sql);
    }
    return true;
}

// Checks if a file exists in the database and retrieves its stored hash.
bool Database::fileExists(const std::string &filePath, std::string &storedHash) {
    std::string sql = "SELECT hash FROM files WHERE path = '" + filePath + "';";
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "Failed to execute statement: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }
    bool exists = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        storedHash = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        exists = true;
    }
    sqlite3_finalize(stmt);
    return exists;
}

// Retrieves all file records from the database.
std::vector<FileRecord> Database::getAllRecords() {
    std::vector<FileRecord> records;
    std::string sql = "SELECT path, hash, last_modified FROM files;";
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        return records;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        FileRecord record;
        record.path = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        record.hash = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        record.last_modified = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
        records.push_back(record);
    }
    sqlite3_finalize(stmt);
    return records;
}

// Resets the database by dropping and recreating the files table.
bool Database::reset() {
    std::string sql = "DROP TABLE IF EXISTS files;";
    if (!executeSQL(sql)) {
        return false;
    }
    return init();
}
