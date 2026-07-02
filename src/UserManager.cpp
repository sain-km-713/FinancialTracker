#include "UserManager.h"
#include "utils/CryptoUtils.h"
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

UserManager::UserManager(const std::string& dataDir) : dataDirectory(dataDir) {
    std::filesystem::create_directories(dataDirectory);
    loadAllUsers();
}

UserManager::~UserManager() {
    if (currentUser) {
        saveUserData();
    }
    saveAllUsers();
}

bool UserManager::registerUser(const std::string& username, const std::string& password) {
    if (users.find(username) != users.end()) {
        return false;
    }

    User newUser;
    newUser.username = username;
    newUser.passwordHash = CryptoUtils::hashPassword(password);
    newUser.preferredLanguage = "ru";
    newUser.theme = "light";

    users[username] = newUser;
    userGoals[username] = std::vector<FinancialGoal>();

    saveAllUsers();
    return true;
}

bool UserManager::loginUser(const std::string& username, const std::string& password) {
    auto it = users.find(username);
    if (it == users.end()) {
        return false;
    }

    if (CryptoUtils::verifyPassword(password, it->second.passwordHash)) {
        currentUser = std::make_unique<User>(it->second);
        loadUserGoals(username);
        return true;
    }
    return false;
}

void UserManager::logoutUser() {
    if (currentUser) {
        saveUserData();
        currentUser.reset();
    }
}

bool UserManager::loadUserData(const std::string& username) {
    loadUserGoals(username);
    return true;
}

bool UserManager::saveUserData() {
    if (currentUser) {
        saveUserGoals(currentUser->username);
        auto it = users.find(currentUser->username);
        if (it != users.end()) {
            it->second = *currentUser;
        }
        saveAllUsers();
        return true;
    }
    return false;
}

void UserManager::loadAllUsers() {
    std::string filePath = dataDirectory + "/users.json";
    if (!std::filesystem::exists(filePath)) {
        return;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) return;

    json j;
    file >> j;

    for (const auto& item : j) {
        User user = User::fromJson(item);
        users[user.username] = user;
    }
}

void UserManager::saveAllUsers() {
    std::string filePath = dataDirectory + "/users.json";
    json j = json::array();

    for (const auto& pair : users) {
        j.push_back(pair.second.toJson());
    }

    std::ofstream file(filePath);
    file << j.dump(4);
}

void UserManager::loadUserGoals(const std::string& username) {
    std::string filePath = dataDirectory + "/" + username + "_goals.json";
    if (!std::filesystem::exists(filePath)) {
        userGoals[username] = std::vector<FinancialGoal>();
        return;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) return;

    json j;
    file >> j;

    std::vector<FinancialGoal> goals;
    for (const auto& item : j) {
        goals.push_back(FinancialGoal::fromJson(item));
    }
    userGoals[username] = goals;
}

void UserManager::saveUserGoals(const std::string& username) {
    std::string filePath = dataDirectory + "/" + username + "_goals.json";
    json j = json::array();

    for (const auto& goal : userGoals[username]) {
        j.push_back(goal.toJson());
    }

    std::ofstream file(filePath);
    file << j.dump(4);
}

void UserManager::addGoal(const FinancialGoal& goal) {
    if (!currentUser) return;
    userGoals[currentUser->username].push_back(goal);
    saveUserGoals(currentUser->username);
}

void UserManager::updateGoal(const FinancialGoal& goal) {
    if (!currentUser) return;
    auto& goals = userGoals[currentUser->username];
    for (auto& g : goals) {
        if (g.id == goal.id) {
            g = goal;
            saveUserGoals(currentUser->username);
            break;
        }
    }
}

void UserManager::deleteGoal(const std::string& goalId) {
    if (!currentUser) return;
    auto& goals = userGoals[currentUser->username];
    goals.erase(std::remove_if(goals.begin(), goals.end(),
        [&goalId](const FinancialGoal& g) { return g.id == goalId; }),
        goals.end());
    saveUserGoals(currentUser->username);
}

std::vector<FinancialGoal> UserManager::getGoals() const {
    if (!currentUser) return std::vector<FinancialGoal>();
    return userGoals.at(currentUser->username);
}

FinancialGoal* UserManager::getGoal(const std::string& goalId) {
    if (!currentUser) return nullptr;
    auto& goals = userGoals[currentUser->username];
    for (auto& g : goals) {
        if (g.id == goalId) {
            return &g;
        }
    }
    return nullptr;
}

void UserManager::setTheme(const std::string& theme) {
    if (!currentUser) return;
    currentUser->theme = theme;
    saveUserData();
}

void UserManager::setLanguage(const std::string& language) {
    if (!currentUser) return;
    currentUser->preferredLanguage = language;
    saveUserData();
}