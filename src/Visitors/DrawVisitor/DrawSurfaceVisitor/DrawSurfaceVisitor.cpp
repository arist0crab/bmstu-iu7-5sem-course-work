#include "DrawSurfaceVisitor.hpp"
#include "DrawCarcassVisitor.hpp"
#include "PrimitiveModel.hpp"

#include <algorithm>
#include <cmath>

namespace
{
Vertex scaled(const Vertex &v, double k)
{
    return Vertex(v.X() * k, v.Y() * k, v.Z() * k);
}

class NormalTransform
{
public:
    explicit NormalTransform(const Transform &model)
    {
        const Vertex x(model(0, 0), model(0, 1), model(0, 2));
        const Vertex y(model(1, 0), model(1, 1), model(1, 2));
        const Vertex z(model(2, 0), model(2, 1), model(2, 2));
        // Cofactor rows give the inverse transpose up to a scalar.
        m_rows = {y.cross(z), z.cross(x), x.cross(y)};
        m_sign = x.dot(m_rows[0]) < 0 ? -1 : 1;
    }

    Vertex apply(const Vertex &normal) const
    {
        return scaled(scaled(m_rows[0], normal.X()) + scaled(m_rows[1], normal.Y()) +
                      scaled(m_rows[2], normal.Z()), m_sign).normalize();
    }

private:
    std::array<Vertex, 3> m_rows;
    double m_sign;
};

Spectrum illuminate(const PointLight &light, const SurfaceMaterial &material,
                    const Vertex &point, const Vertex &normal)
{
    const Vertex toLight = light.position - point;
    const double lambert = std::max(0.0, normal.dot(toLight.normalize()));
    const double diffuse = lambert * pointLightStrength(light, toLight.dot(toLight));
    Spectrum color;
    for (size_t i = 0; i < color.size(); ++i)
        color[i] = material.reflection[i] * (0.24 + light.spectrum[i] * diffuse);
    return color;
}
}

DrawSurfaceVisitor::DrawSurfaceVisitor(int width, int height, PointLight light)
    : m_light(light), m_frame(width, height) {}

void DrawSurfaceVisitor::visit(BaseStructure &structure) const
{
    DrawCarcassVisitor wire;
    wire.setCamera(m_camera);
    wire.setDrawer(m_drawer);
    wire.setCompositionTransform(m_composition);
    wire.visit(structure);
}

void DrawSurfaceVisitor::visit(SurfaceStructure &structure) const
{
    if (!m_camera || m_frame.width() <= 0 || m_frame.height() <= 0)
        return;

    const auto &local = structure.localVertices();
    auto world = structure.getVertices();
    for (auto &point : world)
        point.transform(m_composition);
    const auto &faces = structure.faces();
    const NormalTransform transformNormals(structure.getLocalTransform() * m_composition);

    const auto eye = m_camera->getPosition();
    const auto projection = m_camera->getViewMatrix() *
        m_camera->getProjectionMatrix(static_cast<double>(m_frame.width()) / m_frame.height());
    std::vector<Vertex> clipPositions = world;
    for (auto &position : clipPositions)
        position.transform(projection);

    std::vector<ClipVertex> polygon;
    const auto &material = structure.material();
    // Geometry keeps its sharp edges. Only the specular lobe changes with roughness.
    const double roughness = material.roughness;
    const auto exponent = std::clamp(2 / (roughness * roughness) - 2, 1.0, 160.0);
    const auto strength = 1.65 * (1 - roughness) * (1 - roughness);
    for (const auto &face : faces)
    {
        const auto localNormal = (local[face[1]] - local[face[0]])
                                 .cross(local[face[2]] - local[face[0]]).normalize();
        const auto faceNormal = transformNormals.apply(localNormal);
        if (faceNormal.dot(eye - world[face.front()]) <= 0)
            continue;
        polygon.clear();
        for (auto index : face)
        {
            polygon.push_back({clipPositions[index],
                               illuminate(m_light, material, world[index], faceNormal), world[index]});
        }
        const SpecularLighting gloss{m_light, eye, faceNormal, exponent, strength};
        m_frame.fill(polygon, strength > EPS && m_light.intensity > 0 ? &gloss : nullptr);
    }
}
