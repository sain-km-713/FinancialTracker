#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QString>
#include "UserManager.h"

class AuthWindow : public QWidget {
    Q_OBJECT

public:
    explicit AuthWindow(UserManager& userManager, QWidget* parent = nullptr);
    ~AuthWindow();

signals:
    void loginSuccessful(const QString& username);

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onThemeChanged(const QString& theme);
    void onLanguageChanged(const QString& language);

private:
    void setupUI();
    void applyTheme(const QString& theme);
    void retranslateUI();

    UserManager& userManager;

    QLabel* titleLabel;
    QLabel* usernameLabel;
    QLineEdit* usernameEdit;
    QLabel* passwordLabel;
    QLineEdit* passwordEdit;
    QPushButton* loginButton;
    QPushButton* registerButton;
    QLabel* statusLabel;
    QComboBox* languageCombo;
    QComboBox* themeCombo;

    QString currentTheme;
    QString currentLanguage;
};