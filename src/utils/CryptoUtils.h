#pragma once
#include <string>

class CryptoUtils {
public:
    static std::string hashPassword(const std::string& password);
    static bool verifyPassword(const std::string& password, const std::string& hash);

    static std::string encrypt(const std::string& data, const std::string& key);
    static std::string decrypt(const std::string& data, const std::string& key);
};