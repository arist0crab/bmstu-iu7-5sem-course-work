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
                    const Vertex &point, const Vertex &normal, const Vertex &eye)
{
    const Vertex toLight = light.position - point;
    const Vertex l = toLight.normalize();
    const double lambert = std::max(0.0, normal.dot(l));
    const double strength = light.intensity / (1 + 0.009 * toLight.dot(toLight));
    const double diffuse = 0.98 * lambert;
    double specular = 0;
    if (lambert > 0 && material.finish != SurfaceFinish::Matte)
    {
        const Vertex reflected = scaled(normal, 2 * lambert) - l;
        const double alignment = std::max(0.0, reflected.dot((eye - point).normalize()));
        const bool glossy = material.finish == SurfaceFinish::Glossy;
        specular = (glossy ? 0.85 : 0.3) * std::pow(alignment, glossy ? 26 : 12);
    }

    Spectrum color;
    for (size_t i = 0; i < color.size(); ++i)
        color[i] = 0.24 * material.reflection[i] +
                   light.spectrum[i] * strength * (diffuse * material.reflection[i] + specular);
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
    wire.visit(structure);
}

void DrawSurfaceVisitor::visit(SurfaceStructure &structure) const
{
    if (!m_camera || m_frame.width() <= 0 || m_frame.height() <= 0)
        return;

    const auto &local = structure.localVertices();
    const auto world = structure.getVertices();
    const auto &faces = structure.faces();
    std::vector<Vertex> vertexNormals(local.size());
    std::vector<Vertex> faceNormals;
    faceNormals.reserve(faces.size());
    const NormalTransform transformNormals(structure.getLocalTransform());

    for (const auto &face : faces)
    {
        const Vertex normal = (local[face[1]] - local[face[0]])
                             .cross(local[face[2]] - local[face[0]]).normalize();
        faceNormals.push_back(transformNormals.apply(normal));
        for (const auto index : face)
            vertexNormals[index] += normal;
    }

    const auto eye = m_camera->getPosition();
    const auto projection = m_camera->getViewMatrix() *
        m_camera->getProjectionMatrix(static_cast<double>(m_frame.width()) / m_frame.height());
    std::vector<Vertex> clipPositions = world;
    for (auto &position : clipPositions)
        position.transform(projection);

    std::vector<ClipVertex> polygon;
    const auto &material = structure.material();
    // Satin and matte retain sharp edges. Glossy averages the incident face normals.
    const bool smooth = material.finish == SurfaceFinish::Glossy;
    for (size_t i = 0; i < faces.size(); ++i)
    {
        const auto &face = faces[i];
        const auto &faceNormal = faceNormals[i];
        if (faceNormal.dot(eye - world[face.front()]) <= 0)
            continue;
        polygon.clear();
        for (auto index : face)
        {
            const Vertex normal = smooth ? transformNormals.apply(vertexNormals[index]) : faceNormal;
            polygon.push_back({clipPositions[index],
                               illuminate(m_light, material, world[index], normal, eye)});
        }
        m_frame.fill(polygon);
    }
}
