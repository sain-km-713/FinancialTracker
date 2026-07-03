#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QCalendarWidget>
#include <QChartView>
#include <QString>
#include <QCloseEvent>
#include <QProgressBar>

#include <QtCharts/QChartView>
#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>

#include "UserManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(UserManager& userManager, const QString& username, QWidget* parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onAddGoal();
    void onAddTransaction();
    void onDeleteGoal();
    void onRefresh();
    void onThemeChanged(const QString& theme);
    void onLanguageChanged(const QString& language);
    void onLogout();
    void onGoalSelected(int index);

private:
    void setupUI();
    void setupTabs();
    void setupGoalsTab();
    void setupTransactionsTab();
    void setupStatsTab();
    void setupChartsTab();
    void setupCalculatorTab();
    void setupSettingsTab();
    void loadGoals();
    void loadTransactions();
    void updateStats();
    void updateChart();
    void updateProgressChart();
    void updateAllGoalsChart();
    void updateProgressChartSilent();
    void updateAllGoalsChartSilent();
    void updateCalculator();
    void applyTheme(const QString& theme);
    void retranslateUI();
    void updateGoalSelector();
    void exportToCSV();
    void checkDeadlines();

    UserManager& userManager;
    QString currentUsername;
    QString currentTheme;
    QString currentLanguage;

    QTabWidget* tabWidget;

    QWidget* goalsTab;
    QTableWidget* goalsTable;
    QPushButton* addGoalButton;
    QPushButton* deleteGoalButton;

    QWidget* transactionsTab;
    QTableWidget* transactionsTable;
    QPushButton* addTransactionButton;
    QComboBox* goalSelector;
    QDateEdit* dateEdit;
    QLineEdit* amountEdit;
    QLineEdit* noteEdit;

    QWidget* statsTab;
    QChartView* chartView;
    QLabel* totalLabel;
    QLabel* progressLabel;
    QLabel* remainingLabel;
    QLabel* monthlyLabel;
    QLabel* goalsCountLabel;
    QCalendarWidget* calendar;

    QWidget* chartsTab;
    QTabWidget* chartsSubTabs;
    QChartView* chartProgressView;
    QChartView* chartAllGoalsView;
    QComboBox* chartGoalSelector;

    QWidget* calculatorTab;
    QLabel* calcTotalLabel;
    QLabel* calcAvgLabel;
    QLabel* calcMinLabel;
    QLabel* calcMaxLabel;
    QLabel* calcMonthlyLabel;
    QLabel* calcRemainingLabel;
    QComboBox* calcGoalSelector;
    QPushButton* calcUpdateButton;
    QLabel* calcGoalNameLabel;
    QProgressBar* calcProgressBar;
    QLabel* calcCountValue;
    QLabel* calcTotalValue;
    QLabel* calcMonthlyAdviceLabel;
    QLabel* calcEfficiencyLabel;

    QWidget* settingsTab;
    QComboBox* languageCombo;
    QComboBox* themeCombo;
    QPushButton* logoutButton;
};