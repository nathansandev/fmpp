#include "Database.hpp"
#include "Time.hpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <unordered_set>

namespace fs = std::filesystem;

namespace {
void checkSqlite(sqlite3 *db, int result, const std::string &operation) {
    if (result != SQLITE_OK && result != SQLITE_DONE && result != SQLITE_ROW) {
        throw std::runtime_error(operation + ": " + sqlite3_errmsg(db));
    }
}

class Statement {
  public:
    Statement(sqlite3 *db, const std::string &sql) : db_(db), statement_(nullptr) {
        checkSqlite(db_, sqlite3_prepare_v2(db_, sql.c_str(), -1, &statement_, nullptr), "Preparing SQL statement");
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    sqlite3_stmt *get() const { return statement_; }
    void bindText(int index, const std::string &value) {
        checkSqlite(db_, sqlite3_bind_text(statement_, index, value.c_str(), -1, SQLITE_TRANSIENT), "Binding SQL value");
    }
    void bindNullableText(int index, const std::string &value) {
        if (value.empty()) checkSqlite(db_, sqlite3_bind_null(statement_, index), "Binding SQL value");
        else bindText(index, value);
    }
    void bindInt64(int index, std::int64_t value) {
        checkSqlite(db_, sqlite3_bind_int64(statement_, index, value), "Binding SQL integer");
    }

  private:
    sqlite3 *db_;
    sqlite3_stmt *statement_;
};

class Transaction {
  public:
    explicit Transaction(sqlite3 *db) : db_(db), active_(true) {
        char *error = nullptr;
        const int result = sqlite3_exec(db_, "BEGIN IMMEDIATE;", nullptr, nullptr, &error);
        if (result != SQLITE_OK) {
            const std::string message = error ? error : sqlite3_errmsg(db_);
            sqlite3_free(error);
            active_ = false;
            throw std::runtime_error("Starting database transaction: " + message);
        }
    }
    ~Transaction() {
        if (active_) sqlite3_exec(db_, "ROLLBACK;", nullptr, nullptr, nullptr);
    }
    void commit() {
        char *error = nullptr;
        const int result = sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, &error);
        if (result != SQLITE_OK) {
            const std::string message = error ? error : sqlite3_errmsg(db_);
            sqlite3_free(error);
            throw std::runtime_error("Committing database transaction: " + message);
        }
        active_ = false;
    }

  private:
    sqlite3 *db_;
    bool active_;
};

std::string columnText(sqlite3_stmt *statement, int column) {
    const auto *value = sqlite3_column_text(statement, column);
    return value ? reinterpret_cast<const char *>(value) : std::string();
}

bool tableHasColumn(sqlite3 *db, const std::string &name) {
    Statement statement(db, "PRAGMA table_info(files);");
    int result;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        if (columnText(statement.get(), 1) == name) return true;
    }
    checkSqlite(db, result, "Reading database schema");
    return false;
}

bool isWithinRoot(const std::string &filePath, const std::string &root) {
    const fs::path relative = fs::path(filePath).lexically_relative(fs::path(root));
    if (relative.empty()) return false;
    const auto first = relative.begin();
    return first == relative.end() || *first != "..";
}
} // namespace

Database::Database(const std::string &dbPath) : db(nullptr), dbPath(dbPath) {
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        const std::string error = db ? sqlite3_errmsg(db) : "SQLite could not allocate a database handle";
        if (db) sqlite3_close(db);
        db = nullptr;
        throw std::runtime_error("Can't open database '" + dbPath + "': " + error);
    }
}

Database::~Database() {
    if (db) sqlite3_close(db);
}

bool Database::executeSQL(const std::string &sql) {
    if (!db) return false;
    char *error = nullptr;
    const int result = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &error);
    if (result != SQLITE_OK) {
        std::cerr << "SQL error: " << (error ? error : sqlite3_errmsg(db)) << std::endl;
        sqlite3_free(error);
        return false;
    }
    return true;
}

bool Database::init() {
    if (!executeSQL("CREATE TABLE IF NOT EXISTS files ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "path TEXT UNIQUE,"
                    "hash TEXT,"
                    "last_modified TEXT,"
                    "observed_hash TEXT NOT NULL DEFAULT '',"
                    "present INTEGER NOT NULL DEFAULT 1,"
                    "last_seen_scan INTEGER"
                    ");")) return false;

    migrateFileColumns();
    if (!executeSQL("CREATE TABLE IF NOT EXISTS scan_roots ("
                    "root TEXT PRIMARY KEY,"
                    "initialized INTEGER NOT NULL DEFAULT 0"
                    ");")) return false;
    if (!executeSQL("CREATE TABLE IF NOT EXISTS scan_runs ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "root TEXT NOT NULL,"
                    "started_at TEXT NOT NULL,"
                    "completed_at TEXT,"
                    "complete INTEGER NOT NULL DEFAULT 0"
                    ");")) return false;
    if (!executeSQL("CREATE TABLE IF NOT EXISTS file_events ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "scan_id INTEGER,"
                    "event_type TEXT NOT NULL,"
                    "path TEXT NOT NULL,"
                    "occurred_at TEXT NOT NULL,"
                    "previous_hash TEXT,"
                    "current_hash TEXT"
                    ");")) return false;
    if (!executeSQL("CREATE INDEX IF NOT EXISTS file_events_path_id ON file_events(path, id);")) return false;
    normalizeStoredPaths();
    return true;
}

void Database::migrateFileColumns() {
    if (!tableHasColumn(db, "observed_hash") &&
        !executeSQL("ALTER TABLE files ADD COLUMN observed_hash TEXT NOT NULL DEFAULT '';")) {
        throw std::runtime_error("Could not add observed hash column");
    }
    if (!tableHasColumn(db, "present") &&
        !executeSQL("ALTER TABLE files ADD COLUMN present INTEGER NOT NULL DEFAULT 1;")) {
        throw std::runtime_error("Could not add file presence column");
    }
    if (!tableHasColumn(db, "last_seen_scan") && !executeSQL("ALTER TABLE files ADD COLUMN last_seen_scan INTEGER;")) {
        throw std::runtime_error("Could not add last scan column");
    }
    if (!executeSQL("UPDATE files SET observed_hash = COALESCE(hash, '') WHERE observed_hash = '';")) {
        throw std::runtime_error("Could not initialize observed hashes");
    }
}

void Database::normalizeStoredPaths() {
    std::vector<std::string> relativePaths;
    {
        Statement statement(db, "SELECT path FROM files;");
        int result;
        while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
            const std::string path = columnText(statement.get(), 0);
            if (!path.empty() && !fs::path(path).is_absolute()) relativePaths.push_back(path);
        }
        checkSqlite(db, result, "Reading stored file paths");
    }

    for (const auto &path : relativePaths) {
        const std::string absolutePath = fs::absolute(path).lexically_normal().string();
        Statement existing(db, "SELECT 1 FROM files WHERE path = ?;");
        existing.bindText(1, absolutePath);
        const int result = sqlite3_step(existing.get());
        checkSqlite(db, result, "Checking normalized file path");
        if (result == SQLITE_ROW) {
            Statement removeDuplicate(db, "DELETE FROM files WHERE path = ?;");
            removeDuplicate.bindText(1, path);
            checkSqlite(db, sqlite3_step(removeDuplicate.get()), "Removing duplicate legacy path");
        } else {
            Statement update(db, "UPDATE files SET path = ? WHERE path = ?;");
            update.bindText(1, absolutePath);
            update.bindText(2, path);
            checkSqlite(db, sqlite3_step(update.get()), "Normalizing stored file path");
        }
    }
}

bool Database::insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified) {
    Statement statement(db, "INSERT INTO files (path, hash, observed_hash, last_modified, present) VALUES (?, ?, ?, ?, 1) "
                            "ON CONFLICT(path) DO UPDATE SET hash=excluded.hash, observed_hash=excluded.observed_hash, "
                            "last_modified=excluded.last_modified, present=1;");
    statement.bindText(1, filePath);
    statement.bindText(2, hash);
    statement.bindText(3, hash);
    statement.bindText(4, lastModified);
    checkSqlite(db, sqlite3_step(statement.get()), "Writing file record");
    return true;
}

bool Database::fileExists(const std::string &filePath, std::string &storedHash) {
    Statement statement(db, "SELECT hash FROM files WHERE path = ?;");
    statement.bindText(1, filePath);
    const int result = sqlite3_step(statement.get());
    if (result == SQLITE_ROW) {
        storedHash = columnText(statement.get(), 0);
        return true;
    }
    checkSqlite(db, result, "Reading file baseline");
    return false;
}

bool Database::getFileRecord(const std::string &filePath, FileRecord &record) {
    Statement statement(db, "SELECT path, hash, observed_hash, last_modified, present FROM files WHERE path = ?;");
    statement.bindText(1, filePath);
    const int result = sqlite3_step(statement.get());
    if (result == SQLITE_ROW) {
        record.path = columnText(statement.get(), 0);
        record.hash = columnText(statement.get(), 1);
        record.observed_hash = columnText(statement.get(), 2);
        record.last_modified = columnText(statement.get(), 3);
        record.present = sqlite3_column_int(statement.get(), 4) != 0;
        return true;
    }
    checkSqlite(db, result, "Reading file record");
    return false;
}

std::vector<FileRecord> Database::getAllRecords() {
    std::vector<FileRecord> records;
    Statement statement(db, "SELECT path, hash, observed_hash, last_modified, present FROM files ORDER BY path;");
    int result;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        FileRecord record;
        record.path = columnText(statement.get(), 0);
        record.hash = columnText(statement.get(), 1);
        record.observed_hash = columnText(statement.get(), 2);
        record.last_modified = columnText(statement.get(), 3);
        record.present = sqlite3_column_int(statement.get(), 4) != 0;
        records.push_back(record);
    }
    checkSqlite(db, result, "Reading file records");
    return records;
}

std::vector<FileEvent> Database::getEvents(const std::string &path) {
    std::vector<FileEvent> events;
    Statement statement(db, path.empty()
                               ? "SELECT id, event_type, path, occurred_at, previous_hash, current_hash FROM file_events ORDER BY id DESC;"
                               : "SELECT id, event_type, path, occurred_at, previous_hash, current_hash FROM file_events WHERE path = ? ORDER BY id DESC;");
    if (!path.empty()) statement.bindText(1, path);
    int result;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        FileEvent event;
        event.id = sqlite3_column_int64(statement.get(), 0);
        event.event_type = columnText(statement.get(), 1);
        event.path = columnText(statement.get(), 2);
        event.occurred_at = columnText(statement.get(), 3);
        event.previous_hash = columnText(statement.get(), 4);
        event.current_hash = columnText(statement.get(), 5);
        events.push_back(event);
    }
    checkSqlite(db, result, "Reading file history");
    return events;
}

std::int64_t Database::beginScan(const std::string &root) {
    Transaction transaction(db);
    Statement addRoot(db, "INSERT INTO scan_roots(root, initialized) VALUES (?, 0) ON CONFLICT(root) DO NOTHING;");
    addRoot.bindText(1, root);
    checkSqlite(db, sqlite3_step(addRoot.get()), "Registering scan root");

    Statement statement(db, "INSERT INTO scan_runs(root, started_at, complete) VALUES (?, ?, 0);");
    statement.bindText(1, root);
    statement.bindText(2, currentUtcTimestamp());
    checkSqlite(db, sqlite3_step(statement.get()), "Starting scan record");
    const auto scanId = sqlite3_last_insert_rowid(db);
    transaction.commit();
    return scanId;
}

void Database::recordEvent(std::int64_t scanId, const std::string &eventType, const std::string &filePath,
                           const std::string &previousHash, const std::string &currentHash) {
    Statement statement(db, "INSERT INTO file_events(scan_id, event_type, path, occurred_at, previous_hash, current_hash) "
                            "VALUES (?, ?, ?, ?, ?, ?);");
    if (scanId > 0) statement.bindInt64(1, scanId);
    else checkSqlite(db, sqlite3_bind_null(statement.get(), 1), "Binding scan identifier");
    statement.bindText(2, eventType);
    statement.bindText(3, filePath);
    statement.bindText(4, currentUtcTimestamp());
    statement.bindNullableText(5, previousHash);
    statement.bindNullableText(6, currentHash);
    checkSqlite(db, sqlite3_step(statement.get()), "Recording file event");
}

std::string Database::observeFile(std::int64_t scanId, const std::string &root, const std::string &filePath,
                                  const std::string &hash, const std::string &lastModified) {
    Transaction transaction(db);
    Statement rootState(db, "SELECT initialized FROM scan_roots WHERE root = ?;");
    rootState.bindText(1, root);
    const int rootResult = sqlite3_step(rootState.get());
    checkSqlite(db, rootResult, "Reading scan root state");
    const bool initialized = rootResult == SQLITE_ROW && sqlite3_column_int(rootState.get(), 0) != 0;

    FileRecord existing;
    std::string eventType;
    if (!getFileRecord(filePath, existing)) {
        Statement insert(db, "INSERT INTO files(path, hash, observed_hash, last_modified, present, last_seen_scan) "
                             "VALUES (?, ?, ?, ?, 1, ?);");
        insert.bindText(1, filePath);
        insert.bindText(2, hash);
        insert.bindText(3, hash);
        insert.bindText(4, lastModified);
        insert.bindInt64(5, scanId);
        checkSqlite(db, sqlite3_step(insert.get()), "Tracking new file");
        eventType = initialized ? "added" : "tracked";
        recordEvent(scanId, eventType, filePath, "", hash);
    } else {
        if (!existing.present) eventType = "reappeared";
        else if (existing.observed_hash != hash) eventType = "modified";

        Statement update(db, "UPDATE files SET observed_hash = ?, last_modified = ?, present = 1, last_seen_scan = ? WHERE path = ?;");
        update.bindText(1, hash);
        update.bindText(2, lastModified);
        update.bindInt64(3, scanId);
        update.bindText(4, filePath);
        checkSqlite(db, sqlite3_step(update.get()), "Updating observed file state");
        if (!eventType.empty()) recordEvent(scanId, eventType, filePath, existing.observed_hash, hash);
    }
    transaction.commit();
    return eventType;
}

void Database::markPathSeen(std::int64_t scanId, const std::string &filePath) {
    Transaction transaction(db);
    FileRecord existing;
    if (getFileRecord(filePath, existing)) {
        Statement update(db, "UPDATE files SET present = 1, last_seen_scan = ? WHERE path = ?;");
        update.bindInt64(1, scanId);
        update.bindText(2, filePath);
        checkSqlite(db, sqlite3_step(update.get()), "Marking excluded file as seen");
        if (!existing.present) recordEvent(scanId, "reappeared", filePath, existing.observed_hash, "");
    }
    transaction.commit();
}

std::vector<std::string> Database::completeScan(std::int64_t scanId, const std::string &root,
                                                const std::vector<std::string> &seenPaths) {
    Transaction transaction(db);
    const std::unordered_set<std::string> seen(seenPaths.begin(), seenPaths.end());
    std::vector<FileRecord> records = getAllRecords();
    std::vector<std::string> deleted;
    for (const auto &record : records) {
        if (!record.present || seen.find(record.path) != seen.end() || !isWithinRoot(record.path, root)) continue;
        Statement update(db, "UPDATE files SET present = 0 WHERE path = ? AND present = 1;");
        update.bindText(1, record.path);
        checkSqlite(db, sqlite3_step(update.get()), "Marking missing file");
        if (sqlite3_changes(db) > 0) {
            recordEvent(scanId, "deleted", record.path, record.observed_hash, "");
            deleted.push_back(record.path);
        }
    }

    Statement finish(db, "UPDATE scan_runs SET completed_at = ?, complete = 1 WHERE id = ?;");
    finish.bindText(1, currentUtcTimestamp());
    finish.bindInt64(2, scanId);
    checkSqlite(db, sqlite3_step(finish.get()), "Completing scan record");
    Statement initializeRoot(db, "UPDATE scan_roots SET initialized = 1 WHERE root = ?;");
    initializeRoot.bindText(1, root);
    checkSqlite(db, sqlite3_step(initializeRoot.get()), "Completing scan root");
    transaction.commit();
    return deleted;
}

bool Database::acceptFile(const std::string &filePath, const std::string &hash, const std::string &lastModified) {
    Transaction transaction(db);
    FileRecord record;
    if (!getFileRecord(filePath, record)) {
        transaction.commit();
        return false;
    }
    if (!record.present) recordEvent(0, "reappeared", filePath, record.observed_hash, hash);
    if (record.hash != hash) recordEvent(0, "baseline_accepted", filePath, record.hash, hash);
    Statement update(db, "UPDATE files SET hash = ?, observed_hash = ?, last_modified = ?, present = 1 WHERE path = ?;");
    update.bindText(1, hash);
    update.bindText(2, hash);
    update.bindText(3, lastModified);
    update.bindText(4, filePath);
    checkSqlite(db, sqlite3_step(update.get()), "Accepting file baseline");
    transaction.commit();
    return true;
}

bool Database::reset() {
    if (!executeSQL("DROP TABLE IF EXISTS file_events; DROP TABLE IF EXISTS scan_runs; DROP TABLE IF EXISTS scan_roots; DROP TABLE IF EXISTS files;")) {
        return false;
    }
    return init();
}
