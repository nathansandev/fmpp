#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <sqlite3.h>

class Database {
public:
    Database(const std::string &dbPath);
    ~Database();
    
    bool init();
    bool insertOrUpdateFile(const std::string &filePath, const std::string &hash, const std::string &lastModified);
    bool fileExists(const std::string &filePath, std::string &storedHash);
    
private:
    sqlite3 *db;
    std::string dbPath;
    bool executeSQL(const std::string &sql);
};

#endif // DATABASE_H
