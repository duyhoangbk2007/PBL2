#include "MainWindow.h"
#include "ApplicationContext.h"

#include <QApplication>
#include <QDir>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("PBL2 Cinema");
    const QString directory = qEnvironmentVariable("PBL2_DATA_DIR", "data");
    const QString absoluteDirectory = QDir(directory).absolutePath();
    const bool located = !directory.isEmpty() && QDir::setCurrent(absoluteDirectory);
    ApplicationContext context(".");
    MainWindow window(context, located ? context.load()
                                       : QString("Không mở được thư mục dữ liệu: %1").arg(absoluteDirectory));
    window.show();
    return app.exec();
}
