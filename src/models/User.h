#pragma once
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct User {
    std::string username;
    std::string passwordHash;
    std::string preferredLanguage = "ru";
    std::string theme = "light";

    json toJson() const {
        return {
            {"username", username},
            {"passwordHash", passwordHash},
            {"preferredLanguage", preferredLanguage},
            {"theme", theme}
        };
    }

    static User fromJson(const json& j) {
        User user;
        user.username = j["username"];
        user.passwordHash = j["passwordHash"];
        user.preferredLanguage = j.value("preferredLanguage", "ru");
        user.theme = j.value("theme", "light");
        return user;
    }
};