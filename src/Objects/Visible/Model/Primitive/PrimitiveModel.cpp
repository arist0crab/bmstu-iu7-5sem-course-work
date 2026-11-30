#include "PrimitiveModel.hpp"
#include "BaseVisitor.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>
#include <stdexcept>

namespace
{
constexpr double radians = std::numbers::pi / 180.0;

void checkRange(double value, double minimum, double maximum)
{
    if (!std::isfinite(value) || value < minimum || value > maximum)
        throw std::invalid_argument("Параметр фигуры вне допустимого диапазона.");
}

void addRing(SurfaceStructure &mesh, int count, double width, double depth,
             double y, const Vertex &offset, double phase = 0)
{
    for (int i = 0; i < count; ++i)
    {
        const double angle = phase + 2 * std::numbers::pi * i / count;
        mesh.addVertex(Vertex(offset.X() + width * std::cos(angle), y, offset.Z() + depth * std::sin(angle)));
    }
}

void addRectangle(SurfaceStructure &mesh, double halfWidth, double halfDepth, double y)
{
    mesh.addVertex(Vertex(-halfWidth, y, -halfDepth));
    mesh.addVertex(Vertex(halfWidth, y, -halfDepth));
    mesh.addVertex(Vertex(halfWidth, y, halfDepth));
    mesh.addVertex(Vertex(-halfWidth, y, halfDepth));
}

void addFaces(SurfaceStructure &mesh, size_t sides, bool pyramid)
{
    SurfaceStructure::Face bottom, top;
    for (size_t i = 0; i < sides; ++i)
    {
        const size_t next = (i + 1) % sides;
        bottom.push_back(i);
        top.push_back(2 * sides - i - 1);
        if (pyramid)
            mesh.addFace({next, i, sides});
        else
            mesh.addFace({next, i, sides + i, sides + next});
    }
    mesh.addFace(std::move(bottom));
    if (!pyramid)
        mesh.addFace(std::move(top));

    std::set<std::pair<size_t, size_t>> edges;
    for (const auto &face : mesh.faces())
        for (size_t i = 0; i < face.size(); ++i)
        {
            const auto [a, b] = std::minmax(face[i], face[(i + 1) % face.size()]);
            if (edges.emplace(a, b).second)
                mesh.addEdge(Edge(a, b));
        }
}
}

SurfaceStructure::SurfaceStructure(SurfaceMaterial material) : m_material(material) {}

void SurfaceStructure::addFace(Face face)
{
    if (face.size() < 3 || std::any_of(face.begin(), face.end(),
                                     [this](size_t index) { return index >= m_vertices.size(); }))
        throw std::invalid_argument("Некорректная грань многогранника.");
    m_faces.push_back(std::move(face));
}

PrimitiveModel::PrimitiveModel(PrimitiveSettings settings, std::shared_ptr<SurfaceStructure> structure)
    : BaseModel(std::move(structure)), m_settings(settings) {}

void PrimitiveModel::accept(std::shared_ptr<BaseVisitor> visitor)
{
    visitor->visit(static_cast<SurfaceStructure &>(*m_structure));
}

void PrimitiveModel::setCenter(const Vertex &center) noexcept
{
    BaseModel::setCenter(center);
    m_settings.position = center;
}

std::shared_ptr<PrimitiveModel> PrimitiveBuilder::build(const PrimitiveSettings &s)
{
    checkRange(s.width, 0.2, 20);
    checkRange(s.material.roughness, 0.05, 1);
    for (auto channel : s.material.reflection)
        checkRange(channel, 0, 1);
    for (double component : {s.position.X(), s.position.Y(), s.position.Z(),
                             s.rotation.X(), s.rotation.Y(), s.rotation.Z()})
        checkRange(component, -10000, 10000);

    auto mesh = std::make_shared<SurfaceStructure>(s.material);
    const bool pyramid = s.kind == PrimitiveKind::Pyramid;
    const bool prism = s.kind == PrimitiveKind::Prism;
    const bool cube = s.kind == PrimitiveKind::Cube;
    const double width = s.width / 2;
    double height = cube ? s.width : s.height;
    if (pyramid && s.pyramidByAngle)
    {
        checkRange(s.slope, 15, 85);
        height = width * std::tan(s.slope * radians);
    }
    else
        checkRange(height, 0.2, 20);

    if (pyramid || prism)
        checkRange(s.sides, 3, 32);
    const size_t sides = pyramid || prism ? static_cast<size_t>(s.sides) : 4;
    if (prism)
    {
        checkRange(s.slope, 35, 90);
        const double halfShift = s.slope == 90 ? 0 : height / (2 * std::tan(s.slope * radians));
        // Offset perpendicular to the first base edge, whose face defines the slope.
        const double direction = std::numbers::pi / s.sides;
        const Vertex offset(halfShift * std::cos(direction), 0, halfShift * std::sin(direction));
        addRing(*mesh, s.sides, width, width, -height / 2, Vertex{} - offset);
        addRing(*mesh, s.sides, width, width,  height / 2, offset);
    }
    else if (pyramid)
    {
        // Width is twice the apothem. For four sides this keeps the original square and angle.
        const double halfSector = std::numbers::pi / s.sides;
        const double radius = width / std::cos(halfSector);
        addRing(*mesh, s.sides, radius, radius, -height / 2, Vertex{}, halfSector - std::numbers::pi);
        mesh->addVertex(Vertex(0, height / 2, 0));
    }
    else
    {
        if (!cube)
            checkRange(s.depth, 0.2, 20);
        const double depth = cube ? width : s.depth / 2;
        addRectangle(*mesh, width, depth, -height / 2);
        addRectangle(*mesh, width, depth, height / 2);
    }
    addFaces(*mesh, sides, pyramid);
    mesh->transform(Transform::rotate(s.rotation.X() * radians, s.rotation.Y() * radians,
                                      s.rotation.Z() * radians));
    mesh->setCenter(s.position);
    return std::make_shared<PrimitiveModel>(s, std::move(mesh));
}

void BaseVisitor::visit(SurfaceStructure &structure) const
{
    visit(static_cast<BaseStructure &>(structure));
}
