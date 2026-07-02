#include <QApplication>
#include <QMessageBox>
#include "AuthWindow.h"
#include "MainWindow.h"
#include "UserManager.h"
#include <exception>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("FinancialTracker");
    app.setOrganizationName("DevStudio");

    try {
        UserManager userManager("data");

        AuthWindow authWindow(userManager);
        authWindow.show();

        QObject::connect(&authWindow, &AuthWindow::loginSuccessful,
            [&](const QString& username) {
                MainWindow* mainWindow = new MainWindow(userManager, username);
                mainWindow->show();
            });

        return app.exec();
    }
    catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Error", QString("Initialization error: %1").arg(e.what()));
        return 1;
    }
}