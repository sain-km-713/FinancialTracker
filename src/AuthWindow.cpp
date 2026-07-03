#include "AuthWindow.h"
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QFont>

AuthWindow::AuthWindow(UserManager& manager, QWidget* parent)
    : QWidget(parent), userManager(manager), currentTheme("light"), currentLanguage("ru") {
    setupUI();
    applyTheme(currentTheme);
}

AuthWindow::~AuthWindow() {}

void AuthWindow::setupUI() {
    setWindowTitle("Financial Tracker - Login");
    setFixedSize(500, 550);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    titleLabel = new QLabel("Financial Tracker", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(22);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    mainLayout->addWidget(titleLabel);

    mainLayout->addSpacing(10);

    QLabel* subtitleLabel = new QLabel("Manage your finances", this);
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("color: #7f8c8d; font-size: 12px;");
    subtitleLabel->setObjectName("subtitleLabel");
    mainLayout->addWidget(subtitleLabel);

    mainLayout->addSpacing(20);

    QHBoxLayout* settingsLayout = new QHBoxLayout();

    QLabel* langLabel = new QLabel("Language:", this);
    languageCombo = new QComboBox(this);
    languageCombo->addItem("Russian", "ru");
    languageCombo->addItem("English", "en");
    languageCombo->setCurrentIndex(0);

    QLabel* themeLabel = new QLabel("Theme:", this);
    themeCombo = new QComboBox(this);
    themeCombo->addItem("Light", "light");
    themeCombo->addItem("Dark", "dark");
    themeCombo->setCurrentIndex(0);

    settingsLayout->addWidget(langLabel);
    settingsLayout->addWidget(languageCombo);
    settingsLayout->addSpacing(20);
    settingsLayout->addWidget(themeLabel);
    settingsLayout->addWidget(themeCombo);
    settingsLayout->addStretch();

    mainLayout->addLayout(settingsLayout);
    mainLayout->addSpacing(30);

    usernameLabel = new QLabel("Username:", this);
    usernameEdit = new QLineEdit(this);
    usernameEdit->setPlaceholderText("Enter username");
    usernameEdit->setFixedHeight(35);

    passwordLabel = new QLabel("Password:", this);
    passwordEdit = new QLineEdit(this);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText("Enter password (min 4 characters)");
    passwordEdit->setFixedHeight(35);

    mainLayout->addWidget(usernameLabel);
    mainLayout->addWidget(usernameEdit);
    mainLayout->addSpacing(10);
    mainLayout->addWidget(passwordLabel);
    mainLayout->addWidget(passwordEdit);
    mainLayout->addSpacing(20);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    loginButton = new QPushButton("Login", this);
    loginButton->setFixedHeight(40);
    loginButton->setStyleSheet("font-weight: bold;");

    registerButton = new QPushButton("Register", this);
    registerButton->setFixedHeight(40);

    buttonLayout->addWidget(loginButton);
    buttonLayout->addWidget(registerButton);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addSpacing(10);

    statusLabel = new QLabel("Enter credentials to login", this);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("color: #7f8c8d; font-style: italic;");
    mainLayout->addWidget(statusLabel);
    mainLayout->addStretch();

    connect(loginButton, &QPushButton::clicked, this, &AuthWindow::onLoginClicked);
    connect(registerButton, &QPushButton::clicked, this, &AuthWindow::onRegisterClicked);

    connect(themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int index) {
            QString theme = themeCombo->itemData(index).toString();
            onThemeChanged(theme);
        });

    connect(languageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int index) {
            QString lang = languageCombo->itemData(index).toString();
            onLanguageChanged(lang);
        });
}

void AuthWindow::onLoginClicked() {
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        statusLabel->setText("Please fill all fields!");
        statusLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
        return;
    }

    if (userManager.loginUser(username.toStdString(), password.toStdString())) {
        statusLabel->setText("Login successful!");
        statusLabel->setStyleSheet("color: #27ae60; font-weight: bold;");
        emit loginSuccessful(username);
        this->close();
    }
    else {
        statusLabel->setText("Invalid username or password!");
        statusLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
    }
}

void AuthWindow::onRegisterClicked() {
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        statusLabel->setText("Please fill all fields!");
        statusLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
        return;
    }

    if (password.length() < 4) {
        statusLabel->setText("Password must be at least 4 characters!");
        statusLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
        return;
    }

    if (userManager.registerUser(username.toStdString(), password.toStdString())) {
        statusLabel->setText("Registration successful! Now login.");
        statusLabel->setStyleSheet("color: #27ae60; font-weight: bold;");
        passwordEdit->clear();
    }
    else {
        statusLabel->setText("User already exists!");
        statusLabel->setStyleSheet("color: #e74c3c; font-weight: bold;");
    }
}

void AuthWindow::onThemeChanged(const QString& theme) {
    currentTheme = theme;
    applyTheme(theme);
}

void AuthWindow::onLanguageChanged(const QString& language) {
    currentLanguage = language;
    retranslateUI();
}

void AuthWindow::applyTheme(const QString& theme) {
    QString stylePath = QCoreApplication::applicationDirPath() + "/resources/styles/" + theme + ".qss";
    QFile file(stylePath);
    if (file.open(QFile::ReadOnly | QFile::Text)) {
        QTextStream stream(&file);
        QString style = stream.readAll();
        qApp->setStyleSheet(style);
    }
    else {
        qApp->setStyleSheet("");
    }
}

void AuthWindow::retranslateUI() {
    if (currentLanguage == "ru") {
        setWindowTitle("Financial Tracker - Login");
        titleLabel->setText("Financial Tracker");

        QLabel* subtitleLabel = findChild<QLabel*>("subtitleLabel");
        if (subtitleLabel) subtitleLabel->setText("Manage your finances");

        usernameLabel->setText("Username:");
        usernameEdit->setPlaceholderText("Enter username");
        passwordLabel->setText("Password:");
        passwordEdit->setPlaceholderText("Enter password (min 4 characters)");
        loginButton->setText("Login");
        registerButton->setText("Register");
        statusLabel->setText("Enter credentials to login");

        languageCombo->setItemText(0, "Russian");
        themeCombo->setItemText(0, "Light");
        themeCombo->setItemText(1, "Dark");
    }
    else {
        setWindowTitle("Financial Tracker - Login");
        titleLabel->setText("Financial Tracker");

        QLabel* subtitleLabel = findChild<QLabel*>("subtitleLabel");
        if (subtitleLabel) subtitleLabel->setText("Manage your finances");

        usernameLabel->setText("Username:");
        usernameEdit->setPlaceholderText("Enter username");
        passwordLabel->setText("Password:");
        passwordEdit->setPlaceholderText("Enter password (min 4 characters)");
        loginButton->setText("Login");
        registerButton->setText("Register");
        statusLabel->setText("Enter credentials to login");

        languageCombo->setItemText(0, "Russian");
        themeCombo->setItemText(0, "Light");
        themeCombo->setItemText(1, "Dark");
    }
}