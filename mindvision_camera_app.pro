QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = mindvision_camera_app
TEMPLATE = app
CONFIG += console

DEFINES += QT_DEPRECATED_WARNINGS

# You can add the specific path to the MindVision SDK here
# e.g., INCLUDEPATH += "C:/Program Files (x86)/MindVision/MindVision-Gige/SDK/Include"
INCLUDEPATH += Include

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    MindVisionCamera.cpp \
    VideoThread.cpp

HEADERS += \
    mainwindow.h \
    MindVisionCamera.h \
    VideoThread.h

# Link against the MindVision SDK library
# Point to the Lib directory and link against the X64 library
LIBS += -L$$PWD/Lib -lMVCAMSDK_X64
