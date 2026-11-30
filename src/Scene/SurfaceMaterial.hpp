#pragma once

#include <array>
#include "Vertex.hpp"

using Spectrum = std::array<double, 3>;

struct SurfaceMaterial
{
    Spectrum reflection{0.3, 0.72, 0.92};
    double roughness = 0.48;
};

struct PointLight
{
    Vertex position{-3, 2.2, 8};
    Spectrum spectrum{1, 1, 1};
    double intensity = 1.2;
};

inline double pointLightStrength(const PointLight &light, double distanceSquared) noexcept
{
    return light.intensity / (1 + 0.009 * distanceSquared);
}
