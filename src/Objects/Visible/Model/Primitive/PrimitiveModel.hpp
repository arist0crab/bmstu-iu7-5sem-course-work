#pragma once

#include "BaseModel.hpp"
#include "ListStructure.hpp"
#include "SurfaceMaterial.hpp"

enum class PrimitiveKind { Cube, Box, Pyramid, Prism };

struct PrimitiveSettings
{
    PrimitiveKind kind = PrimitiveKind::Cube;
    double width = 2.8;
    double height = 2.8;
    double depth = 2.8;
    int sides = 6;
    double slope = 60;
    bool pyramidByAngle = false;
    Vertex position;
    Vertex rotation; // degrees
    SurfaceMaterial material;
};

class SurfaceStructure final : public ListStructure
{
public:
    using Face = std::vector<size_t>;

    explicit SurfaceStructure(SurfaceMaterial material);
    void addFace(Face face);
    const std::vector<Face> &faces() const noexcept { return m_faces; }
    const SurfaceMaterial &material() const noexcept { return m_material; }
    const std::vector<Vertex> &localVertices() const noexcept { return m_vertices; }

private:
    std::vector<Face> m_faces;
    SurfaceMaterial m_material;
};

class PrimitiveModel final : public BaseModel
{
public:
    PrimitiveModel(PrimitiveSettings settings, std::shared_ptr<SurfaceStructure> structure);
    const PrimitiveSettings &settings() const noexcept { return m_settings; }
    void accept(std::shared_ptr<BaseVisitor> visitor) override;
    void setCenter(const Vertex &center) noexcept override;

private:
    PrimitiveSettings m_settings;
};

class PrimitiveBuilder
{
public:
    static std::shared_ptr<PrimitiveModel> build(const PrimitiveSettings &settings);
};
