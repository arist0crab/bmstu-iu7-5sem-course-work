#include "CameraCommand.hpp"
#include "Director.hpp"
#include "DrawSurfaceVisitor.hpp"
#include "Facade.hpp"
#include "ManagerSolution.hpp"
#include "ObjectCommand.hpp"
#include "SceneCommand.hpp"
#include "SceneManager.hpp"
#include "mainwindow.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QGraphicsScene>
#include <QFile>
#include <QGraphicsPixmapItem>
#include <QGraphicsView>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>

#include <algorithm>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>
#include <tuple>

namespace
{
void check(bool condition, const char *description)
{
    if (!condition)
        throw std::runtime_error(description);
}

template<class Action>
void rejects(Action action, const char *description)
{
    try { action(); }
    catch (const std::exception &) { return; }
    throw std::runtime_error(description);
}

bool close(double a, double b)
{
    return std::abs(a - b) < 1e-8;
}

std::shared_ptr<SurfaceStructure> mesh(const std::shared_ptr<PrimitiveModel> &model)
{
    return std::dynamic_pointer_cast<SurfaceStructure>(model->getStructure());
}

void geometry()
{
    for (const auto [kind, vertices, faces] : {
             std::tuple{PrimitiveKind::Cube, 8u, 6u}, {PrimitiveKind::Box, 8u, 6u},
             {PrimitiveKind::Pyramid, 5u, 5u}, {PrimitiveKind::Prism, 12u, 8u}})
    {
        PrimitiveSettings s;
        s.kind = kind;
        s.position = Vertex(1, 2, 3);
        const auto model = PrimitiveBuilder::build(s);
        const auto data = mesh(model);
        const auto &local = data->localVertices();
        check(local.size() == vertices && data->faces().size() == faces, "primitive topology");
        check(model->getCenter() == s.position, "primitive center");
        check(data->getEdges().size() == vertices + faces - 2, "Euler characteristic");
        for (const auto &face : data->faces())
        {
            const auto n = (local[face[1]] - local[face[0]]).cross(local[face[2]] - local[face[0]]);
            check(n.dot(local[face[0]]) > 0, "outward face winding");
        }
    }

    PrimitiveSettings s;
    s.kind = PrimitiveKind::Pyramid;
    s.pyramidByAngle = true;
    s.width = 4;
    s.slope = 45;
    auto shape = mesh(PrimitiveBuilder::build(s));
    check(close(shape->localVertices().back().Y() - shape->localVertices()[0].Y(), 2),
          "pyramid height from face angle");
    s.kind = PrimitiveKind::Prism;
    s.sides = 9;
    shape = mesh(PrimitiveBuilder::build(s));
    const auto &v = shape->localVertices();
    const auto normal = (v[0] - v[1]).cross(v[9] - v[1]).normalize();
    check(shape->faces().size() == 11 && close(std::abs(normal.Y()), std::sqrt(0.5)),
          "prism face count and angle");
    s.sides = 2;
    rejects([&] { PrimitiveBuilder::build(s); }, "invalid prism sides accepted");
}

void commands()
{
    Facade facade;
    auto scene = ManagerSolution::getManager<SceneManager>();
    auto camera = ManagerSolution::getManager<CameraManager>();
    facade.execute(std::make_shared<ClearSceneCommand>());
    facade.execute(std::make_shared<InitSceneCommand>());
    facade.execute(std::make_shared<InitSceneCommand>());
    check(camera->getActiveCamera() && scene->getObjects().empty(), "camera counted as a figure");
    rejects([&] { camera->getCamera(1); }, "second camera exists");
    rejects([&] { camera->removeCamera(0); }, "camera removable");

    PrimitiveSettings s;
    for (int i = 0; i < 3; ++i)
        facade.execute(std::make_shared<EditPrimitiveCommand>(s));
    rejects([&] { facade.execute(std::make_shared<EditPrimitiveCommand>(s)); }, "fourth figure accepted");

    const auto old = scene->getObject(1);
    s.width = 0;
    rejects([&] { facade.execute(std::make_shared<EditPrimitiveCommand>(1, s)); }, "bad width accepted");
    check(scene->getObject(1) == old, "invalid edit changed existing model");
    s.width = 4;
    facade.execute(std::make_shared<EditPrimitiveCommand>(1, s));
    check(scene->getObject(1) != old, "edit not applied");
    facade.execute(std::make_shared<MoveObjectCommand>(1, 2, 3, 4));
    facade.execute(std::make_shared<ScaleObjectCommand>(1, 2, 3, 4));
    facade.execute(std::make_shared<RotateObjectCommand>(1, 0, 0, 1));
    check(scene->getCenter(1).calculateDistance(Vertex(2, 3, 4)) < 1e-8, "transformation lost center");
    scene->compose({0, 0, 1});
    check(scene->getObjects().size() == 2 && scene->getObject(0)->figureCount() == 2, "group creation");
    rejects([&] { scene->addPrimitive(s); }, "group bypassed figure limit");
    facade.execute(std::make_shared<RemoveObjectCommand>(0));
    facade.execute(std::make_shared<EditPrimitiveCommand>(s));
    check(scene->getObjects().size() == 2, "cannot add after deletion");

    PointLight light;
    light.spectrum = {0.8, 0.2, 0.1};
    facade.execute(std::make_shared<SetLightCommand>(light));
    check(scene->light().spectrum == light.spectrum, "light not set");
    light.intensity = -1;
    rejects([&] { facade.execute(std::make_shared<SetLightCommand>(light)); }, "negative light accepted");
    facade.execute(std::make_shared<SetLightCommand>(PointLight{}));

    CameraPose pose{Vertex(1, 2, 7), Vertex(0, 0, 20)};
    facade.execute(std::make_shared<SetCameraPoseCommand>(pose));
    const auto impl = camera->getActiveCamera()->getImplementation();
    Vertex p = pose.position;
    p.transform(impl->getViewMatrix());
    check(p.calculateDistance(Vertex{}) < 1e-8 && camera->pose().rotation == pose.rotation, "camera pose");
    facade.execute(std::make_shared<SetCameraPoseCommand>(CameraPose{}));
}

void rendering()
{
    const auto camera = ManagerSolution::getManager<CameraManager>();
    camera->setPose(CameraPose{Vertex(0, 0, 10), Vertex{}});
    const auto impl = camera->getActiveCamera()->getImplementation();
    auto render = [&](const auto &first, const auto &second, PointLight light) {
        auto visitor = std::make_shared<DrawSurfaceVisitor>(320, 220, light);
        visitor->setCamera(impl);
        first->accept(visitor);
        if (second)
            second->accept(visitor);
        return visitor->frame().pixels();
    };

    PrimitiveSettings a, b;
    a.width = b.width = 4;
    a.position = Vertex(-0.6, 0, -0.3);
    b.position = Vertex(0.6, 0, 0.6);
    b.rotation = Vertex(10, 22, 5);
    a.material.reflection = {0.95, 0.25, 0.1};
    b.material.reflection = {0.1, 0.8, 0.4};
    const auto first = PrimitiveBuilder::build(a);
    const auto second = PrimitiveBuilder::build(b);
    const PointLight white;
    const auto combined = render(first, second, white);
    check(combined == render(second, first, white), "depth order depends on submission");
    check(combined != render(first, std::shared_ptr<PrimitiveModel>{}, white), "second figure absent");
    const std::set<std::uint32_t> colors(combined.begin(), combined.end());
    check(colors.size() > 100, "flat color or empty frame instead of Gouraud shading");

    PointLight red = white;
    red.spectrum = {1, 0, 0};
    check(combined != render(first, second, red), "RGB source does not affect raster");
    PointLight shifted = white;
    shifted.position = Vertex(0, -4, 6);
    check(render(first, second, shifted) != combined, "point light has no positional effect");

    b.material.finish = SurfaceFinish::Glossy;
    check(render(first, PrimitiveBuilder::build(b), white) != combined, "finish has no effect");

    b.position = Vertex(0, 0, 16);
    const auto behind = render(PrimitiveBuilder::build(b), std::shared_ptr<PrimitiveModel>{}, white);
    check(std::none_of(behind.begin(), behind.end(), [](auto px) { return px != 0; }), "behind-camera geometry drawn");
    camera->setPose(CameraPose{});
}

void imports()
{
    QTemporaryDir folder;
    check(folder.isValid(), "cannot create import fixtures");
    auto save = [&](const QString &name, const QByteArray &data) {
        QFile file(folder.filePath(name));
        check(file.open(QIODevice::WriteOnly) && file.write(data) == data.size(), "cannot write import fixture");
        return file.fileName().toUtf8().toStdString();
    };

    Director director;
    const auto obj = save("модель.OBJ", "v\nv 1 0 0\n");
    rejects([&] { director.build(obj, "list"); }, "malformed OBJ accepted");
    const auto triangle = save("треугольник.OBJ", " v\t0 0 0\nv 1 0 0\nv 0 1 0\nf -3 -2/1 -1 # end\n");
    const auto segment = save("segment.txt", "2\n0 0 0\n1 1 0\n1\n0 1\n");
    const auto invalid = save("invalid.txt", "2\n0 0 0\n1 1 0\n1\n0 2\n");
    for (std::string type : {"list", "matrix"})
    {
        const auto getStructure = [&](const std::string &file) {
            return std::dynamic_pointer_cast<BaseModel>(director.build(file, type))->getStructure();
        };
        const auto solid = getStructure(triangle);
        const auto wire = getStructure(segment);
        check(solid->getEdges().size() == 3 && wire->getEdges().size() == 1, "independent import");
        check(solid->getVertices().size() == 3 && wire->getVertices().size() == 2, "builder reused across imports");
        rejects([&] { getStructure(invalid); }, "out-of-range edge accepted");
    }
}

template<class T>
T *control(MainWindow &window, const char *name)
{
    auto widget = window.findChild<T *>(name);
    check(widget != nullptr, "missing window control");
    return widget;
}

void interface(QApplication &app)
{
    MainWindow window;
    window.show();
    app.processEvents();
    QEventLoop ready;
    QTimer::singleShot(60, &ready, &QEventLoop::quit);
    ready.exec();

    const auto list = control<QListWidget>(window, "objects");
    const auto view = control<QGraphicsView>(window, "sceneView");
    check(list->count() == 2 && !view->scene()->items().empty(), "example not displayed");
    const auto sample = qgetenv("CONSTRUCT3D_SCREENSHOT");
    if (!sample.isEmpty())
        check(window.grab().save(QString::fromUtf8(sample)), "cannot save screenshot");

    const auto library = window.findChildren<QPushButton *>("library");
    check(library.size() == 4, "incomplete library");
    library[3]->click();
    check(list->count() == 3 && !library[0]->isEnabled(), "figure cap in UI");
    control<QSpinBox>(window, "sides")->setValue(11);
    auto apply = [&](const char *action) {
        for (auto button : window.findChildren<QPushButton *>())
            if (button->property("action") == action)
            {
                button->click();
                return;
            }
        throw std::runtime_error("apply action missing");
    };
    apply("applyObject");
    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto last = std::dynamic_pointer_cast<PrimitiveModel>(scene->getObject(2));
    check(last && last->settings().sides == 11, "prism editor not applied");
    control<QCheckBox>(window, "wireframe")->setChecked(true);
    check(view->scene()->items().size() > 4, "wireframe toggle has no effect");
    control<QCheckBox>(window, "wireframe")->setChecked(false);
    control<QPushButton>(window, "remove")->click();
    check(list->count() == 2 && library[0]->isEnabled(), "delete does not free slot");

    control<QDoubleSpinBox>(window, "intensity")->setValue(2.9);
    apply("applyLight");
    check(close(scene->light().intensity, 2.9), "light editor not applied");
    const auto tabs = control<QTabWidget>(window, "inspector");
    const auto inputs = tabs->widget(2)->findChildren<QDoubleSpinBox *>();
    inputs[0]->setValue(7);
    apply("applyCamera");
    check(close(ManagerSolution::getManager<CameraManager>()->pose().position.X(), 7), "camera editor not applied");

    window.resize(930, 625);
    QTimer::singleShot(60, &ready, &QEventLoop::quit);
    ready.exec();
    check(static_cast<int>(view->scene()->width()) == view->viewport()->width(), "resize broke projection");
    control<QPushButton>(window, "clearScene")->click();
    check(!list->count() && !control<QPushButton>(window, "remove")->isEnabled(), "clear leaves stale selection");
}
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    try
    {
        geometry();
        commands();
        rendering();
        imports();
        interface(app);
        std::cout << "Geometry, commands, renderer, import and Qt UI passed.\n";
    }
    catch (const std::exception &exception)
    {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}
