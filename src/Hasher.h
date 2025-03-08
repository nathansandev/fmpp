#ifndef HASHER_H
#define HASHER_H

#include <string>

class Hasher {
public:
    static std::string computeSHA256(const std::string &filePath);
};

#endif // HASHER_H
