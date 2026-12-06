#include "DrawManager.hpp"
#include "DrawSurfaceVisitor.hpp"

#include <algorithm>
#include <cmath>

void DrawManager::setDrawer(std::shared_ptr<BaseDrawer> drawer)
{
    m_drawer = std::move(drawer);
}

void DrawManager::draw(std::shared_ptr<DrawVisitor> visitor)
{
    const auto camera = ManagerSolution::getManager<CameraManager>()->getActiveCamera();
    if (!m_drawer || !visitor || !camera)
        return;
    m_drawer->clear();
    const auto implementation = camera->getImplementation();
    visitor->setCamera(implementation);
    visitor->setDrawer(m_drawer);
    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto &composition = scene->compositionTransform();
    visitor->setCompositionTransform(composition);

    const double width = m_drawer->getWidth();
    const double height = m_drawer->getHeight();
    if (implementation && width > 0 && height > 0)
    {
        m_drawer->setCoordinateProjection(composition * implementation->getViewMatrix() *
                                          implementation->getProjectionMatrix(width / height));
    }
    scene->accept(visitor);
    visitor->presentFrame();
}

void DrawManager::drawScene(bool interactive)
{
    if (!m_drawer || !m_drawer->getWidth() || !m_drawer->getHeight() ||
        !ManagerSolution::getManager<CameraManager>()->getActiveCamera())
        return;
    if (m_wireframe)
    {
        draw(std::make_shared<DrawCarcassVisitor>());
        return;
    }
    const auto scene = ManagerSolution::getManager<SceneManager>();
    const auto width = m_drawer->getWidth(), height = m_drawer->getHeight();
    // Keep dragging responsive. Use more samples when the composition comes to rest.
    const auto sampleLimit = interactive ? 2.0 : 4.0;
    const double scale = std::clamp(std::sqrt(16'000'000.0 / (width * height)), 1.0, sampleLimit);
    draw(std::make_shared<DrawSurfaceVisitor>(std::lround(width * scale),
                                             std::lround(height * scale), scene->light()));
}
