#include "mainwindow.h"

#include <glm/gtc/constants.hpp>
#include <QApplication>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QSurfaceFormat>
#include <QStandardItemModel>
#include <iostream>
#include <utility>

void MainWindow::init_rgb_view(QVBoxLayout *sidebar) {
    // clipping planes init
    nearBox->setMaximum(9.99);
    nearSlider->setMaximum(999);
    farBox->setMaximum(2000.f);
    farSlider->setMaximum(200000); // slider = box value * 100
    onValChangeFarBox(2000);

    cameraPath = new QComboBox;
    cameraPath->addItem("Fixed camera", int(CameraPath::Fixed));
    cameraPath->addItem("Scene orbit", int(CameraPath::Orbit));
    cameraPath->addItem("follow ball", int(CameraPath::FollowBall));
    cameraPath->addItem("besier", int(CameraPath::Bezier));
    sidebar->insertWidget(sidebar->indexOf(ec1), new QLabel("Camera path"));
    sidebar->insertWidget(sidebar->indexOf(ec1), cameraPath);
    auto *playback = new QHBoxLayout;
    pauseAnimation = new QPushButton("Pause");
    pauseAnimation->setCheckable(true);
    resetAnimation = new QPushButton("Reset");
    playback->addWidget(pauseAnimation);
    playback->addWidget(resetAnimation);
    sidebar->insertLayout(sidebar->indexOf(ec1), playback);
    connect(pauseAnimation, &QPushButton::toggled, this, [this](bool paused) {
        realtime->setPaused(paused);
        pauseAnimation->setText(paused ? "Resume" : "Pause");
    });
    connect(resetAnimation, &QPushButton::clicked, realtime, &Realtime::resetAnimation);
    pauseAnimation->setEnabled(false);
    resetAnimation->setEnabled(false);
    cameraPath->setEnabled(false);
    saveImage->setEnabled(false);
    connect(cameraPath, &QComboBox::activated, this, [this] {
        realtime->setCameraPath(static_cast<CameraPath>(cameraPath->currentData().toInt()));
    });

    connect(realtime, &Realtime::manualCameraActivated, this, [this] {
        cameraPath->setCurrentIndex(cameraPath->findData(int(CameraPath::Fixed)));
    });
}

void MainWindow::onUploadFile() {
    const QString file = QFileDialog::getOpenFileName(this, "Upload Scene File", {}, "Scene files (*.json)");
    if (file.isEmpty()) return;
    RenderData scene;
    if (!SceneParser::parse(file.toStdString(), scene)) return;
    const auto &camera = scene.cameraData;
    const glm::vec3 axis = glm::cross(glm::vec3(camera.look), glm::vec3(camera.up));
    if (!(glm::dot(axis, axis) > 0.f && camera.heightAngle > 0.f && camera.heightAngle < glm::pi<float>())) return;
    
    realtime->setScene(std::move(scene), QFileInfo(file).fileName() == "final_scene-2.json");
    auto *model = static_cast<QStandardItemModel *>(cameraPath->model());
    model->item(cameraPath->findData(int(CameraPath::FollowBall)))->setEnabled(realtime->hasFollowBall());
    cameraPath->setCurrentIndex(cameraPath->findData(int(CameraPath::Fixed)));
    cameraPath->setEnabled(true);
    pauseAnimation->setChecked(false);
    pauseAnimation->setEnabled(true);
    resetAnimation->setEnabled(true);
    saveImage->setEnabled(true);
    setWindowTitle(QFileInfo(file).fileName());
}

void MainWindow::onSaveImage() {
    const QString file = QFileDialog::getSaveFileName(this, "Save Image", {}, "PNG images (*.png)");
    if (!file.isEmpty() && !realtime->grabFramebuffer().save(file, "PNG"))
        std::cerr << "Failed to save image to " << file.toStdString() << std::endl;
}

int main(int argc, char *argv[]) {
    QSurfaceFormat format;
    format.setVersion(4, 1);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc, argv);

    // use proj 5 window instead
    MainWindow window;
    window.initialize();
    window.resize(800, 600);
    window.show();
    return app.exec();
}
