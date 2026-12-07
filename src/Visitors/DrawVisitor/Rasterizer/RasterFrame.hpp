#pragma once

#include <cstdint>
#include <vector>
#include "SurfaceMaterial.hpp"

struct ClipVertex
{
    Vertex position;
    Spectrum color{};
    Vertex worldPosition;
};

struct SpecularLighting
{
    PointLight light;
    Vertex eye;
    Vertex normal;
    double exponent;
    double strength;

    double sample(const Vertex &point) const;
};

class RasterFrame
{
public:
    RasterFrame(int width, int height);
    static bool clipLine(Vertex &a, Vertex &b);

    void clear();
    void fill(const std::vector<ClipVertex> &polygon, const SpecularLighting *gloss = nullptr);
    int width() const noexcept { return m_width; }
    int height() const noexcept { return m_height; }
    const std::vector<std::uint32_t> &pixels() const noexcept { return m_pixels; }

private:
    void triangle(const ClipVertex &a, const ClipVertex &b, const ClipVertex &c,
                  const SpecularLighting *gloss);

    int m_width;
    int m_height;
    std::vector<std::uint32_t> m_pixels;
    std::vector<double> m_depth;
};
