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
#include <QSlider>
#include <QStatusBar>
#include <QGroupBox>
#include <QProcess>
#include <QDebug>
#include "MindVisionCamera.h"
#include "VideoThread.h"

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
    void onRecordClicked();
    
    // Control Slots
    void onAutoExposureToggled(bool checked);
    void onExposureTimeChanged(double value);
    void onExposureSliderChanged(int value);
    void onGainChanged(int value);
    void onRoiToggled(bool checked);

private:
    // UI Elements
    QWidget *m_centralWidget;
    QVBoxLayout *m_mainLayout;
    QLabel *m_videoLabel;
    QPushButton *m_startBtn;
    QPushButton *m_stopBtn;
    QPushButton *m_recordBtn;
    
    // Controls
    QGroupBox *m_controlsGroup;
    QCheckBox *m_chkAutoExposure;
    QCheckBox *m_chkRoi;
    QDoubleSpinBox *m_spinExposureTime;
    QSlider *m_sliderExposure;
    QSpinBox *m_spinGain;
    
    // Status Bar
    QLabel *m_fpsLabel;

    // Camera Object
    MindVisionCamera *m_camera;

    // Recording
    VideoThread *m_videoThread;
    bool m_recordingRequested;
    double m_currentFps;
};

#endif // MAINWINDOW_H
