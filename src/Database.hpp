#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <sqlite3.h>

struct FileRecord {  // Ensure this is defined
    std::string path;
    std::string hash;
    std::string last_modified;
};

class Database {
public:
    Database(const std::string &dbPath);
    ~Database();
    
    bool init();
    bool insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified);
    bool fileExists(const std::string &filePath, std::string &storedHash);
    
    std::vector<FileRecord> getAllRecords();  // Ensure this is declared
    bool reset();  // Ensure this is declared

private:
    sqlite3 *db;
    std::string dbPath;
    bool executeSQL(const std::string &sql);
};

#endif // DATABASE_H
