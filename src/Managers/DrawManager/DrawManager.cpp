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
    visitor->setCamera(camera->getImplementation());
    visitor->setDrawer(m_drawer);
    const auto scene = ManagerSolution::getManager<SceneManager>();
    visitor->setCompositionTransform(scene->compositionTransform());
    scene->accept(visitor);
}

void DrawManager::drawScene()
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
    // Bound the extra samples on large displays while retaining a shared Z-buffer.
    const double scale = std::clamp(std::sqrt(12'000'000.0 / (width * height)), 1.0, 2.0);
    auto visitor = std::make_shared<DrawSurfaceVisitor>(std::lround(width * scale),
                                                        std::lround(height * scale), scene->light());
    draw(visitor);
    m_drawer->present(visitor->frame());
}
