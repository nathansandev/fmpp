#ifndef HASHER_H
#define HASHER_H

#include <string>

// Hasher class provides functionality to compute the SHA-256 hash of a file.
class Hasher {
  public:
    // Computes the SHA-256 hash of a file.
    static std::string computeSHA256(const std::string &filePath);
};

#endif // HASHER_H
