#include "CryptoUtils.h"
#include <sstream>
#include <iomanip>
#include <functional>
#include <random>
#include <algorithm>

std::string CryptoUtils::hashPassword(const std::string& password) {
    // Простой хеш для демонстрации (в реальном проекте используйте SHA-256 или bcrypt)
    std::hash<std::string> hasher;
    size_t hash = hasher(password);
    std::stringstream ss;
    ss << std::hex << std::setw(16) << std::setfill('0') << hash;
    return ss.str();
}

bool CryptoUtils::verifyPassword(const std::string& password, const std::string& hash) {
    // Сравниваем хеш введенного пароля с сохраненным хешем
    return hashPassword(password) == hash;
}

std::string CryptoUtils::encrypt(const std::string& data, const std::string& key) {
    // Простое XOR шифрование для демонстрации
    std::string result = data;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] ^= key[i % key.size()];
    }
    return result;
}

std::string CryptoUtils::decrypt(const std::string& data, const std::string& key) {
    // XOR симметричное шифрование
    return encrypt(data, key);
}