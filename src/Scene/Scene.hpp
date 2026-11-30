#pragma once

#include <memory>
#include <vector>
#include "BaseObject.hpp"
#include "SurfaceMaterial.hpp"

class Scene
{
    public:
        static std::shared_ptr<Scene> getInstance();

        Scene(const Scene &other) = delete;
        Scene(Scene &&other) = delete;
        Scene &operator=(const Scene &other) = delete;
        Scene &operator=(Scene &&other) = delete;
        ~Scene() = default;

        std::shared_ptr<BaseObject> getObject(size_t id);
        const std::vector<std::shared_ptr<BaseObject>>& getObjects() const;

        size_t addObject(std::shared_ptr<BaseObject> object);
        void removeObject(size_t id);
        void clear();
        void replaceObject(size_t id, std::shared_ptr<BaseObject> object);
        const PointLight &light() const noexcept { return m_light; }
        void setLight(const PointLight &light);
        const Transform &compositionTransform() const noexcept { return m_composition; }
        void rotateComposition(double pitch, double yaw);

    private:
        Scene() = default;
        PointLight m_light;
        Transform m_composition = Transform::identity();
        std::vector<std::shared_ptr<BaseObject>> m_objects;
};