#include "MindVisionCamera.h"
#include <QDebug>
#include <cstdlib>

// =============================================================================
// CameraWorker Implementation
// =============================================================================

CameraWorker::CameraWorker(CameraHandle handle, int width, int height)
    : m_hCamera(handle), m_width(width), m_height(height), m_stopRequested(false), m_pRgbBuffer(nullptr)
{
    // Allocate buffer for RGB conversion (Width * Height * 3 bytes for RGB24)
    // Note: The SDK documentation recommends CameraAlignMalloc for better performance,
    // but standard malloc is used here for standard C++ compatibility.
    // Ensure you link against MVCAMSDK.lib/dll.
    int size = m_width * m_height * 3;
    m_pRgbBuffer = (unsigned char*)malloc(size);
}

CameraWorker::~CameraWorker()
{
    if (m_pRgbBuffer) {
        free(m_pRgbBuffer);
        m_pRgbBuffer = nullptr;
    }
}

void CameraWorker::stop()
{
    m_stopRequested = true;
}

void CameraWorker::process()
{
    unsigned char* pRawBuffer = nullptr;
    CameraSdkStatus status;

    while (!m_stopRequested) {
        // 1. Get raw image buffer with a timeout (e.g., 1000ms)
        // CameraGetImageBuffer retrieves a pointer to the internal SDK buffer (Zero-Copy)
        status = CameraGetImageBuffer(m_hCamera, &m_frameHead, &pRawBuffer, 1000);

        if (status == CAMERA_STATUS_SUCCESS) {
            // 2. Process raw data to RGB
            // CameraImageProcess converts the RAW data (pRawBuffer) to the target format (m_pRgbBuffer).
            // We previously configured the camera to output RGB24 via CameraSetIspOutFormat.
            status = CameraImageProcess(m_hCamera, pRawBuffer, m_pRgbBuffer, &m_frameHead);

            if (status == CAMERA_STATUS_SUCCESS) {
                // 3. Create QImage from the processed RGB buffer
                // QImage::Format_RGB888 expects 3 bytes per pixel (R, G, B)
                QImage img(m_pRgbBuffer, m_frameHead.iWidth, m_frameHead.iHeight, QImage::Format_RGB888);
                
                // 4. Emit signal with a *copy* of the image
                // We must copy because m_pRgbBuffer will be reused in the next iteration.
                emit frameReady(img.copy()); 
            }

            // 5. Release the raw buffer back to the SDK so it can be reused for new frames
            CameraReleaseImageBuffer(m_hCamera, pRawBuffer);
        } else {
            // Handle timeout or error. 
            // status == CAMERA_STATUS_TIME_OUT if no frame arrived in 1000ms.
        }
    }
    
    emit finished();
}

// =============================================================================
// MindVisionCamera Implementation
// =============================================================================

MindVisionCamera::MindVisionCamera(QObject *parent)
    : QObject(parent), m_hCamera(0), m_isOpen(false), m_workerThread(nullptr), m_worker(nullptr)
{
    // Initialize the SDK
    // 0: English, 1: Chinese
    CameraSdkInit(0); 
}

MindVisionCamera::~MindVisionCamera()
{
    stop();
    close();
}

bool MindVisionCamera::open()
{
    if (m_isOpen) return true;

    int iCameraCounts = 1;
    tSdkCameraDevInfo tCameraList[1]; // Buffer for 1 camera info
    
    // Enumerate devices to find connected cameras
    if (CameraEnumerateDevice(tCameraList, &iCameraCounts) != CAMERA_STATUS_SUCCESS || iCameraCounts == 0) {
        emit errorOccurred("No MindVision camera found.");
        return false;
    }

    // Initialize the first available camera found
    if (CameraInit(&tCameraList[0], -1, -1, &m_hCamera) != CAMERA_STATUS_SUCCESS) {
        emit errorOccurred("Failed to initialize camera.");
        return false;
    }

    m_devInfo = tCameraList[0];
    m_isOpen = true;
    
    // Set the ISP output format to RGB24. This ensures CameraImageProcess produces
    // data compatible with QImage::Format_RGB888.
    CameraSetIspOutFormat(m_hCamera, CAMERA_MEDIA_TYPE_RGB8);

    return true;
}

void MindVisionCamera::close()
{
    if (m_isOpen) {
        stop(); // Stop capturing first
        
        // Release SDK resources for this camera
        CameraUnInit(m_hCamera);
        
        m_hCamera = 0;
        m_isOpen = false;
    }
}

bool MindVisionCamera::start()
{
    if (!m_isOpen) {
        emit errorOccurred("Camera is not open.");
        return false;
    }

    // Start the camera video stream
    if (CameraPlay(m_hCamera) != CAMERA_STATUS_SUCCESS) {
        emit errorOccurred("Failed to start camera play.");
        return false;
    }

    // Get current resolution to allocate the correct buffer size in the worker
    tSdkImageResolution tResolution;
    if (CameraGetImageResolution(m_hCamera, &tResolution) != CAMERA_STATUS_SUCCESS) {
         emit errorOccurred("Failed to get camera resolution.");
         return false;
    }

    // Create the worker thread
    m_workerThread = new QThread;
    m_worker = new CameraWorker(m_hCamera, tResolution.iWidth, tResolution.iHeight);
    m_worker->moveToThread(m_workerThread);

    // Connect signals and slots for thread management
    connect(m_workerThread, &QThread::started, m_worker, &CameraWorker::process);
    connect(m_worker, &CameraWorker::frameReady, this, &MindVisionCamera::frameReady);
    
    // Clean up worker and thread when finished
    connect(m_worker, &CameraWorker::finished, m_workerThread, &QThread::quit);
    connect(m_worker, &CameraWorker::finished, m_worker, &CameraWorker::deleteLater);
    connect(m_workerThread, &QThread::finished, m_workerThread, &QThread::deleteLater);

    // Start the thread
    m_workerThread->start();
    return true;
}

void MindVisionCamera::stop()
{
    // Stop the worker thread
    if (m_worker) {
        m_worker->stop(); // Tell the loop to break
        if (m_workerThread) {
            m_workerThread->quit();
            m_workerThread->wait(); // Wait for the thread to actually finish
        }
        m_worker = nullptr;
        m_workerThread = nullptr;
    }
    
    // Stop the camera SDK stream
    if (m_isOpen) {
        CameraStop(m_hCamera); 
    }
}
