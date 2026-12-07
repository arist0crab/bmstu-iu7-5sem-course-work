#include "DrawManager.hpp"
#include "DrawSurfaceVisitor.hpp"

#include <QElapsedTimer>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace
{
class CountGeometry final : public BaseVisitor
{
public:
    void visit(BaseCameraImplementation &) const override {}
    void visit(BaseStructure &) const override { ++objects; }

    void visit(SurfaceStructure &structure) const override
    {
        ++objects;
        faces += structure.faces().size();
    }

    mutable size_t objects = 0;
    mutable size_t faces = 0;
};

std::optional<CubeProjection> measureCube(const SceneManager &scene,
                                          const BaseCameraImplementation &camera,
                                          FrameSize viewport)
{
    const auto objects = scene.getObjects();
    if (objects.size() != 1)
        return std::nullopt;

    const auto cube = std::dynamic_pointer_cast<PrimitiveModel>(objects.front());
    if (!cube || cube->settings().kind != PrimitiveKind::Cube)
        return std::nullopt;

    const auto structure = std::dynamic_pointer_cast<SurfaceStructure>(cube->getStructure());
    auto vertices = structure->getVertices();
    const auto projection = scene.compositionTransform() * camera.getViewMatrix() *
                            camera.getProjectionMatrix(static_cast<double>(viewport.width) / viewport.height);
    double left = viewport.width, right = 0;
    double top = viewport.height, bottom = 0;
    for (auto &point : vertices)
    {
        point.transform(projection);
        auto samePoint = point;
        if (!RasterFrame::clipLine(point, samePoint))
            return std::nullopt;

        point.setX((1 + point.X() / point.W()) * viewport.width / 2);
        point.setY((1 - point.Y() / point.W()) * viewport.height / 2);
        left = std::min(left, point.X());
        right = std::max(right, point.X());
        top = std::min(top, point.Y());
        bottom = std::max(bottom, point.Y());
    }

    // For an unclipped convex cube the front and back faces each cover the silhouette once.
    double sum = 0;
    for (const auto &face : structure->faces())
    {
        double twiceArea = 0;
        for (size_t i = 0; i < face.size(); ++i)
        {
            const auto &a = vertices[face[i]];
            const auto &b = vertices[face[(i + 1) % face.size()]];
            twiceArea += a.X() * b.Y() - a.Y() * b.X();
        }
        sum += std::abs(twiceArea);
    }
    const double viewportArea = static_cast<double>(viewport.width) * viewport.height;
    return CubeProjection{right - left, bottom - top, sum / (4 * viewportArea)};
}
}

void DrawManager::setDrawer(std::shared_ptr<BaseDrawer> drawer)
{
    m_drawer = std::move(drawer);
}

bool DrawManager::buildFrame(const std::shared_ptr<DrawVisitor> &visitor,
                             const std::shared_ptr<BaseDrawer> &drawer)
{
    const auto camera = ManagerSolution::getManager<CameraManager>()->getActiveCamera();
    if (!drawer || !visitor || !camera)
        return false;

    const auto implementation = camera->getImplementation();
    drawer->clear();
    visitor->setCamera(implementation);
    visitor->setDrawer(drawer);
    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto &composition = scene->compositionTransform();
    visitor->setCompositionTransform(composition);

    const double width = drawer->getWidth();
    const double height = drawer->getHeight();
    if (implementation && width > 0 && height > 0)
    {
        drawer->setCoordinateProjection(composition * implementation->getViewMatrix() *
                                          implementation->getProjectionMatrix(width / height));
    }
    scene->accept(visitor);
    visitor->presentFrame();
    return true;
}

void DrawManager::draw(std::shared_ptr<DrawVisitor> visitor)
{
    if (buildFrame(visitor, m_drawer))
        m_drawer->displayPreparedFrame();
}

FrameSize DrawManager::bufferSize(FrameSize viewport, bool interactive) const
{
    if (m_wireframe)
        return viewport;

    // Keep dragging responsive. Use more samples when the composition comes to rest.
    const auto sampleLimit = interactive ? 2.0 : 4.0;
    const auto area = static_cast<double>(viewport.width) * viewport.height;
    const double scale = std::clamp(std::sqrt(16'000'000.0 / area), 1.0, sampleLimit);
    return {static_cast<int>(std::lround(viewport.width * scale)),
            static_cast<int>(std::lround(viewport.height * scale))};
}

std::shared_ptr<DrawVisitor> DrawManager::makeVisitor(FrameSize buffer) const
{
    if (m_wireframe)
        return std::make_shared<DrawCarcassVisitor>();

    const auto scene = ManagerSolution::getManager<SceneManager>();
    return std::make_shared<DrawSurfaceVisitor>(buffer.width, buffer.height, scene->light());
}

void DrawManager::drawScene(bool interactive)
{
    if (!m_drawer || !m_drawer->getWidth() || !m_drawer->getHeight() ||
        !ManagerSolution::getManager<CameraManager>()->getActiveCamera())
        return;

    const FrameSize viewport{static_cast<int>(m_drawer->getWidth()), static_cast<int>(m_drawer->getHeight())};
    draw(makeVisitor(bufferSize(viewport, interactive)));
}

FrameMeasurements DrawManager::measureScene(bool interactive)
{
    return measureFrames(m_drawer, interactive, false);
}

FrameMeasurements DrawManager::measureResolution(const std::shared_ptr<BaseDrawer> &target)
{
    return measureFrames(target, false, true);
}

FrameMeasurements DrawManager::measureFrames(const std::shared_ptr<BaseDrawer> &drawer,
                                             bool interactive, bool fixedResolution)
{
    const auto camera = ManagerSolution::getManager<CameraManager>()->getActiveCamera();
    const auto implementation = camera ? camera->getImplementation() : nullptr;
    if (!drawer || !drawer->getWidth() || !drawer->getHeight() || !implementation)
        throw std::runtime_error("Область просмотра или камера недоступна.");

    const FrameSize viewport{static_cast<int>(drawer->getWidth()), static_cast<int>(drawer->getHeight())};
    const FrameSize buffer = fixedResolution ? viewport : bufferSize(viewport, interactive);
    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto counts = std::make_shared<CountGeometry>();
    scene->accept(counts);

    FrameMeasurements measurements{buffer, viewport, m_wireframe, counts->objects, counts->faces,
                                   measureCube(*scene, *implementation, viewport), {}};

    // A fixed-resolution test reserves its color and depth buffers before any warm-up.
    const auto reusableVisitor = fixedResolution ? makeVisitor(buffer) : nullptr;
    constexpr int warmupCount = 10;
    for (int repeat = -warmupCount; repeat < static_cast<int>(measurements.nanoseconds.size()); ++repeat)
    {
        QElapsedTimer timer;
        if (repeat >= 0)
            timer.start();
        const auto visitor = reusableVisitor ? reusableVisitor : makeVisitor(buffer);
        if (reusableVisitor)
            visitor->clearFrame();
        if (!buildFrame(visitor, drawer))
            throw std::runtime_error("Не удалось построить кадр для замера.");
        if (repeat >= 0)
            measurements.nanoseconds[repeat] = timer.nsecsElapsed();
        drawer->discardPreparedFrame();
    }
    return measurements;
}
