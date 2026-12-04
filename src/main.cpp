#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

#include <KAboutData>
#include <KLocalizedString>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("knorton");

    KAboutData aboutData(
        QStringLiteral("knorton"),
        i18n("KNorton"),
        QStringLiteral("0.2.0"),
        i18n("En klassisk dual-pane filhåndtering til KDE Plasma"),
        KAboutLicense::GPL_V3,
        i18n("(c) 2026")
    );
    aboutData.setDesktopFileName(QStringLiteral("org.kde.knorton"));
    aboutData.setBugAddress("https://github.com/allankar/KNorton/issues");

    KAboutData::setApplicationData(aboutData);
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("system-file-manager")));

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    parser.process(app);
    aboutData.processCommandLine(&parser);

    auto *window = new MainWindow();
    window->show();

    return app.exec();
}
