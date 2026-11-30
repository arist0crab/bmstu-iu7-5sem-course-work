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
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QGraphicsScene>
#include <QFile>
#include <QGraphicsPixmapItem>
#include <QGraphicsView>
#include <QListWidget>
#include <QMouseEvent>
#include <QStyleOptionSpinBox>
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
        if (kind == PrimitiveKind::Pyramid)
            s.sides = 4;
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
    for (int sides = 3; sides <= 32; ++sides)
    {
        s.sides = sides;
        const auto pyramid = mesh(PrimitiveBuilder::build(s));
        const auto &vertices = pyramid->localVertices();
        const auto &faces = pyramid->faces();
        const auto apex = vertices.back();
        check(vertices.size() == sides + 1 && faces.size() == sides + 1 &&
              faces.back().size() == sides && pyramid->getEdges().size() == 2 * sides,
              "pyramid with variable-sided base has wrong topology");
        check(close(apex.Y() - vertices[0].Y(), 2), "pyramid height from face angle");
        for (const auto &face : faces)
        {
            const auto normal = (vertices[face[1]] - vertices[face[0]])
                              .cross(vertices[face[2]] - vertices[face[0]]).normalize();
            check(normal.dot(vertices[face[0]]) > 0, "pyramid winding");
            if (face.size() == 3 && face.back() == sides)
                check(close(normal.Y(), std::sqrt(0.5)), "pyramid side angle does not match setting");
        }
    }
    s.sides = 33;
    rejects([&] { PrimitiveBuilder::build(s); }, "invalid pyramid sides accepted");
    s.kind = PrimitiveKind::Prism;
    s.sides = 9;
    const auto shape = mesh(PrimitiveBuilder::build(s));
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

    a.width = 5;
    a.position = Vertex{};
    a.material.reflection = {0.25, 0.25, 0.25};
    const std::shared_ptr<PrimitiveModel> noSecond;
    PointLight front{Vertex(0, 0, 6), {1, 1, 1}, 1.2};
    const auto sample = [&](double roughness) {
        a.material.roughness = roughness;
        return render(PrimitiveBuilder::build(a), noSecond, front);
    };
    const auto matte = sample(1.0);
    const auto satin = sample(0.48);
    const auto glossy = sample(0.16);
    const auto redChannel = [](std::uint32_t pixel) { return (pixel >> 16) & 255; };
    const int middle = 110 * 320 + 160;
    const int offCenter = middle + 55;
    check(redChannel(satin[middle]) > redChannel(matte[middle]) + 45, "satin highlight too weak");
    check(redChannel(glossy[middle]) > redChannel(satin[middle]) + 40, "glossy highlight too weak");
    check(redChannel(glossy[offCenter]) < redChannel(satin[offCenter]), "roughness does not control highlight width");
    a.material.roughness = -0.5;
    rejects([&] { PrimitiveBuilder::build(a); }, "invalid roughness accepted");

    b.position = Vertex(0, 0, 16);
    const auto behind = render(PrimitiveBuilder::build(b), std::shared_ptr<PrimitiveModel>{}, white);
    check(std::none_of(behind.begin(), behind.end(), [](auto px) { return px != 0; }), "behind-camera geometry drawn");
    camera->setPose(CameraPose{});
}

void defaultMaterials()
{
    const auto camera = ManagerSolution::getManager<CameraManager>()->getActiveCamera()->getImplementation();
    const auto sample = [&](double roughness) {
        PrimitiveSettings settings;
        settings.material.roughness = roughness;
        auto visitor = std::make_shared<DrawSurfaceVisitor>(320, 220, PointLight{});
        visitor->setCamera(camera);
        PrimitiveBuilder::build(settings)->accept(visitor);
        return visitor->frame().pixels();
    };
    const auto matte = sample(1.0), satin = sample(0.48), glossy = sample(0.16);
    const auto notablyChanged = [](const auto &a, const auto &b) {
        size_t count = 0;
        for (size_t i = 0; i < a.size(); ++i)
        {
            const int redA = (a[i] >> 16) & 255;
            const int redB = (b[i] >> 16) & 255;
            if (std::abs(redA - redB) >= 16)
                ++count;
        }
        return count;
    };
    std::cout << "Default materials changed pixels: " << notablyChanged(matte, satin) << ", "
              << notablyChanged(matte, glossy) << ", " << notablyChanged(satin, glossy) << '\n';
    check(notablyChanged(matte, satin) > 40 && notablyChanged(matte, glossy) > 40 &&
          notablyChanged(satin, glossy) > 40, "default camera and light obscure material differences");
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

void mouseEvent(QWidget *widget, QEvent::Type type, QPoint position, Qt::MouseButton button,
                Qt::MouseButtons held)
{
    QMouseEvent event(type, QPointF(position), QPointF(widget->mapTo(widget->window(), position)),
                      QPointF(widget->mapToGlobal(position)), button, held, Qt::NoModifier);
    QApplication::sendEvent(widget, &event);
}

QImage sceneImage(QGraphicsView *view)
{
    for (auto item : view->scene()->items())
        if (auto pixmap = qgraphicsitem_cast<QGraphicsPixmapItem *>(item))
            return pixmap->pixmap().toImage().convertToFormat(QImage::Format_ARGB32);
    throw std::runtime_error("surface frame not displayed");
}

void spinArrows(QAbstractSpinBox *spin)
{
    QStyleOptionSpinBox option;
    option.initFrom(spin);
    option.buttonSymbols = QAbstractSpinBox::UpDownArrows;
    const auto up = spin->style()->subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxUp, spin);
    const auto down = spin->style()->subControlRect(QStyle::CC_SpinBox, &option, QStyle::SC_SpinBoxDown, spin);
    const auto image = spin->grab().toImage();
    for (const auto rect : {up, down})
    {
        const auto center = rect.center();
        bool lightArrow = false;
        for (int y = center.y() - 3; y <= center.y() + 3; ++y)
            for (int x = center.x() - 3; x <= center.x() + 3; ++x)
                if (qGray(image.pixel(x, y)) > 145)
                    lightArrow = true;
        check(lightArrow, "numeric arrow has no visible glyph");
    }

    const double initial = spin->property("value").toDouble();
    mouseEvent(spin, QEvent::MouseButtonPress, up.center(), Qt::LeftButton, Qt::LeftButton);
    mouseEvent(spin, QEvent::MouseButtonRelease, up.center(), Qt::LeftButton, Qt::NoButton);
    check(spin->property("value").toDouble() > initial, "up arrow did not increment");
    mouseEvent(spin, QEvent::MouseButtonPress, down.center(), Qt::LeftButton, Qt::LeftButton);
    mouseEvent(spin, QEvent::MouseButtonRelease, down.center(), Qt::LeftButton, Qt::NoButton);
    check(close(spin->property("value").toDouble(), initial), "down arrow did not decrement");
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
    check(list->count() == 0, "scene should open empty");
    check(!window.findChild<QPushButton *>("import") && !window.findChild<QPushButton *>("example"),
          "obsolete actions still in UI");
    const auto library = window.findChildren<QPushButton *>("library");
    check(library.size() == 4, "incomplete library");
    library[0]->click();
    spinArrows(control<QDoubleSpinBox>(window, "width"));
    library[2]->click();

    const QImage original = sceneImage(view);
    std::set<int> edgeAlpha;
    size_t smoothed = 0;
    for (int y = 0; y < original.height(); ++y)
        for (int x = 0; x < original.width(); ++x)
        {
            const int alpha = qAlpha(original.pixel(x, y));
            if (alpha > 0 && alpha < 255)
            {
                ++smoothed;
                edgeAlpha.insert(alpha);
            }
        }
    check(smoothed > 100 && edgeAlpha.size() >= 10, "polygon edge lacks high-quality subpixel coverage");

    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto originalCenter = scene->getObject(1)->getCenter();
    const auto camera = ManagerSolution::getManager<CameraManager>();
    const auto originalCamera = camera->pose().position;
    const auto originalLight = scene->light().position;
    auto viewport = view->viewport();
    const QPoint start = viewport->rect().center();
    const QPoint end = start + QPoint(-46, 22);
    mouseEvent(viewport, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
    mouseEvent(viewport, QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton);
    mouseEvent(viewport, QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
    QTimer::singleShot(40, &ready, &QEventLoop::quit);
    ready.exec();
    check(sceneImage(view) != original, "drag did not redraw the composition");
    auto movedCenter = originalCenter;
    auto origin = Vertex{};
    movedCenter.transform(scene->compositionTransform());
    origin.transform(scene->compositionTransform());
    check(origin == Vertex{} && movedCenter.calculateDistance(originalCenter) > 0.1 &&
          close(movedCenter.calculateDistance(origin), originalCenter.calculateDistance(origin)),
          "mouse rotation is not around the origin");
    check(scene->getObject(1)->getCenter() == originalCenter &&
          camera->pose().position == originalCamera && scene->light().position == originalLight,
          "drag changed a model's local placement, camera or light");

    check(!window.findChild<QComboBox *>(), "material dropdown still exists");
    const auto faces = control<QSpinBox>(window, "faceCount");
    spinArrows(faces);
    check(faces->value() == 5 && faces->minimum() == 4 && faces->maximum() == 33, "pyramid face count range");
    faces->setValue(8);
    const auto roughness = control<QDoubleSpinBox>(window, "roughness");
    roughness->setValue(0.16);
    const auto current = std::dynamic_pointer_cast<PrimitiveModel>(scene->getObject(1));
    check(close(current->settings().material.roughness, 0.16), "roughness needs additional apply click");
    check(current->settings().sides == 4 && faces->value() == 8,
          "roughness preview applied or lost unrelated draft geometry");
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
    const auto pyramid = std::dynamic_pointer_cast<PrimitiveModel>(scene->getObject(1));
    check(pyramid->settings().sides == 7 && mesh(pyramid)->faces().size() == 8,
          "pyramid editor did not rebuild the base");

    library[3]->click();
    check(list->count() == 3 && !library[0]->isEnabled(), "figure cap in UI");
    check(faces->value() == 8 && faces->minimum() == 5 && faces->maximum() == 34, "prism face count range");
    spinArrows(faces);
    faces->setValue(13);
    roughness->setValue(0.31);
    apply("applyObject");
    const auto prism = std::dynamic_pointer_cast<PrimitiveModel>(scene->getObject(2));
    check(prism && prism->settings().sides == 11 && mesh(prism)->faces().size() == 13 &&
          close(prism->settings().material.roughness, 0.31), "prism base or roughness not applied");

    const auto sample = qgetenv("CONSTRUCT3D_SCREENSHOT");
    if (!sample.isEmpty())
        check(window.grab().save(QString::fromUtf8(sample)), "cannot save screenshot");

    control<QCheckBox>(window, "wireframe")->setChecked(true);
    check(view->viewportUpdateMode() == QGraphicsView::FullViewportUpdate, "partial wireframe viewport repaint");
    const auto frames = view->scene()->items();
    check(frames.size() == 1, "wireframe is not presented as one frame");
    auto staticFrame = sceneImage(view);
    mouseEvent(viewport, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
    for (int step = 1; step <= 8; ++step)
    {
        mouseEvent(viewport, QEvent::MouseMove, start + QPoint(step * 9, step * 6), Qt::NoButton, Qt::LeftButton);
        QTimer::singleShot(40, &ready, &QEventLoop::quit);
        ready.exec();
        const auto frame = sceneImage(view);
        check(frame != staticFrame && view->scene()->items() == frames, "wireframe update did not replace frame in place");
        size_t strokePixels = 0;
        for (int y = 0; y < frame.height(); ++y)
            for (int x = 0; x < frame.width(); ++x)
            {
                const auto color = frame.pixel(x, y);
                if (qAlpha(color) >= 100)
                {
                    // Antialiasing and premultiplied-alpha conversion can round the stroke color.
                    check(std::abs(qRed(color) - 131) <= 8 && std::abs(qGreen(color) - 223) <= 8 &&
                          std::abs(qBlue(color) - 213) <= 8, "unrelated pixels in rotating wireframe");
                    ++strokePixels;
                }
            }
        check(strokePixels > 200, "wireframe toggle has no effect");
        staticFrame = frame;
    }
    mouseEvent(viewport, QEvent::MouseButtonRelease, start + QPoint(72, 48), Qt::LeftButton, Qt::NoButton);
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
    auto resetCenter = originalCenter;
    resetCenter.transform(scene->compositionTransform());
    check(resetCenter == originalCenter, "clear does not reset composition rotation");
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
        defaultMaterials();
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
