#ifndef DATABASE_H
#define DATABASE_H

#include <cstdint>
#include <sqlite3.h>
#include <string>
#include <vector>

struct FileRecord {
    std::string path;
    std::string hash; // Trusted baseline hash.
    std::string observed_hash;
    std::string last_modified;
    bool present = true;
};

struct FileEvent {
    std::int64_t id = 0;
    std::string event_type;
    std::string path;
    std::string occurred_at;
    std::string previous_hash;
    std::string current_hash;
};

class Database {
  public:
    explicit Database(const std::string &dbPath);
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;
    ~Database();

    bool init();
    bool insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified);
    bool fileExists(const std::string &filePath, std::string &storedHash);
    bool getFileRecord(const std::string &filePath, FileRecord &record);
    std::vector<FileRecord> getAllRecords();
    std::vector<FileEvent> getEvents(const std::string &path = "");

    std::int64_t beginScan(const std::string &root);
    std::string observeFile(std::int64_t scanId, const std::string &root, const std::string &filePath,
                            const std::string &hash, const std::string &lastModified);
    void markPathSeen(std::int64_t scanId, const std::string &filePath);
    std::vector<std::string> completeScan(std::int64_t scanId, const std::string &root,
                                         const std::vector<std::string> &seenPaths);
    bool acceptFile(const std::string &filePath, const std::string &hash, const std::string &lastModified);
    bool reset();

  private:
    sqlite3 *db;
    std::string dbPath;

    bool executeSQL(const std::string &sql);
    void recordEvent(std::int64_t scanId, const std::string &eventType, const std::string &filePath,
                     const std::string &previousHash, const std::string &currentHash);
    void migrateFileColumns();
    void normalizeStoredPaths();
};

#endif // DATABASE_H
