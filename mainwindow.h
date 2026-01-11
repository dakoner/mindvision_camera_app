#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QStatusBar>
#include <QGroupBox>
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
    void updateFps(double fps);
    void handleCameraError(QString message);
    void onStartClicked();
    void onStopClicked();
    
    // Control Slots
    void onAutoExposureToggled(bool checked);
    void onExposureTimeChanged(double value);
    void onGainChanged(int value);

private:
    // UI Elements
    QWidget *m_centralWidget;
    QVBoxLayout *m_mainLayout;
    QLabel *m_videoLabel;
    QPushButton *m_startBtn;
    QPushButton *m_stopBtn;
    
    // Controls
    QGroupBox *m_controlsGroup;
    QCheckBox *m_chkAutoExposure;
    QDoubleSpinBox *m_spinExposureTime;
    QSpinBox *m_spinGain;
    
    // Status Bar
    QLabel *m_fpsLabel;

    // Camera Object
    MindVisionCamera *m_camera;
};

#endif // MAINWINDOW_H
