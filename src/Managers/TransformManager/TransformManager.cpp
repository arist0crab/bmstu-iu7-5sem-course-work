#include "TransformManager.hpp"
#include "ManagerSolution.hpp"
#include "SceneManager.hpp"
#include "TransformVisitor.hpp"


void TransformManager::moveObject(size_t id, double dx, double dy, double dz)
{
    auto sceneManager = ManagerSolution::getManager<SceneManager>();
    auto object = sceneManager->getObject(id);

    if (object)
    {
        auto transform = Transform::translation(dx, dy, dz);
        auto visitor = std::make_shared<TransformVisitor>(transform);
        object->accept(visitor);
    }
}

void TransformManager::scaleObject(size_t id, double kx, double ky, double kz)
{
    auto sceneManager = ManagerSolution::getManager<SceneManager>();
    auto object = sceneManager->getObject(id);
    if (object)
    {
        const auto center = object->getCenter();
        const auto pivot = Transform::translation(-center.X(), -center.Y(), -center.Z());
        const auto transform = pivot * Transform::scale(kx, ky, kz) * Transform::translation(center);
        auto visitor = std::make_shared<TransformVisitor>(transform);
        object->accept(visitor);
    }
}

void TransformManager::rotateObject(size_t id, double ax, double ay, double az)
{
    auto sceneManager = ManagerSolution::getManager<SceneManager>();
    auto object = sceneManager->getObject(id);
    if (object)
    {
        const auto center = object->getCenter();
        const auto pivot = Transform::translation(-center.X(), -center.Y(), -center.Z());
        const auto transform = pivot * Transform::rotate(ax, ay, az) * Transform::translation(center);
        auto visitor = std::make_shared<TransformVisitor>(transform);
        object->accept(visitor);
    }
}