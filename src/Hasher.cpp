#include "Hasher.hpp"
#include <openssl/evp.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <stdexcept>
#include <memory>

// Computes the SHA-256 hash of a file.
std::string Hasher::computeSHA256(const std::string &filePath) {
    const int bufSize = 32768;
    std::vector<unsigned char> buffer(bufSize);
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hashLen = 0;

    // Create and initialize the digest context
    using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    DigestContext mdctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!mdctx) {
        throw std::runtime_error("Failed to create EVP_MD_CTX");
    }

    // Initialize digest context for SHA256
    if (EVP_DigestInit_ex(mdctx.get(), EVP_sha256(), nullptr) != 1) {
        throw std::runtime_error("EVP_DigestInit_ex failed");
    }

    // Open the file in binary mode
    std::ifstream file(filePath, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to open file: " + filePath);
    }

    // Read file in chunks and update the digest
    while (file.read(reinterpret_cast<char *>(buffer.data()), buffer.size()) || file.gcount() > 0) {
        if (EVP_DigestUpdate(mdctx.get(), buffer.data(), static_cast<std::size_t>(file.gcount())) != 1) {
            throw std::runtime_error("EVP_DigestUpdate failed");
        }
    }
    if (file.bad()) {
        throw std::runtime_error("Error reading file: " + filePath);
    }

    // Finalize the digest and get the hash value
    if (EVP_DigestFinal_ex(mdctx.get(), hash, &hashLen) != 1) {
        throw std::runtime_error("EVP_DigestFinal_ex failed");
    }

    // Convert the hash to a hexadecimal string
    std::stringstream ss;
    for (unsigned int i = 0; i < hashLen; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return ss.str();
}
