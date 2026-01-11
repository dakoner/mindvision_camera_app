#include "mainwindow.h"
#include <QPixmap>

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
    
    m_startBtn = new QPushButton("Start Camera", this);
    m_stopBtn = new QPushButton("Stop Camera", this);
    m_stopBtn->setEnabled(false);

    // Layout
    m_mainLayout->addWidget(m_videoLabel);
    
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    m_mainLayout->addLayout(btnLayout);

    this->setCentralWidget(m_centralWidget);

    // 2. Initialize Camera Object
    m_camera = new MindVisionCamera(this);

    // 3. Connect Signals
    connect(m_camera, &MindVisionCamera::frameReady, this, &MainWindow::updateFrame);
    connect(m_camera, &MindVisionCamera::errorOccurred, this, &MainWindow::handleCameraError);
    
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::onStopClicked);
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
            m_videoLabel->setText("Starting stream...");
        }
    }
}

void MainWindow::onStopClicked()
{
    m_camera->stop();
    m_camera->close();
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_videoLabel->clear();
    m_videoLabel->setText("Camera Stopped");
}

void MainWindow::updateFrame(QImage image)
{
    if (!image.isNull()) {
        // Convert QImage to QPixmap for display
        // Use Qt::KeepAspectRatio to prevent distortion
        m_videoLabel->setPixmap(QPixmap::fromImage(image).scaled(m_videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void MainWindow::handleCameraError(QString message)
{
    qDebug() << "Camera Error:" << message;
    m_videoLabel->setText("Error: " + message);
    
    // Reset UI state if error occurs
    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
}
