#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

struct FrameSize
{
    int width;
    int height;
};

struct CubeProjection
{
    double widthPixels;
    double heightPixels;
    double areaFraction;
};

struct FrameMeasurements
{
    FrameSize buffer;
    FrameSize viewport;
    bool wireframe;
    std::size_t objectCount;
    std::size_t faceCount;
    std::optional<CubeProjection> cubeProjection;
    std::array<std::int64_t, 100> nanoseconds;
};
