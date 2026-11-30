#pragma once

#include <array>
#include "Vertex.hpp"

using Spectrum = std::array<double, 3>;

enum class SurfaceFinish { Matte, Satin, Glossy };

struct SurfaceMaterial
{
    Spectrum reflection{0.3, 0.72, 0.92};
    SurfaceFinish finish = SurfaceFinish::Satin;
};

struct PointLight
{
    Vertex position{-3, 6, 8};
    Spectrum spectrum{1, 1, 1};
    double intensity = 1.2;
};
