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
    
    m_chkRoi = new QCheckBox("High FPS ROI (640x480)", this);
    m_chkRoi->setChecked(false);

    m_spinExposureTime = new QDoubleSpinBox(this);
    m_spinExposureTime->setSuffix(" ms");
    m_spinExposureTime->setRange(0.1, 1000.0); // Default range, will be updated
    m_spinExposureTime->setEnabled(false); // Disabled in Auto mode
    
    // Exposure Slider (Linear mapping for now, could be logarithmic)
    m_sliderExposure = new QSlider(Qt::Horizontal, this);
    m_sliderExposure->setRange(0, 1000); // Mapped to exposure range
    m_sliderExposure->setEnabled(false);

    m_spinGain = new QSpinBox(this);
    m_spinGain->setRange(0, 100); // Default range, will be updated
    
    controlsLayout->addRow(m_chkAutoExposure);
    controlsLayout->addRow(m_chkRoi);
    controlsLayout->addRow("Exposure Time:", m_spinExposureTime);
    controlsLayout->addRow("Exposure Slider:", m_sliderExposure);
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
    connect(m_chkRoi, &QCheckBox::toggled, this, &MainWindow::onRoiToggled);
    connect(m_spinExposureTime, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onExposureTimeChanged);
    connect(m_sliderExposure, &QSlider::valueChanged, this, &MainWindow::onExposureSliderChanged);
    connect(m_spinGain, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onGainChanged);
    
    // Recording
    m_recordBtn = new QPushButton("Start Recording", this);
    m_recordBtn->setEnabled(false); // Disabled until camera starts
    btnLayout->addWidget(m_recordBtn);
    
    connect(m_recordBtn, &QPushButton::clicked, this, &MainWindow::onRecordClicked);
    
    m_videoThread = new VideoThread(this);
    m_recordingRequested = false;
    m_currentFps = 30.0;
}

MainWindow::~MainWindow()
{
    if (m_videoThread->isRunning()) {
        m_videoThread->stopRecording();
        m_videoThread->wait();
    }
    // m_camera will be deleted automatically as it is a child of MainWindow
}

void MainWindow::onStartClicked()
{
    if (m_camera->open()) {
        if (m_camera->start()) {
            m_startBtn->setEnabled(false);
            m_stopBtn->setEnabled(true);
            m_recordBtn->setEnabled(true); // Enable recording
            m_controlsGroup->setEnabled(true);
            m_videoLabel->setText("Starting stream...");
            
            // Sync UI with Camera State
            // Update Ranges
            double minExp, maxExp;
            m_camera->getExposureTimeRange(minExp, maxExp);
            m_spinExposureTime->setRange(minExp, maxExp);
            // Map slider 0-10000 to minExp-maxExp
            m_sliderExposure->setRange(0, 10000); 
            
            int minGain, maxGain;
            m_camera->getAnalogGainRange(minGain, maxGain);
            m_spinGain->setRange(minGain, maxGain);
            
            // Get Current Values
            bool isAuto = m_camera->getAutoExposure();
            m_chkAutoExposure->setChecked(isAuto);
            m_spinExposureTime->setEnabled(!isAuto);
            m_sliderExposure->setEnabled(!isAuto);
            
            double currentExp = m_camera->getExposureTime();
            
            m_spinExposureTime->blockSignals(true);
            m_spinExposureTime->setValue(currentExp);
            m_spinExposureTime->blockSignals(false);
            
            // Update slider position
            m_sliderExposure->blockSignals(true);
            double range = maxExp - minExp;
            if (range > 0) {
                int val = static_cast<int>((currentExp - minExp) / range * 10000);
                m_sliderExposure->setValue(val);
            }
            m_sliderExposure->blockSignals(false);
            
            m_spinGain->blockSignals(true);
            m_spinGain->setValue(m_camera->getAnalogGain());
            m_spinGain->blockSignals(false);
        }
    }
}

void MainWindow::onStopClicked()
{
    if (m_videoThread->isRunning()) {
        onRecordClicked(); // Stop recording if active
    }
    m_camera->stop();
    m_camera->close();
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_recordBtn->setEnabled(false);
    m_controlsGroup->setEnabled(false);
    m_videoLabel->clear();
    m_videoLabel->setText("Camera Stopped");
    m_fpsLabel->setText("FPS: 0.0");
}

void MainWindow::onRecordClicked()
{
    if (!m_videoThread->isRunning()) {
        // Request start - we wait for next frame to get dimensions
        m_recordingRequested = true;
        m_recordBtn->setText("Stop Recording");
        m_controlsGroup->setEnabled(false); // Disable controls while recording
        qDebug() << "Recording requested...";
    } else {
        // Stop
        m_videoThread->stopRecording();
        m_recordingRequested = false;
        
        m_recordBtn->setText("Start Recording");
        m_controlsGroup->setEnabled(true);
        qDebug() << "Recording stopped.";
    }
}

void MainWindow::updateFrame(QImage image)
{
    if (!image.isNull()) {
        // Recording Logic
        if (m_recordingRequested) {
            m_recordingRequested = false;
            // Start video thread with current image dimensions
            // Use current FPS, defaulting to 30 if invalid
            double recordFps = (m_currentFps > 0.1) ? m_currentFps : 30.0;
            m_videoThread->startRecording(image.width(), image.height(), recordFps, "output.avi");
        }

        if (m_videoThread->isRunning()) {
            m_videoThread->addFrame(image);
        }

        // Convert QImage to QPixmap for display
        // Use Qt::KeepAspectRatio to prevent distortion
        m_videoLabel->setPixmap(QPixmap::fromImage(image).scaled(m_videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void MainWindow::updateFps(double fps)
{
    m_currentFps = fps;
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
        m_sliderExposure->setEnabled(!checked);
        if (!checked) {
            // If switching to manual, update the spinbox with the current exposure time
            // that was set by auto exposure.
            double currentExp = m_camera->getExposureTime();
            
            m_spinExposureTime->blockSignals(true);
            m_spinExposureTime->setValue(currentExp);
            m_spinExposureTime->blockSignals(false);
            
            // Sync slider
            double minExp = m_spinExposureTime->minimum();
            double maxExp = m_spinExposureTime->maximum();
            double range = maxExp - minExp;
            
            m_sliderExposure->blockSignals(true);
            if (range > 0) {
                int val = static_cast<int>((currentExp - minExp) / range * 10000);
                m_sliderExposure->setValue(val);
            }
            m_sliderExposure->blockSignals(false);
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
    // Update camera
    m_camera->setExposureTime(value);

    // After setting, retrieve the actual exposure time from the camera
    // as the library might adjust it to a "nearby value".
    double actualExp = m_camera->getExposureTime();

    // Update the spin box with the actual value received from the camera
    // Block signals to prevent re-triggering onExposureTimeChanged
    m_spinExposureTime->blockSignals(true);
    m_spinExposureTime->setValue(actualExp);
    m_spinExposureTime->blockSignals(false);

    // Update the slider to reflect the actual exposure time
    double minExp = m_spinExposureTime->minimum();
    double maxExp = m_spinExposureTime->maximum();
    double range = maxExp - minExp;
    int val = 0;
    if (range > 0) {
        val = static_cast<int>((actualExp - minExp) / range * 10000.0);
    }

    m_sliderExposure->blockSignals(true);
    m_sliderExposure->setValue(val);
    m_sliderExposure->blockSignals(false);
}

void MainWindow::onExposureSliderChanged(int value)
{
    // Map slider 0-10000 to double range
    double minExp = m_spinExposureTime->minimum();
    double maxExp = m_spinExposureTime->maximum();
    double range = maxExp - minExp;
    
    double newTime = minExp + (value / 10000.0) * range;
    
    // Update Spinbox (this will trigger camera update via onExposureTimeChanged)
    m_spinExposureTime->setValue(newTime);
}

void MainWindow::onGainChanged(int value)
{
    m_camera->setAnalogGain(value);
}

void MainWindow::onRoiToggled(bool checked)
{
    if (!m_camera->setRoi(checked)) {
        // Revert check state if failed
        m_chkRoi->blockSignals(true);
        m_chkRoi->setChecked(!checked);
        m_chkRoi->blockSignals(false);
        // Optionally show an error, but simple revert is often enough or log it
        qDebug() << "Failed to set ROI mode.";
    }
}
