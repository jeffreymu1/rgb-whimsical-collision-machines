#include "realtime.h"

#include <QActionGroup>
#include <QApplication>
#include <QDebug>
#include <QMainWindow>
#include <QMenuBar>
#include <QSurfaceFormat>
#include <utility>

int main(int argc, char *argv[]) {
    QSurfaceFormat format;
    format.setVersion(4, 1);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc, argv);

    QMainWindow window;
    window.menuBar()->setNativeMenuBar(false);
    auto *menu = window.menuBar()->addMenu("Scenes");
    QActionGroup choices(&window);
    const auto addScene = [&](const QString &label, const QString &file, CameraPath path, bool reverseLight = false, float focus = 0.f) {
        QAction *action = menu->addAction(label);
        action->setCheckable(true);
        choices.addAction(action);
        QObject::connect(action, &QAction::triggered, &window, [&, file, label, path, reverseLight, focus] {
            RenderData scene;
            const auto resource = QString(":/resources/scenes/") + file;
            if (!SceneParser::parse(resource.toStdString(), scene))
                qFatal("Could not load %s", qPrintable(resource));
            if (reverseLight) scene.lights.at(0).dir.x *= -1.f;
            if (focus > 0.f) scene.cameraData.focalLength = focus;
            qDebug("scene: %s", qPrintable(label));
            window.setCentralWidget(new Realtime(std::move(scene), path, &window));
            window.setWindowTitle(label);
        });

        return action;
    };

    auto *machine = addScene("Rube Goldberg Machine", "machine.json", CameraPath::Machine);
    menu->addSeparator();
    addScene("Primitive Shadows — Light fromR", "primitive_shadows.json", CameraPath::Orbit);
    addScene("Primitive Shadows — Light fromL", "primitive_shadows.json", CameraPath::Orbit, true);
    addScene("Primitive Salad — Camera Orbit", "primitive_salad_1.json", CameraPath::Orbit);
    menu->addSeparator();
    addScene("Textured Cubes — NearF", "focus_cubes.json", CameraPath::Fixed);
    addScene("Textured Cubes — FarF", "focus_cubes.json", CameraPath::Fixed, false, 9.5f);
    addScene("Andy van Dam — NearF", "andy_focus.json", CameraPath::Fixed);
    addScene("Andy van Dam — FarF", "andy_focus.json", CameraPath::Fixed, false, 9.5f);
    machine->trigger();
    window.resize(1100, 640);
    window.show();

    return app.exec();
}
