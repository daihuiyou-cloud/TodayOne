#include "TodayOneWindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("TodayOne"));
    QApplication::setOrganizationName(QStringLiteral("TodayOne"));

    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPointSize(10);
    QApplication::setFont(font);

    TodayOneWindow window;
    window.show();

    return app.exec();
}
