#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <sqlite3.h>

// FileRecord struct represents a record of a file in the database.
struct FileRecord {
    std::string path;
    std::string hash;
    std::string last_modified;
};

// Database class manages SQLite database operations for file monitoring.
class Database {
  public:
    // Constructor initializes the database connection.
    Database(const std::string &dbPath);

    // Destructor closes the database connection.
    ~Database();

    // Initializes the database schema.
    bool init();

    // Inserts or updates a file record in the database.
    bool insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified);

    // Checks if a file exists in the database and retrieves its stored hash.
    bool fileExists(const std::string &filePath, std::string &storedHash);

    // Retrieves all file records from the database.
    std::vector<FileRecord> getAllRecords();

    // Resets the database by dropping and recreating the files table.
    bool reset();

  private:
    sqlite3 *db;
    std::string dbPath;

    // Executes a SQL statement and returns true if successful.
    bool executeSQL(const std::string &sql);
};

#endif // DATABASE_H
