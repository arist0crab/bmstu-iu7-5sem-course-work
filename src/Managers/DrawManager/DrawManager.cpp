#include "DrawManager.hpp"
#include "DrawSurfaceVisitor.hpp"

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
    ManagerSolution::getManager<SceneManager>()->accept(visitor);
}

void DrawManager::drawScene()
{
    if (!m_drawer || !m_drawer->getWidth() || !m_drawer->getHeight())
        return;
    if (m_wireframe)
    {
        draw(std::make_shared<DrawCarcassVisitor>());
        return;
    }
    const auto scene = ManagerSolution::getManager<SceneManager>();
    auto visitor = std::make_shared<DrawSurfaceVisitor>(m_drawer->getWidth(), m_drawer->getHeight(),
                                                        scene->light());
    draw(visitor);
    m_drawer->present(visitor->frame());
}
