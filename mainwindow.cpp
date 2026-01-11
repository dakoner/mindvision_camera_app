#include "mainwindow.h"
#include <QPixmap>
#include <QFormLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_camera(nullptr)
{
    // 1. Setup UI
    this->setWindowTitle("MindVision Camera Viewer");
    this->resize(800, 600);

    m_centralWidget = new QWidget(this);
    m_mainLayout = new QVBoxLayout(m_centralWidget);

    m_videoLabel = new QLabel("Camera Stream", this);
    m_videoLabel->setAlignment(Qt::AlignCenter);
    m_videoLabel->setStyleSheet("QLabel { background-color : black; color : white; }");
    m_videoLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    // Controls Group
    m_controlsGroup = new QGroupBox("Camera Settings", this);
    QFormLayout *controlsLayout = new QFormLayout(m_controlsGroup);
    
    m_chkAutoExposure = new QCheckBox("Auto Exposure", this);
    m_chkAutoExposure->setChecked(true); // Default to Auto
    
    m_spinExposureTime = new QDoubleSpinBox(this);
    m_spinExposureTime->setSuffix(" ms");
    m_spinExposureTime->setRange(0.1, 1000.0); // Default range, will be updated
    m_spinExposureTime->setEnabled(false); // Disabled in Auto mode
    
    m_spinGain = new QSpinBox(this);
    m_spinGain->setRange(0, 100); // Default range, will be updated
    
    controlsLayout->addRow(m_chkAutoExposure);
    controlsLayout->addRow("Exposure Time:", m_spinExposureTime);
    controlsLayout->addRow("Analog Gain:", m_spinGain);
    
    m_controlsGroup->setLayout(controlsLayout);
    m_controlsGroup->setEnabled(false); // Disabled until camera starts

    m_startBtn = new QPushButton("Start Camera", this);
    m_stopBtn = new QPushButton("Stop Camera", this);
    m_stopBtn->setEnabled(false);

    // Layout
    m_mainLayout->addWidget(m_videoLabel);
    m_mainLayout->addWidget(m_controlsGroup);
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    m_mainLayout->addLayout(btnLayout);

    this->setCentralWidget(m_centralWidget);
    
    // Status Bar
    m_fpsLabel = new QLabel("FPS: 0.0", this);
    statusBar()->addPermanentWidget(m_fpsLabel);

    // 2. Initialize Camera Object
    m_camera = new MindVisionCamera(this);

    // 3. Connect Signals
    connect(m_camera, &MindVisionCamera::frameReady, this, &MainWindow::updateFrame);
    connect(m_camera, &MindVisionCamera::fpsChanged, this, &MainWindow::updateFps);
    connect(m_camera, &MindVisionCamera::errorOccurred, this, &MainWindow::handleCameraError);
    
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::onStopClicked);
    
    // Control Connections
    connect(m_chkAutoExposure, &QCheckBox::toggled, this, &MainWindow::onAutoExposureToggled);
    connect(m_spinExposureTime, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onExposureTimeChanged);
    connect(m_spinGain, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onGainChanged);
}

MainWindow::~MainWindow()
{
    // m_camera will be deleted automatically as it is a child of MainWindow
}

void MainWindow::onStartClicked()
{
    if (m_camera->open()) {
        if (m_camera->start()) {
            m_startBtn->setEnabled(false);
            m_stopBtn->setEnabled(true);
            m_controlsGroup->setEnabled(true);
            m_videoLabel->setText("Starting stream...");
            
            // Sync UI with Camera State
            // Update Ranges
            double minExp, maxExp;
            m_camera->getExposureTimeRange(minExp, maxExp);
            m_spinExposureTime->setRange(minExp, maxExp);
            
            int minGain, maxGain;
            m_camera->getAnalogGainRange(minGain, maxGain);
            m_spinGain->setRange(minGain, maxGain);
            
            // Get Current Values
            bool isAuto = m_camera->getAutoExposure();
            m_chkAutoExposure->setChecked(isAuto);
            m_spinExposureTime->setEnabled(!isAuto);
            
            m_spinExposureTime->blockSignals(true);
            m_spinExposureTime->setValue(m_camera->getExposureTime());
            m_spinExposureTime->blockSignals(false);
            
            m_spinGain->blockSignals(true);
            m_spinGain->setValue(m_camera->getAnalogGain());
            m_spinGain->blockSignals(false);
        }
    }
}

void MainWindow::onStopClicked()
{
    m_camera->stop();
    m_camera->close();
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_controlsGroup->setEnabled(false);
    m_videoLabel->clear();
    m_videoLabel->setText("Camera Stopped");
    m_fpsLabel->setText("FPS: 0.0");
}

void MainWindow::updateFrame(QImage image)
{
    if (!image.isNull()) {
        // Convert QImage to QPixmap for display
        // Use Qt::KeepAspectRatio to prevent distortion
        m_videoLabel->setPixmap(QPixmap::fromImage(image).scaled(m_videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void MainWindow::updateFps(double fps)
{
    m_fpsLabel->setText(QString("FPS: %1").arg(fps, 0, 'f', 1));
}

void MainWindow::handleCameraError(QString message)
{
    qDebug() << "Camera Error:" << message;
    m_videoLabel->setText("Error: " + message);
    
    // Reset UI state if error occurs
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_controlsGroup->setEnabled(false);
}

void MainWindow::onAutoExposureToggled(bool checked)
{
    if (m_camera->setAutoExposure(checked)) {
        m_spinExposureTime->setEnabled(!checked);
        if (!checked) {
            // If switching to manual, update the spinbox with the current exposure time
            // that was set by auto exposure.
            m_spinExposureTime->blockSignals(true);
            m_spinExposureTime->setValue(m_camera->getExposureTime());
            m_spinExposureTime->blockSignals(false);
        }
    } else {
        // Revert checkbox if failed
        m_chkAutoExposure->blockSignals(true);
        m_chkAutoExposure->setChecked(!checked);
        m_chkAutoExposure->blockSignals(false);
    }
}

void MainWindow::onExposureTimeChanged(double value)
{
    m_camera->setExposureTime(value);
}

void MainWindow::onGainChanged(int value)
{
    m_camera->setAnalogGain(value);
}
