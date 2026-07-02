#pragma once
#include <string>
#include <map>
#include <vector>
#include <memory>
#include "models/User.h"
#include "models/FinancialGoal.h"

class UserManager {
public:
    UserManager(const std::string& dataDir = "data/");
    ~UserManager();

    bool registerUser(const std::string& username, const std::string& password);
    bool loginUser(const std::string& username, const std::string& password);
    void logoutUser();

    User* getCurrentUser() { return currentUser ? &(*currentUser) : nullptr; }
    bool isUserLoggedIn() const { return currentUser != nullptr; }

    bool saveUserData();
    bool loadUserData(const std::string& username);

    void addGoal(const FinancialGoal& goal);
    void updateGoal(const FinancialGoal& goal);
    void deleteGoal(const std::string& goalId);
    std::vector<FinancialGoal> getGoals() const;
    FinancialGoal* getGoal(const std::string& goalId);

    void setTheme(const std::string& theme);
    void setLanguage(const std::string& language);

private:
    std::map<std::string, User> users;
    std::map<std::string, std::vector<FinancialGoal>> userGoals;
    std::unique_ptr<User> currentUser;
    std::string dataDirectory;

    void loadAllUsers();
    void saveAllUsers();
    void loadUserGoals(const std::string& username);
    void saveUserGoals(const std::string& username);
};