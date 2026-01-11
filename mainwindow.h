#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDebug>
#include "MindVisionCamera.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void updateFrame(QImage image);
    void handleCameraError(QString message);
    void onStartClicked();
    void onStopClicked();

private:
    // UI Elements
    QWidget *m_centralWidget;
    QVBoxLayout *m_mainLayout;
    QLabel *m_videoLabel;
    QPushButton *m_startBtn;
    QPushButton *m_stopBtn;

    // Camera Object
    MindVisionCamera *m_camera;
};

#endif // MAINWINDOW_H
