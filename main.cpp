#include "mainwindow.h"
#include <QApplication>
#ifdef Q_OS_WIN
#include <windows.h>
#include <iostream>
#endif

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

#ifdef Q_OS_WIN
    // Create a console for this application to ensure we can see debug output
    // and ffmpeg logs.
    if (AttachConsole(ATTACH_PARENT_PROCESS) || AllocConsole()) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif

    MainWindow w;
    w.show();
    return a.exec();
}
