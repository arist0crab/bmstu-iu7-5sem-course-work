#include "Scene.hpp"
#include "SceneException.hpp"
#include <stdexcept>

std::shared_ptr<Scene> Scene::getInstance()
{
    static auto instance = std::shared_ptr<Scene>(new Scene());
    return instance;
}

size_t Scene::addObject(std::shared_ptr<BaseObject> object)
{
    if (!object || !object->isVisible())
        throw SceneInvalidOperationException("Добавить можно только видимую фигуру.");
    size_t count = object->figureCount();
    for (const auto &existing : m_objects)
        count += existing->figureCount();
    if (count > 3)
        throw SceneInvalidOperationException("В сцене может быть не более трёх фигур.");
    m_objects.push_back(std::move(object));
    return m_objects.size() - 1;
}

std::shared_ptr<BaseObject> Scene::getObject(size_t id)
{
    return (id < m_objects.size()) ? m_objects[id] : nullptr;
}

void Scene::removeObject(size_t id)
{
    if (id < m_objects.size())
        m_objects.erase(m_objects.begin() + id);
}

void Scene::clear()
{
    m_objects.clear();
    m_composition = Transform::identity();
}

const std::vector<std::shared_ptr<BaseObject>>& Scene::getObjects() const
{
    return m_objects;
}
void Scene::replaceObject(size_t id, std::shared_ptr<BaseObject> object)
{
    m_objects.at(id) = std::move(object);
}

void Scene::setLight(const PointLight &light)
{
    for (double channel : light.spectrum)
        if (!std::isfinite(channel) || channel < 0 || channel > 1)
            throw std::invalid_argument("Компоненты спектра должны быть в диапазоне 0–1.");
    if (!std::isfinite(light.intensity) || light.intensity < 0 || light.intensity > 4)
        throw std::invalid_argument("Интенсивность света должна быть в диапазоне 0–4.");
    for (double value : {light.position.X(), light.position.Y(), light.position.Z()})
        if (!std::isfinite(value) || std::abs(value) > 10000)
            throw std::invalid_argument("Недопустимые координаты источника света.");
    m_light = light;
}

void Scene::rotateComposition(double pitch, double yaw)
{
    if (!std::isfinite(pitch) || !std::isfinite(yaw))
        throw std::invalid_argument("Недопустимый угол поворота сцены.");
    m_composition *= Transform::rotate(pitch, yaw, 0);
}
