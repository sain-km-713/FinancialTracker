#include "MainWindow.h"
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QApplication>
#include <QInputDialog>
#include <QDebug>
#include <QDateTime>
#include <QUuid>
#include <QHeaderView>
#include <QCloseEvent>
#include <QFileDialog>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include <QProgressBar>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QMenu>
#include <limits>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>

MainWindow::MainWindow(UserManager& manager, const QString& username, QWidget* parent)
    : QMainWindow(parent), userManager(manager), currentUsername(username),
    currentTheme("light"), currentLanguage("ru") {
    setupUI();
    loadGoals();
    loadTransactions();
    updateStats();
    applyTheme(currentTheme);
    checkDeadlines();
}

MainWindow::~MainWindow() {}

void MainWindow::closeEvent(QCloseEvent* event) {
    userManager.saveUserData();
    event->accept();
}

void MainWindow::checkDeadlines() {
    auto goals = userManager.getGoals();
    auto now = std::chrono::system_clock::now();
    bool hasWarning = false;
    QString warnings;

    for (const auto& goal : goals) {
        auto diff = std::chrono::duration_cast<std::chrono::hours>(goal.deadline - now);
        int days = static_cast<int>(diff.count() / 24);

        if (days <= 30 && days > 0 && goal.getRemaining() > 0) {
            hasWarning = true;
            warnings += QString(" - %1: %2 days remaining!\n")
                .arg(QString::fromStdString(goal.name))
                .arg(days);
        }
    }

    if (hasWarning) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Внимание! Дедлайны приближаются!" : "Warning! Deadlines approaching!",
            warnings);
    }
}

void MainWindow::exportToCSV() {
    auto goals = userManager.getGoals();
    if (goals.empty()) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Нет данных для экспорта!" : "No data to export!");
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(this,
        currentLanguage == "ru" ? "Сохранить CSV файл" : "Save CSV file",
        QString(),
        "CSV Files (*.csv)");

    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Не удалось создать файл!" : "Could not create file!");
        return;
    }

    QString data;
    data.append(QChar(0xFEFF));
    data.append("Goal,Target Amount,Saved,Progress,Remaining,Deadline,Transactions Count\n");

    for (const auto& goal : goals) {
        auto time_t = std::chrono::system_clock::to_time_t(goal.deadline);
        QDateTime deadline = QDateTime::fromSecsSinceEpoch(time_t);

        data.append(QString("\"%1\",%2,%3,%4,%5,\"%6\",%7\n")
            .arg(QString::fromStdString(goal.name))
            .arg(QString::number(goal.targetAmount, 'f', 2))
            .arg(QString::number(goal.currentAmount, 'f', 2))
            .arg(QString::number(goal.getProgress(), 'f', 1))
            .arg(QString::number(goal.getRemaining(), 'f', 2))
            .arg(deadline.toString("dd.MM.yyyy"))
            .arg(goal.transactions.size()));
    }

    QTextStream out(&file);
    out << data;
    file.close();

    QMessageBox::information(this,
        currentLanguage == "ru" ? "Успех" : "Success",
        currentLanguage == "ru" ? "Данные успешно экспортированы!" : "Data exported successfully!");
}

void MainWindow::setupUI() {
    setWindowTitle("Financial Tracker");
    resize(1300, 750);

    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    QHBoxLayout* topBar = new QHBoxLayout();
    QLabel* userLabel = new QLabel(QString(" User: %1").arg(currentUsername), this);
    userLabel->setStyleSheet("font-weight: bold; font-size: 12px;");
    topBar->addWidget(userLabel);
    topBar->addStretch();

    QPushButton* logoutTopButton = new QPushButton(" Logout", this);
    logoutTopButton->setFixedWidth(100);
    connect(logoutTopButton, &QPushButton::clicked, this, &MainWindow::onLogout);
    topBar->addWidget(logoutTopButton);

    mainLayout->addLayout(topBar);

    tabWidget = new QTabWidget(this);
    tabWidget->setTabPosition(QTabWidget::North);
    setupTabs();
    mainLayout->addWidget(tabWidget);

    setCentralWidget(centralWidget);
    retranslateUI();
}

void MainWindow::setupTabs() {
    setupGoalsTab();
    setupTransactionsTab();
    setupStatsTab();
    setupChartsTab();
    setupCalculatorTab();
    setupSettingsTab();
}

void MainWindow::setupGoalsTab() {
    goalsTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(goalsTab);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    addGoalButton = new QPushButton(" Add Goal", goalsTab);
    deleteGoalButton = new QPushButton(" Delete Goal", goalsTab);
    QPushButton* refreshButton = new QPushButton(" Refresh", goalsTab);
    refreshButton->setObjectName("refreshButton");

    buttonLayout->addWidget(addGoalButton);
    buttonLayout->addWidget(deleteGoalButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(refreshButton);
    layout->addLayout(buttonLayout);

    goalsTable = new QTableWidget(goalsTab);
    goalsTable->setColumnCount(6);
    QStringList headers;
    headers << "Name" << "Target" << "Saved" << "Progress" << "Remaining" << "Deadline";
    goalsTable->setHorizontalHeaderLabels(headers);
    goalsTable->horizontalHeader()->setStretchLastSection(true);
    goalsTable->setAlternatingRowColors(true);
    goalsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(goalsTable);

    connect(addGoalButton, &QPushButton::clicked, this, &MainWindow::onAddGoal);
    connect(deleteGoalButton, &QPushButton::clicked, this, &MainWindow::onDeleteGoal);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::onRefresh);

    tabWidget->addTab(goalsTab, " Goals");
}

void MainWindow::setupTransactionsTab() {
    transactionsTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(transactionsTab);

    QGroupBox* addGroup = new QGroupBox("Add Transaction", transactionsTab);
    QGridLayout* formLayout = new QGridLayout(addGroup);

    QLabel* goalLabel = new QLabel("Goal:", addGroup);
    goalLabel->setObjectName("goalLabel");
    goalSelector = new QComboBox(addGroup);

    QLabel* dateLabel = new QLabel("Date:", addGroup);
    dateLabel->setObjectName("dateLabel");
    dateEdit = new QDateEdit(addGroup);
    dateEdit->setDate(QDate::currentDate());
    dateEdit->setCalendarPopup(true);
    dateEdit->setMaximumDate(QDate::currentDate());

    QLabel* amountLabel = new QLabel("Amount:", addGroup);
    amountLabel->setObjectName("amountLabel");
    amountEdit = new QLineEdit(addGroup);
    amountEdit->setPlaceholderText("0.00");

    QLabel* noteLabel = new QLabel("Note:", addGroup);
    noteLabel->setObjectName("noteLabel");
    noteEdit = new QLineEdit(addGroup);
    noteEdit->setPlaceholderText("Transaction description");

    addTransactionButton = new QPushButton(" Add Transaction", addGroup);
    addTransactionButton->setStyleSheet("font-weight: bold;");

    formLayout->addWidget(goalLabel, 0, 0);
    formLayout->addWidget(goalSelector, 0, 1);
    formLayout->addWidget(dateLabel, 1, 0);
    formLayout->addWidget(dateEdit, 1, 1);
    formLayout->addWidget(amountLabel, 2, 0);
    formLayout->addWidget(amountEdit, 2, 1);
    formLayout->addWidget(noteLabel, 3, 0);
    formLayout->addWidget(noteEdit, 3, 1);
    formLayout->addWidget(addTransactionButton, 4, 0, 1, 2);

    layout->addWidget(addGroup);

    transactionsTable = new QTableWidget(transactionsTab);
    transactionsTable->setColumnCount(4);
    QStringList transHeaders;
    transHeaders << "Date" << "Amount" << "Goal" << "Note";
    transactionsTable->setHorizontalHeaderLabels(transHeaders);
    transactionsTable->horizontalHeader()->setStretchLastSection(true);
    transactionsTable->setAlternatingRowColors(true);
    layout->addWidget(transactionsTable);

    connect(addTransactionButton, &QPushButton::clicked, this, &MainWindow::onAddTransaction);
    connect(goalSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
        this, &MainWindow::onGoalSelected);

    tabWidget->addTab(transactionsTab, " Transactions");
}

void MainWindow::setupStatsTab() {
    statsTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(statsTab);

    QGridLayout* infoLayout = new QGridLayout();

    goalsCountLabel = new QLabel("Goals: 0", statsTab);
    totalLabel = new QLabel("Total: 0 ", statsTab);
    progressLabel = new QLabel("Progress: 0%", statsTab);
    remainingLabel = new QLabel("Remaining: 0 ", statsTab);
    monthlyLabel = new QLabel("Monthly: 0 ", statsTab);

    QString labelStyle = "font-size: 14px; font-weight: bold; padding: 8px; background-color: #f8f9fa; border-radius: 5px;";
    goalsCountLabel->setStyleSheet(labelStyle);
    totalLabel->setStyleSheet(labelStyle);
    progressLabel->setStyleSheet(labelStyle);
    remainingLabel->setStyleSheet(labelStyle);
    monthlyLabel->setStyleSheet(labelStyle);

    infoLayout->addWidget(goalsCountLabel, 0, 0);
    infoLayout->addWidget(totalLabel, 0, 1);
    infoLayout->addWidget(progressLabel, 0, 2);
    infoLayout->addWidget(remainingLabel, 1, 0);
    infoLayout->addWidget(monthlyLabel, 1, 1);

    layout->addLayout(infoLayout);

    chartView = new QChartView(statsTab);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setMinimumHeight(250);
    layout->addWidget(chartView);

    QGroupBox* calendarGroup = new QGroupBox("Calendar", statsTab);
    calendarGroup->setObjectName("calendarGroup");
    QVBoxLayout* calendarLayout = new QVBoxLayout(calendarGroup);
    calendar = new QCalendarWidget(statsTab);
    calendarLayout->addWidget(calendar);
    layout->addWidget(calendarGroup);

    QHBoxLayout* statsButtonLayout = new QHBoxLayout();
    QPushButton* refreshStatsButton = new QPushButton(" Refresh Statistics", statsTab);
    refreshStatsButton->setObjectName("refreshStatsButton");
    connect(refreshStatsButton, &QPushButton::clicked, [this]() {
        updateStats();
        updateChart();
        updateCalculator();
        });
    statsButtonLayout->addWidget(refreshStatsButton);

    QPushButton* exportButton = new QPushButton(" Export CSV", statsTab);
    exportButton->setObjectName("exportButton");
    connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportToCSV);
    statsButtonLayout->addWidget(exportButton);

    layout->addLayout(statsButtonLayout);

    tabWidget->addTab(statsTab, " Statistics");
}

void MainWindow::setupChartsTab() {
    chartsTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(chartsTab);

    chartsSubTabs = new QTabWidget(chartsTab);

    QWidget* progressChartTab = new QWidget();
    QVBoxLayout* progressLayout = new QVBoxLayout(progressChartTab);

    QHBoxLayout* selectorLayout = new QHBoxLayout();
    QLabel* selectorLabel = new QLabel("Select goal:", progressChartTab);
    selectorLabel->setObjectName("selectorLabel");
    chartGoalSelector = new QComboBox(progressChartTab);
    selectorLayout->addWidget(selectorLabel);
    selectorLayout->addWidget(chartGoalSelector);
    selectorLayout->addStretch();
    progressLayout->addLayout(selectorLayout);

    chartProgressView = new QChartView(progressChartTab);
    chartProgressView->setRenderHint(QPainter::Antialiasing);
    chartProgressView->setMinimumHeight(300);
    progressLayout->addWidget(chartProgressView);

    QPushButton* updateProgressBtn = new QPushButton(" Update Chart", progressChartTab);
    updateProgressBtn->setObjectName("updateProgressBtn");
    connect(updateProgressBtn, &QPushButton::clicked, [this]() {
        updateProgressChart();
        });
    progressLayout->addWidget(updateProgressBtn);

    chartsSubTabs->addTab(progressChartTab, " Progress by Date");

    QWidget* allGoalsChartTab = new QWidget();
    QVBoxLayout* allGoalsLayout = new QVBoxLayout(allGoalsChartTab);

    chartAllGoalsView = new QChartView(allGoalsChartTab);
    chartAllGoalsView->setRenderHint(QPainter::Antialiasing);
    chartAllGoalsView->setMinimumHeight(350);
    allGoalsLayout->addWidget(chartAllGoalsView);

    QPushButton* updateAllBtn = new QPushButton(" Update Chart", allGoalsChartTab);
    updateAllBtn->setObjectName("updateAllBtn");
    connect(updateAllBtn, &QPushButton::clicked, [this]() {
        updateAllGoalsChart();
        });
    allGoalsLayout->addWidget(updateAllBtn);

    chartsSubTabs->addTab(allGoalsChartTab, " All Goals");

    layout->addWidget(chartsSubTabs);

    connect(chartGoalSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int) {
            updateProgressChart();
        });

    tabWidget->addTab(chartsTab, " Charts");
}

void MainWindow::setupCalculatorTab() {
    calculatorTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(calculatorTab);

    QLabel* titleLabel = new QLabel(" Goal Calculator", calculatorTab);
    titleLabel->setObjectName("calcTitle");
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold;");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    layout->addSpacing(10);

    QHBoxLayout* selectorLayout = new QHBoxLayout();
    QLabel* selectorLabel = new QLabel("Select goal:", calculatorTab);
    selectorLabel->setObjectName("calcSelectorLabel");
    calcGoalSelector = new QComboBox(calculatorTab);
    selectorLayout->addWidget(selectorLabel);
    selectorLayout->addWidget(calcGoalSelector);
    selectorLayout->addStretch();
    layout->addLayout(selectorLayout);

    layout->addSpacing(15);

    QGroupBox* infoGroup = new QGroupBox("Goal Information", calculatorTab);
    infoGroup->setObjectName("calcInfoGroup");
    QGridLayout* infoLayout = new QGridLayout(infoGroup);

    calcGoalNameLabel = new QLabel("Goal: not selected", calculatorTab);
    calcGoalNameLabel->setStyleSheet("font-weight: bold; font-size: 12px;");
    infoLayout->addWidget(calcGoalNameLabel, 0, 0, 1, 2);

    calcProgressBar = new QProgressBar(calculatorTab);
    calcProgressBar->setRange(0, 100);
    calcProgressBar->setValue(0);
    calcProgressBar->setTextVisible(true);
    calcProgressBar->setFormat("%p%");
    infoLayout->addWidget(calcProgressBar, 1, 0, 1, 2);

    calcTotalLabel = new QLabel("Total: 0", calculatorTab);
    calcRemainingLabel = new QLabel("Remaining: 0", calculatorTab);
    calcAvgLabel = new QLabel("Average: 0", calculatorTab);
    calcMinLabel = new QLabel("Minimum: 0", calculatorTab);
    calcMaxLabel = new QLabel("Maximum: 0", calculatorTab);
    calcMonthlyLabel = new QLabel("Monthly needed: 0", calculatorTab);

    QString labelStyle = "font-size: 12px; padding: 5px; background-color: #f8f9fa; border-radius: 3px;";
    calcTotalLabel->setStyleSheet(labelStyle);
    calcRemainingLabel->setStyleSheet(labelStyle);
    calcAvgLabel->setStyleSheet(labelStyle);
    calcMinLabel->setStyleSheet(labelStyle);
    calcMaxLabel->setStyleSheet(labelStyle);
    calcMonthlyLabel->setStyleSheet(labelStyle);

    infoLayout->addWidget(calcTotalLabel, 2, 0);
    infoLayout->addWidget(calcRemainingLabel, 2, 1);
    infoLayout->addWidget(calcAvgLabel, 3, 0);
    infoLayout->addWidget(calcMonthlyLabel, 3, 1);
    infoLayout->addWidget(calcMinLabel, 4, 0);
    infoLayout->addWidget(calcMaxLabel, 4, 1);

    calcMonthlyAdviceLabel = new QLabel("", calculatorTab);
    calcMonthlyAdviceLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 5px; background-color: #e8f5e9; border-radius: 5px; color: #2e7d32;");
    calcMonthlyAdviceLabel->setWordWrap(true);
    infoLayout->addWidget(calcMonthlyAdviceLabel, 5, 0, 1, 2);

    calcEfficiencyLabel = new QLabel("", calculatorTab);
    calcEfficiencyLabel->setStyleSheet("font-size: 12px; padding: 5px; background-color: #e3f2fd; border-radius: 5px;");
    infoLayout->addWidget(calcEfficiencyLabel, 6, 0, 1, 2);

    layout->addWidget(infoGroup);

    layout->addSpacing(10);

    QGroupBox* statsGroup = new QGroupBox("Transaction Statistics", calculatorTab);
    statsGroup->setObjectName("calcStatsGroup");
    QVBoxLayout* statsLayout = new QVBoxLayout(statsGroup);

    QLabel* statsInfoLabel = new QLabel("Statistics for all transactions of the selected goal:", calculatorTab);
    statsInfoLabel->setWordWrap(true);
    statsLayout->addWidget(statsInfoLabel);

    QGridLayout* statsGrid = new QGridLayout();
    QLabel* countLabel = new QLabel("Number of transactions:", calculatorTab);
    calcCountValue = new QLabel("0", calculatorTab);
    calcCountValue->setStyleSheet("font-weight: bold;");
    statsGrid->addWidget(countLabel, 0, 0);
    statsGrid->addWidget(calcCountValue, 0, 1);

    QLabel* totalLabel2 = new QLabel("Total added:", calculatorTab);
    calcTotalValue = new QLabel("0", calculatorTab);
    calcTotalValue->setStyleSheet("font-weight: bold; color: #27ae60;");
    statsGrid->addWidget(totalLabel2, 1, 0);
    statsGrid->addWidget(calcTotalValue, 1, 1);

    statsLayout->addLayout(statsGrid);
    layout->addWidget(statsGroup);

    calcUpdateButton = new QPushButton(" Update Calculator", calculatorTab);
    calcUpdateButton->setStyleSheet("font-weight: bold;");
    connect(calcUpdateButton, &QPushButton::clicked, [this]() {
        updateCalculator();
        });
    layout->addWidget(calcUpdateButton);

    layout->addStretch();

    connect(calcGoalSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int) {
            updateCalculator();
        });

    tabWidget->addTab(calculatorTab, " Calculator");
}

void MainWindow::setupSettingsTab() {
    settingsTab = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(settingsTab);

    QGroupBox* appearanceGroup = new QGroupBox("Appearance", settingsTab);
    appearanceGroup->setObjectName("appearanceGroup");
    QGridLayout* gridLayout = new QGridLayout(appearanceGroup);

    QLabel* langLabel = new QLabel("Language:", appearanceGroup);
    languageCombo = new QComboBox(appearanceGroup);
    languageCombo->addItem("Russian", "ru");
    languageCombo->addItem("English", "en");

    QLabel* themeLabel = new QLabel("Theme:", appearanceGroup);
    themeCombo = new QComboBox(appearanceGroup);
    themeCombo->addItem("Light", "light");
    themeCombo->addItem("Dark", "dark");

    gridLayout->addWidget(langLabel, 0, 0);
    gridLayout->addWidget(languageCombo, 0, 1);
    gridLayout->addWidget(themeLabel, 1, 0);
    gridLayout->addWidget(themeCombo, 1, 1);
    layout->addWidget(appearanceGroup);

    layout->addSpacing(20);

    QGroupBox* userGroup = new QGroupBox("User", settingsTab);
    userGroup->setObjectName("userGroup");
    QVBoxLayout* userLayout = new QVBoxLayout(userGroup);
    QLabel* userInfoLabel = new QLabel(QString("Username: %1").arg(currentUsername), userGroup);
    userInfoLabel->setStyleSheet("font-size: 12px;");
    userLayout->addWidget(userInfoLabel);
    layout->addWidget(userGroup);

    layout->addSpacing(20);

    logoutButton = new QPushButton(" Logout", settingsTab);
    logoutButton->setStyleSheet("background-color: #e74c3c; color: white; font-weight: bold; font-size: 14px;");
    logoutButton->setFixedHeight(45);
    layout->addWidget(logoutButton);
    layout->addStretch();

    connect(languageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int index) {
            QString lang = languageCombo->itemData(index).toString();
            onLanguageChanged(lang);
        });
    connect(themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [this](int index) {
            QString theme = themeCombo->itemData(index).toString();
            onThemeChanged(theme);
        });
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::onLogout);

    tabWidget->addTab(settingsTab, " Settings");
}

void MainWindow::loadGoals() {
    auto goals = userManager.getGoals();
    goalsTable->setRowCount(0);

    for (const auto& goal : goals) {
        int row = goalsTable->rowCount();
        goalsTable->insertRow(row);

        goalsTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(goal.name)));
        goalsTable->setItem(row, 1, new QTableWidgetItem(QString::number(goal.targetAmount, 'f', 2) + " " + QString::fromStdString(goal.currency)));
        goalsTable->setItem(row, 2, new QTableWidgetItem(QString::number(goal.currentAmount, 'f', 2) + " " + QString::fromStdString(goal.currency)));

        double progress = goal.getProgress();
        QTableWidgetItem* progressItem = new QTableWidgetItem(QString::number(progress, 'f', 1) + "%");
        if (progress >= 100) {
            progressItem->setBackground(Qt::green);
            progressItem->setForeground(Qt::white);
        }
        else if (progress >= 50) {
            progressItem->setBackground(Qt::yellow);
        }
        else if (progress >= 25) {
            progressItem->setBackground(QColor(255, 165, 0));
            progressItem->setForeground(Qt::white);
        }
        goalsTable->setItem(row, 3, progressItem);

        goalsTable->setItem(row, 4, new QTableWidgetItem(QString::number(goal.getRemaining(), 'f', 2) + " " + QString::fromStdString(goal.currency)));

        auto time_t = std::chrono::system_clock::to_time_t(goal.deadline);
        QDateTime deadline = QDateTime::fromSecsSinceEpoch(time_t);
        goalsTable->setItem(row, 5, new QTableWidgetItem(deadline.toString("dd.MM.yyyy")));
    }

    updateGoalSelector();
    updateProgressChartSilent();
    updateAllGoalsChartSilent();
    updateCalculator();
}

void MainWindow::loadTransactions() {
    auto goals = userManager.getGoals();
    transactionsTable->setRowCount(0);

    for (const auto& goal : goals) {
        for (const auto& transaction : goal.transactions) {
            int row = transactionsTable->rowCount();
            transactionsTable->insertRow(row);

            auto time_t = std::chrono::system_clock::to_time_t(transaction.date);
            QDateTime date = QDateTime::fromSecsSinceEpoch(time_t);
            transactionsTable->setItem(row, 0, new QTableWidgetItem(date.toString("dd.MM.yyyy")));
            transactionsTable->setItem(row, 1, new QTableWidgetItem(QString::number(transaction.amount, 'f', 2) + " " + QString::fromStdString(goal.currency)));
            transactionsTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(goal.name)));
            transactionsTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(transaction.note)));
        }
    }
}

void MainWindow::updateStats() {
    auto goals = userManager.getGoals();

    double total = 0;
    double totalTarget = 0;
    double totalProgress = 0;

    for (const auto& goal : goals) {
        total += goal.currentAmount;
        totalTarget += goal.targetAmount;
        totalProgress += goal.getProgress();
    }

    int goalCount = goals.size();
    double averageProgress = goalCount > 0 ? totalProgress / goalCount : 0;
    double remaining = totalTarget - total;

    auto now = std::chrono::system_clock::now();
    double monthlyRequired = 0;

    if (remaining > 0 && goalCount > 0) {
        FinancialGoal nearestGoal;
        bool found = false;

        for (const auto& goal : goals) {
            if (goal.deadline > now && goal.getRemaining() > 0) {
                if (!found || goal.deadline < nearestGoal.deadline) {
                    nearestGoal = goal;
                    found = true;
                }
            }
        }

        if (found) {
            auto diff = std::chrono::duration_cast<std::chrono::hours>(nearestGoal.deadline - now);
            int days = diff.count() / 24;
            int months = days / 30;
            if (months > 0) {
                monthlyRequired = nearestGoal.getRemaining() / months;
            }
            else {
                monthlyRequired = nearestGoal.getRemaining();
            }
        }
    }

    goalsCountLabel->setText(QString("Goals: %1").arg(goalCount));
    totalLabel->setText(QString("Total: %1 ").arg(total, 0, 'f', 2));
    progressLabel->setText(QString("Progress: %1%").arg(averageProgress, 0, 'f', 1));
    remainingLabel->setText(QString("Remaining: %1 ").arg(remaining, 0, 'f', 2));
    monthlyLabel->setText(QString("Monthly: %1 ").arg(monthlyRequired, 0, 'f', 2));

    QTextCharFormat highlightFormat;
    highlightFormat.setBackground(Qt::green);
    highlightFormat.setForeground(Qt::white);
    calendar->setDateTextFormat(QDate(), QTextCharFormat());

    for (const auto& goal : goals) {
        for (const auto& transaction : goal.transactions) {
            auto time_t = std::chrono::system_clock::to_time_t(transaction.date);
            QDateTime date = QDateTime::fromSecsSinceEpoch(time_t);
            calendar->setDateTextFormat(date.date(), highlightFormat);
        }
    }

    updateChart();
}

void MainWindow::updateChart() {
    auto goals = userManager.getGoals();

    if (goals.empty()) {
        QChart* emptyChart = new QChart();
        emptyChart->setTitle(currentLanguage == "ru" ? "Нет данных" : "No data");
        chartView->setChart(emptyChart);
        return;
    }

    QBarSeries* series = new QBarSeries();

    for (const auto& goal : goals) {
        QBarSet* set = new QBarSet(QString::fromStdString(goal.name));
        *set << goal.currentAmount << goal.targetAmount;
        series->append(set);
    }

    QChart* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(currentLanguage == "ru" ? "Прогресс vs Цель" : "Progress vs Target");
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    QCategoryAxis* axisX = new QCategoryAxis();
    axisX->append(currentLanguage == "ru" ? "Накоплено" : "Saved", 0);
    axisX->append(currentLanguage == "ru" ? "Цель" : "Target", 1);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setLabelFormat("%.0f");
    axisY->setTitleText(currentLanguage == "ru" ? "Сумма" : "Amount");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chartView->setChart(chart);
}

void MainWindow::updateGoalSelector() {
    goalSelector->blockSignals(true);
    chartGoalSelector->blockSignals(true);
    calcGoalSelector->blockSignals(true);

    goalSelector->clear();
    chartGoalSelector->clear();
    calcGoalSelector->clear();

    auto goals = userManager.getGoals();
    for (const auto& goal : goals) {
        QString name = QString::fromStdString(goal.name);
        QString id = QString::fromStdString(goal.id);
        goalSelector->addItem(name, id);
        chartGoalSelector->addItem(name, id);
        calcGoalSelector->addItem(name, id);
    }

    goalSelector->blockSignals(false);
    chartGoalSelector->blockSignals(false);
    calcGoalSelector->blockSignals(false);
}

void MainWindow::updateProgressChartSilent() {
    auto goals = userManager.getGoals();

    if (goals.empty()) {
        QChart* emptyChart = new QChart();
        emptyChart->setTitle(currentLanguage == "ru" ? "Нет данных для отображения" : "No data to display");
        chartProgressView->setChart(emptyChart);
        return;
    }

    QString goalId = chartGoalSelector->currentData().toString();
    FinancialGoal* selectedGoal = userManager.getGoal(goalId.toStdString());

    if (!selectedGoal || selectedGoal->transactions.empty()) {
        QChart* emptyChart = new QChart();
        emptyChart->setTitle(currentLanguage == "ru" ? "Нет транзакций для этой цели" : "No transactions for this goal");
        chartProgressView->setChart(emptyChart);
        return;
    }

    auto transactions = selectedGoal->transactions;
    std::sort(transactions.begin(), transactions.end(),
        [](const Transaction& a, const Transaction& b) {
            return a.date < b.date;
        });

    QLineSeries* series = new QLineSeries();
    series->setName(QString::fromStdString(selectedGoal->name));

    double cumulative = 0;
    for (const auto& trans : transactions) {
        cumulative += trans.amount;
        auto time_t = std::chrono::system_clock::to_time_t(trans.date);
        QDateTime date = QDateTime::fromSecsSinceEpoch(time_t);
        qint64 timestamp = date.toMSecsSinceEpoch();
        series->append(timestamp, cumulative);
    }

    QChart* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Прогресс" : "Progress")
        .arg(QString::fromStdString(selectedGoal->name)));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    QDateTimeAxis* axisX = new QDateTimeAxis();
    axisX->setFormat("dd.MM.yyyy");
    axisX->setTitleText(currentLanguage == "ru" ? "Дата" : "Date");
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setLabelFormat("%.0f");
    axisY->setTitleText(currentLanguage == "ru" ? "Сумма" : "Amount");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chartProgressView->setChart(chart);
}

void MainWindow::updateAllGoalsChartSilent() {
    auto goals = userManager.getGoals();

    if (goals.empty()) {
        QChart* emptyChart = new QChart();
        emptyChart->setTitle(currentLanguage == "ru" ? "Нет данных для отображения" : "No data to display");
        chartAllGoalsView->setChart(emptyChart);
        return;
    }

    QBarSeries* series = new QBarSeries();

    for (const auto& goal : goals) {
        QBarSet* set = new QBarSet(QString::fromStdString(goal.name));
        *set << goal.currentAmount << goal.targetAmount;
        series->append(set);
    }

    QChart* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(currentLanguage == "ru" ? "Сравнение всех целей" : "Comparison of all goals");
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);

    QCategoryAxis* axisX = new QCategoryAxis();
    axisX->append(currentLanguage == "ru" ? "Накоплено" : "Saved", 0);
    axisX->append(currentLanguage == "ru" ? "Цель" : "Target", 1);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis* axisY = new QValueAxis();
    axisY->setLabelFormat("%.0f");
    axisY->setTitleText(currentLanguage == "ru" ? "Сумма" : "Amount");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chartAllGoalsView->setChart(chart);
}

void MainWindow::updateProgressChart() {
    updateProgressChartSilent();
}

void MainWindow::updateAllGoalsChart() {
    updateAllGoalsChartSilent();
}

void MainWindow::updateCalculator() {
    if (calcGoalSelector->count() == 0) {
        calcGoalNameLabel->setText(currentLanguage == "ru" ? "Цель: не выбрана" : "Goal: not selected");
        calcProgressBar->setValue(0);
        calcTotalLabel->setText(currentLanguage == "ru" ? "Общая сумма: 0" : "Total: 0");
        calcRemainingLabel->setText(currentLanguage == "ru" ? "Осталось: 0" : "Remaining: 0");
        calcAvgLabel->setText(currentLanguage == "ru" ? "Среднее пополнение: 0" : "Average: 0");
        calcMinLabel->setText(currentLanguage == "ru" ? "Минимальное: 0" : "Minimum: 0");
        calcMaxLabel->setText(currentLanguage == "ru" ? "Максимальное: 0" : "Maximum: 0");
        calcMonthlyLabel->setText(currentLanguage == "ru" ? "Нужно в месяц: 0" : "Monthly needed: 0");
        calcCountValue->setText("0");
        calcTotalValue->setText("0");
        calcMonthlyAdviceLabel->setText("");
        calcEfficiencyLabel->setText("");
        return;
    }

    QString goalId = calcGoalSelector->currentData().toString();
    FinancialGoal* goal = userManager.getGoal(goalId.toStdString());

    if (!goal) {
        return;
    }

    calcGoalNameLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Цель" : "Goal")
        .arg(QString::fromStdString(goal->name)));

    double progress = goal->getProgress();
    calcProgressBar->setValue(static_cast<int>(progress));
    calcProgressBar->setFormat(QString("%1%").arg(progress, 0, 'f', 1));

    calcTotalLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Общая сумма" : "Total")
        .arg(QString::number(goal->currentAmount, 'f', 2)));
    calcRemainingLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Осталось" : "Remaining")
        .arg(QString::number(goal->getRemaining(), 'f', 2)));

    if (goal->transactions.empty()) {
        calcAvgLabel->setText(currentLanguage == "ru" ? "Среднее пополнение: 0" : "Average: 0");
        calcMinLabel->setText(currentLanguage == "ru" ? "Минимальное: 0" : "Minimum: 0");
        calcMaxLabel->setText(currentLanguage == "ru" ? "Максимальное: 0" : "Maximum: 0");
        calcMonthlyLabel->setText(currentLanguage == "ru" ? "Нужно в месяц: 0" : "Monthly needed: 0");
        calcCountValue->setText("0");
        calcTotalValue->setText("0");
        calcMonthlyAdviceLabel->setText("");
        calcEfficiencyLabel->setText("");
        return;
    }

    double sum = 0;
    double min = std::numeric_limits<double>::max();
    double max = std::numeric_limits<double>::min();
    int transactionCount = goal->transactions.size();

    for (const auto& trans : goal->transactions) {
        sum += trans.amount;
        if (trans.amount < min) min = trans.amount;
        if (trans.amount > max) max = trans.amount;
    }

    double avg = sum / transactionCount;

    auto now = std::chrono::system_clock::now();
    double monthly = 0;
    int monthsLeft = 0;

    if (goal->deadline > now && goal->getRemaining() > 0) {
        auto diff = std::chrono::duration_cast<std::chrono::hours>(goal->deadline - now);
        int days = diff.count() / 24;
        monthsLeft = days / 30;
        if (monthsLeft > 0) {
            monthly = goal->getRemaining() / monthsLeft;
        }
        else {
            monthly = goal->getRemaining();
            monthsLeft = 1;
        }
    }

    // Совет: сколько нужно откладывать в месяц с учётом уже вложенных средств
    QString advice;
    if (goal->getRemaining() > 0 && monthsLeft > 0) {
        double recommendedMonthly = goal->getRemaining() / monthsLeft;

        if (transactionCount > 0 && avg > 0) {
            if (avg >= recommendedMonthly) {
                advice = QString("%1 ✅ %2 %3")
                    .arg(currentLanguage == "ru" ? "Отлично! Ваш средний взнос" : "Great! Your average contribution")
                    .arg(QString::number(avg, 'f', 2))
                    .arg(currentLanguage == "ru" ? "покрывает необходимый минимум" : "covers the required minimum");
            }
            else {
                double deficit = recommendedMonthly - avg;
                advice = QString("%1 %2 %3 %4 %5")
                    .arg(currentLanguage == "ru" ? "Рекомендуется увеличить взнос на" : "Recommended to increase contribution by")
                    .arg(QString::number(deficit, 'f', 2))
                    .arg(currentLanguage == "ru" ? "в месяц. Нужно:" : "per month. Need:")
                    .arg(QString::number(recommendedMonthly, 'f', 2))
                    .arg(currentLanguage == "ru" ? "в месяц" : "per month");
            }
        }
        else {
            advice = QString("%1 %2 %3")
                .arg(currentLanguage == "ru" ? "Рекомендуемый ежемесячный взнос:" : "Recommended monthly contribution:")
                .arg(QString::number(recommendedMonthly, 'f', 2))
                .arg(currentLanguage == "ru" ? "в месяц" : "per month");
        }
    }
    else if (goal->getRemaining() <= 0) {
        advice = currentLanguage == "ru" ? "🎉 Цель достигнута! Поздравляем!" : "🎉 Goal achieved! Congratulations!";
    }
    else {
        advice = currentLanguage == "ru" ? "⏰ Дедлайн прошёл! Увеличьте взносы!" : "⏰ Deadline passed! Increase contributions!";
    }
    calcMonthlyAdviceLabel->setText(advice);

    // Эффективность
    double efficiency = 0;
    QString efficiencyText;
    if (goal->targetAmount > 0) {
        efficiency = (goal->currentAmount / goal->targetAmount) * 100;

        if (efficiency >= 100) {
            efficiencyText = QString("%1 🌟 %2")
                .arg(currentLanguage == "ru" ? "Эффективность" : "Efficiency")
                .arg(currentLanguage == "ru" ? "Цель достигнута!" : "Goal achieved!");
        }
        else if (efficiency >= 75) {
            efficiencyText = QString("%1: %2% 📈 %3")
                .arg(currentLanguage == "ru" ? "Эффективность" : "Efficiency")
                .arg(QString::number(efficiency, 'f', 1))
                .arg(currentLanguage == "ru" ? "Отлично! Почти у цели!" : "Great! Almost there!");
        }
        else if (efficiency >= 50) {
            efficiencyText = QString("%1: %2% 📊 %3")
                .arg(currentLanguage == "ru" ? "Эффективность" : "Efficiency")
                .arg(QString::number(efficiency, 'f', 1))
                .arg(currentLanguage == "ru" ? "Хороший прогресс! Продолжайте!" : "Good progress! Keep going!");
        }
        else if (efficiency >= 25) {
            efficiencyText = QString("%1: %2% 🚀 %3")
                .arg(currentLanguage == "ru" ? "Эффективность" : "Efficiency")
                .arg(QString::number(efficiency, 'f', 1))
                .arg(currentLanguage == "ru" ? "Начало положено! Двигайтесь дальше!" : "Good start! Keep moving forward!");
        }
        else {
            efficiencyText = QString("%1: %2% 💪 %3")
                .arg(currentLanguage == "ru" ? "Эффективность" : "Efficiency")
                .arg(QString::number(efficiency, 'f', 1))
                .arg(currentLanguage == "ru" ? "Только начали! Вперёд!" : "Just started! Go ahead!");
        }
    }
    calcEfficiencyLabel->setText(efficiencyText);

    calcAvgLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Среднее пополнение" : "Average")
        .arg(QString::number(avg, 'f', 2)));
    calcMinLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Минимальное" : "Minimum")
        .arg(QString::number(min, 'f', 2)));
    calcMaxLabel->setText(QString("%1: %2")
        .arg(currentLanguage == "ru" ? "Максимальное" : "Maximum")
        .arg(QString::number(max, 'f', 2)));
    calcMonthlyLabel->setText(QString("%1: %2 %3")
        .arg(currentLanguage == "ru" ? "Нужно в месяц" : "Monthly needed")
        .arg(QString::number(monthly, 'f', 2))
        .arg(monthsLeft > 0 ? QString("(%1 %2)").arg(monthsLeft).arg(currentLanguage == "ru" ? "мес." : "months") : ""));
    calcCountValue->setText(QString::number(transactionCount));
    calcTotalValue->setText(QString::number(sum, 'f', 2));
}

void MainWindow::onGoalSelected(int index) {
    Q_UNUSED(index);
}

void MainWindow::onAddGoal() {
    bool ok;
    QString name = QInputDialog::getText(this,
        currentLanguage == "ru" ? "Новая цель" : "New Goal",
        currentLanguage == "ru" ? "Название цели:" : "Goal name:",
        QLineEdit::Normal, "", &ok);
    if (!ok || name.isEmpty()) return;

    double target = QInputDialog::getDouble(this,
        currentLanguage == "ru" ? "Новая цель" : "New Goal",
        currentLanguage == "ru" ? "Целевая сумма:" : "Target amount:",
        1000, 0.01, 10000000, 2, &ok);
    if (!ok) return;

    bool ok2;
    int months = QInputDialog::getInt(this,
        currentLanguage == "ru" ? "Дедлайн" : "Deadline",
        currentLanguage == "ru" ? "Через сколько месяцев достичь цели?" : "Months to reach goal?",
        6, 1, 120, 1, &ok2);
    if (!ok2) return;

    FinancialGoal goal;
    goal.id = QUuid::createUuid().toString().toStdString();
    goal.name = name.toStdString();
    goal.targetAmount = target;
    goal.currentAmount = 0;
    goal.deadline = std::chrono::system_clock::now() + std::chrono::hours(24 * 30 * months);
    goal.currency = "₽";

    userManager.addGoal(goal);
    loadGoals();
    loadTransactions();
    updateStats();

    QMessageBox::information(this,
        currentLanguage == "ru" ? "Успех" : "Success",
        currentLanguage == "ru" ? "Цель успешно создана!" : "Goal created successfully!");
}

void MainWindow::onAddTransaction() {
    if (goalSelector->count() == 0) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Сначала создайте цель!" : "Create a goal first!");
        return;
    }

    double amount = amountEdit->text().toDouble();
    if (amount <= 0) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Введите корректную сумму!" : "Enter a valid amount!");
        return;
    }

    QDate selectedDate = dateEdit->date();
    QDate today = QDate::currentDate();

    if (selectedDate > today) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Нельзя выбрать дату позже сегодняшней!" : "Cannot select a date later than today!");
        return;
    }

    QDate minDate(2000, 1, 1);
    if (selectedDate < minDate) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Дата не может быть раньше 2000 года!" : "Date cannot be earlier than 2000!");
        return;
    }

    QString goalId = goalSelector->currentData().toString();
    FinancialGoal* goal = userManager.getGoal(goalId.toStdString());

    if (goal) {
        double remaining = goal->getRemaining();
        if (amount > remaining) {
            QMessageBox::warning(this,
                currentLanguage == "ru" ? "Ошибка" : "Error",
                currentLanguage == "ru" ? QString("Сумма превышает оставшуюся цель! Осталось: %1").arg(remaining, 0, 'f', 2) :
                QString("Amount exceeds the remaining goal! Remaining: %1").arg(remaining, 0, 'f', 2));
            return;
        }

        Transaction transaction;
        transaction.amount = amount;

        QDateTime dateTime(selectedDate, QTime(0, 0, 0));
        transaction.date = std::chrono::system_clock::from_time_t(dateTime.toSecsSinceEpoch());
        transaction.note = noteEdit->text().toStdString();

        goal->transactions.push_back(transaction);
        goal->currentAmount += amount;

        userManager.updateGoal(*goal);

        amountEdit->clear();
        noteEdit->clear();
        dateEdit->setDate(QDate::currentDate());
        loadGoals();
        loadTransactions();
        updateStats();

        QMessageBox::information(this,
            currentLanguage == "ru" ? "Успех" : "Success",
            currentLanguage == "ru" ? "Пополнение добавлено!" : "Transaction added!");
    }
}

void MainWindow::onDeleteGoal() {
    int currentRow = goalsTable->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this,
            currentLanguage == "ru" ? "Ошибка" : "Error",
            currentLanguage == "ru" ? "Выберите цель для удаления!" : "Select a goal to delete!");
        return;
    }

    if (QMessageBox::question(this,
        currentLanguage == "ru" ? "Подтверждение" : "Confirm",
        currentLanguage == "ru" ? "Удалить выбранную цель?" : "Delete selected goal?",
        QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        auto goals = userManager.getGoals();
        if (currentRow < static_cast<int>(goals.size())) {
            userManager.deleteGoal(goals[currentRow].id);
            loadGoals();
            loadTransactions();
            updateStats();
        }
    }
}

void MainWindow::onRefresh() {
    loadGoals();
    loadTransactions();
    updateStats();
}

void MainWindow::onThemeChanged(const QString& theme) {
    currentTheme = theme;
    applyTheme(theme);
    userManager.setTheme(theme.toStdString());
}

void MainWindow::onLanguageChanged(const QString& language) {
    currentLanguage = language;
    retranslateUI();
    userManager.setLanguage(language.toStdString());
}

void MainWindow::onLogout() {
    if (QMessageBox::question(this,
        currentLanguage == "ru" ? "Выход" : "Logout",
        currentLanguage == "ru" ? "Вы уверены, что хотите выйти?" : "Are you sure you want to logout?",
        QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        userManager.logoutUser();
        this->close();
    }
}

void MainWindow::applyTheme(const QString& theme) {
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

void MainWindow::retranslateUI() {
    if (currentLanguage == "ru") {
        setWindowTitle("Финансовый трекер");

        tabWidget->setTabText(0, "🎯 Цели");
        tabWidget->setTabText(1, "💰 Транзакции");
        tabWidget->setTabText(2, "📊 Статистика");
        tabWidget->setTabText(3, "📊 Графики");
        tabWidget->setTabText(4, "🧮 Калькулятор");
        tabWidget->setTabText(5, "⚙️ Настройки");

        addGoalButton->setText("➕ Добавить цель");
        deleteGoalButton->setText("🗑 Удалить цель");

        QPushButton* refreshBtn = goalsTab->findChild<QPushButton*>("refreshButton");
        if (refreshBtn) refreshBtn->setText("🔄 Обновить");

        QStringList goalsHeaders;
        goalsHeaders << "Название" << "Цель" << "Накоплено" << "Прогресс" << "Осталось" << "Дедлайн";
        goalsTable->setHorizontalHeaderLabels(goalsHeaders);

        QGroupBox* addGroup = transactionsTab->findChild<QGroupBox*>();
        if (addGroup) addGroup->setTitle("Добавить пополнение");

        QLabel* goalLabel = transactionsTab->findChild<QLabel*>("goalLabel");
        if (goalLabel) goalLabel->setText("Цель:");
        QLabel* dateLabel = transactionsTab->findChild<QLabel*>("dateLabel");
        if (dateLabel) dateLabel->setText("Дата:");
        QLabel* amountLabel = transactionsTab->findChild<QLabel*>("amountLabel");
        if (amountLabel) amountLabel->setText("Сумма:");
        QLabel* noteLabel = transactionsTab->findChild<QLabel*>("noteLabel");
        if (noteLabel) noteLabel->setText("Заметка:");

        if (addTransactionButton) addTransactionButton->setText("➕ Добавить пополнение");

        QStringList transHeaders;
        transHeaders << "Дата" << "Сумма" << "Цель" << "Заметка";
        transactionsTable->setHorizontalHeaderLabels(transHeaders);

        QGroupBox* calendarGroup = statsTab->findChild<QGroupBox*>("calendarGroup");
        if (calendarGroup) calendarGroup->setTitle("Календарь пополнений");

        QPushButton* refreshStatsBtn = statsTab->findChild<QPushButton*>("refreshStatsButton");
        if (refreshStatsBtn) refreshStatsBtn->setText("🔄 Обновить статистику");

        QPushButton* exportBtn = statsTab->findChild<QPushButton*>("exportButton");
        if (exportBtn) exportBtn->setText("📤 Экспорт CSV");

        if (chartsSubTabs) {
            chartsSubTabs->setTabText(0, "📈 Прогресс по датам");
            chartsSubTabs->setTabText(1, "🎯 Все цели");
        }

        QPushButton* updateProgressBtn = chartsTab->findChild<QPushButton*>("updateProgressBtn");
        if (updateProgressBtn) updateProgressBtn->setText("🔄 Обновить график");

        QPushButton* updateAllBtn = chartsTab->findChild<QPushButton*>("updateAllBtn");
        if (updateAllBtn) updateAllBtn->setText("🔄 Обновить график");

        QLabel* selectorLabel = chartsTab->findChild<QLabel*>("selectorLabel");
        if (selectorLabel) selectorLabel->setText("Выберите цель:");

        QLabel* calcTitle = calculatorTab->findChild<QLabel*>("calcTitle");
        if (calcTitle) calcTitle->setText("📊 Калькулятор целей");

        QLabel* calcSelectorLabel = calculatorTab->findChild<QLabel*>("calcSelectorLabel");
        if (calcSelectorLabel) calcSelectorLabel->setText("Выберите цель:");

        QGroupBox* calcInfoGroup = calculatorTab->findChild<QGroupBox*>("calcInfoGroup");
        if (calcInfoGroup) calcInfoGroup->setTitle("Информация о цели");

        QGroupBox* calcStatsGroup = calculatorTab->findChild<QGroupBox*>("calcStatsGroup");
        if (calcStatsGroup) calcStatsGroup->setTitle("Статистика пополнений");

        if (calcUpdateButton) calcUpdateButton->setText("🔄 Обновить калькулятор");

        QGroupBox* appearanceGroup = settingsTab->findChild<QGroupBox*>("appearanceGroup");
        if (appearanceGroup) appearanceGroup->setTitle("Внешний вид");

        QGroupBox* userGroup = settingsTab->findChild<QGroupBox*>("userGroup");
        if (userGroup) userGroup->setTitle("Пользователь");

        if (logoutButton) logoutButton->setText("🚪 Выйти из аккаунта");

        languageCombo->setItemText(0, "Русский");
        themeCombo->setItemText(0, "Светлая");
        themeCombo->setItemText(1, "Тёмная");

        updateStats();
        updateCalculator();
        loadGoals();
        loadTransactions();

    }
    else {
        setWindowTitle("Financial Tracker");

        tabWidget->setTabText(0, "🎯 Goals");
        tabWidget->setTabText(1, "💰 Transactions");
        tabWidget->setTabText(2, "📊 Statistics");
        tabWidget->setTabText(3, "📊 Charts");
        tabWidget->setTabText(4, "🧮 Calculator");
        tabWidget->setTabText(5, "⚙️ Settings");

        addGoalButton->setText("➕ Add Goal");
        deleteGoalButton->setText("🗑 Delete Goal");

        QPushButton* refreshBtn = goalsTab->findChild<QPushButton*>("refreshButton");
        if (refreshBtn) refreshBtn->setText("🔄 Refresh");

        QStringList goalsHeaders;
        goalsHeaders << "Name" << "Target" << "Saved" << "Progress" << "Remaining" << "Deadline";
        goalsTable->setHorizontalHeaderLabels(goalsHeaders);

        QGroupBox* addGroup = transactionsTab->findChild<QGroupBox*>();
        if (addGroup) addGroup->setTitle("Add Transaction");

        QLabel* goalLabel = transactionsTab->findChild<QLabel*>("goalLabel");
        if (goalLabel) goalLabel->setText("Goal:");
        QLabel* dateLabel = transactionsTab->findChild<QLabel*>("dateLabel");
        if (dateLabel) dateLabel->setText("Date:");
        QLabel* amountLabel = transactionsTab->findChild<QLabel*>("amountLabel");
        if (amountLabel) amountLabel->setText("Amount:");
        QLabel* noteLabel = transactionsTab->findChild<QLabel*>("noteLabel");
        if (noteLabel) noteLabel->setText("Note:");

        if (addTransactionButton) addTransactionButton->setText("➕ Add Transaction");

        QStringList transHeaders;
        transHeaders << "Date" << "Amount" << "Goal" << "Note";
        transactionsTable->setHorizontalHeaderLabels(transHeaders);

        QGroupBox* calendarGroup = statsTab->findChild<QGroupBox*>("calendarGroup");
        if (calendarGroup) calendarGroup->setTitle("Payment Calendar");

        QPushButton* refreshStatsBtn = statsTab->findChild<QPushButton*>("refreshStatsButton");
        if (refreshStatsBtn) refreshStatsBtn->setText("🔄 Refresh Statistics");

        QPushButton* exportBtn = statsTab->findChild<QPushButton*>("exportButton");
        if (exportBtn) exportBtn->setText("📤 Export CSV");

        if (chartsSubTabs) {
            chartsSubTabs->setTabText(0, "📈 Progress by Date");
            chartsSubTabs->setTabText(1, "🎯 All Goals");
        }

        QPushButton* updateProgressBtn = chartsTab->findChild<QPushButton*>("updateProgressBtn");
        if (updateProgressBtn) updateProgressBtn->setText("🔄 Update Chart");

        QPushButton* updateAllBtn = chartsTab->findChild<QPushButton*>("updateAllBtn");
        if (updateAllBtn) updateAllBtn->setText("🔄 Update Chart");

        QLabel* selectorLabel = chartsTab->findChild<QLabel*>("selectorLabel");
        if (selectorLabel) selectorLabel->setText("Select goal:");

        QLabel* calcTitle = calculatorTab->findChild<QLabel*>("calcTitle");
        if (calcTitle) calcTitle->setText("📊 Goal Calculator");

        QLabel* calcSelectorLabel = calculatorTab->findChild<QLabel*>("calcSelectorLabel");
        if (calcSelectorLabel) calcSelectorLabel->setText("Select goal:");

        QGroupBox* calcInfoGroup = calculatorTab->findChild<QGroupBox*>("calcInfoGroup");
        if (calcInfoGroup) calcInfoGroup->setTitle("Goal Information");

        QGroupBox* calcStatsGroup = calculatorTab->findChild<QGroupBox*>("calcStatsGroup");
        if (calcStatsGroup) calcStatsGroup->setTitle("Transaction Statistics");

        if (calcUpdateButton) calcUpdateButton->setText("🔄 Update Calculator");

        QGroupBox* appearanceGroup = settingsTab->findChild<QGroupBox*>("appearanceGroup");
        if (appearanceGroup) appearanceGroup->setTitle("Appearance");

        QGroupBox* userGroup = settingsTab->findChild<QGroupBox*>("userGroup");
        if (userGroup) userGroup->setTitle("User");

        if (logoutButton) logoutButton->setText("🚪 Logout");

        languageCombo->setItemText(0, "Russian");
        themeCombo->setItemText(0, "Light");
        themeCombo->setItemText(1, "Dark");

        updateStats();
        updateCalculator();
        loadGoals();
        loadTransactions();
    }
}