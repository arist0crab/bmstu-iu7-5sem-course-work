#include "SceneManager.hpp"
#include "SceneException.hpp"
#include "ManagerSolution.hpp"
#include "CameraManager.hpp"


SceneManager::SceneManager()
{
    m_scene = Scene::getInstance();
}

std::shared_ptr<BaseObject> SceneManager::getObject(size_t id) const
{
    auto obj = m_scene->getObject(id);
    if (!obj)
        throw SceneObjectNotFoundException();
    return obj;
}

std::vector<std::shared_ptr<BaseObject>> SceneManager::getObjects() const
{
    return m_scene->getObjects();
}

void SceneManager::addObject(std::shared_ptr<BaseObject> object)
{
    if (!object || !object->isVisible() || object->isComposite())
        throw SceneInvalidOperationException("В сцену можно добавить только отдельную модель.");
    m_scene->addObject(object);
}

void SceneManager::removeObject(size_t id)
{
    auto obj = m_scene->getObject(id);
    if (!obj)
        throw SceneObjectNotFoundException();
    m_scene->removeObject(id);
}

Vertex SceneManager::getCenter(size_t id) const
{
    auto obj = m_scene->getObject(id);
    
    if (!obj)
        throw SceneObjectNotFoundException();

    return obj->getCenter();
}

void SceneManager::compose(std::vector<size_t> ids)
{
    if (ids.empty())
        throw SceneInvalidOperationException("Выберите фигуры для композиции.");
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    if (ids.size() == 1)
    {
        getObject(ids.front());
        return;
    }

    auto group = std::make_shared<Composite>();
    for (auto id : ids)
        group->add(getObject(id));
    m_scene->replaceObject(ids.front(), group);
    for (auto it = ids.rbegin(); it != ids.rend() - 1; ++it)
        m_scene->removeObject(*it);
}

void SceneManager::setCenter(size_t id, const Vertex &center)
{
    auto obj = m_scene->getObject(id);

    if (!obj)
        throw SceneObjectNotFoundException();

    obj->setCenter(center);
}

void SceneManager::toSurface(size_t id)
{
    if (!std::dynamic_pointer_cast<PrimitiveModel>(getObject(id)))
        throw SceneInvalidOperationException("Для каркаса без граней закраска недоступна.");
}

void SceneManager::accept(std::shared_ptr<BaseVisitor> visitor)
{
    if (!visitor)
        throw SceneInvalidOperationException("Cannot accept null visitor");

    for (auto &obj : m_scene->getObjects())
        obj->accept(visitor);
}

void SceneManager::initScene()
{
    auto cameraManager = ManagerSolution::getManager<CameraManager>();
    cameraManager->addDefaultCamera();
}

void SceneManager::clear()
{
	m_scene->clear();
}
void SceneManager::addPrimitive(const PrimitiveSettings &settings)
{
    addObject(PrimitiveBuilder::build(settings));
}

void SceneManager::updatePrimitive(size_t id, const PrimitiveSettings &settings)
{
    if (!std::dynamic_pointer_cast<PrimitiveModel>(getObject(id)))
        throw SceneInvalidOperationException("Параметры примитива недоступны для этой модели.");
    m_scene->replaceObject(id, PrimitiveBuilder::build(settings));
}
