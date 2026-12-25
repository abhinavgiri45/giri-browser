#include "browser_window.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>
#include <QStandardPaths>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("Giri Browser");
    QCoreApplication::setOrganizationName("Giri OS");
    QCoreApplication::setApplicationVersion("0.1.0");

    const QString dataDirectory = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(dataDirectory)) {
        return 1;
    }

    BrowserWindow window;
    window.show();
    return app.exec();
}
