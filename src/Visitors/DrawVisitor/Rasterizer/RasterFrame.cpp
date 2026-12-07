#include "RasterFrame.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
double planeDistance(const Vertex &p, int plane)
{
    const double coordinate = std::array{p.X(), p.Y(), p.Z()}[plane / 2];
    return p.W() + (plane % 2 == 0 ? coordinate : -coordinate);
}

ClipVertex interpolate(const ClipVertex &a, const ClipVertex &b, double t)
{
    ClipVertex result{Vertex(std::lerp(a.position.X(), b.position.X(), t),
                             std::lerp(a.position.Y(), b.position.Y(), t),
                             std::lerp(a.position.Z(), b.position.Z(), t))};
    result.position.setW(std::lerp(a.position.W(), b.position.W(), t));
    for (size_t i = 0; i < result.color.size(); ++i)
        result.color[i] = std::lerp(a.color[i], b.color[i], t);
    result.worldPosition = Vertex(std::lerp(a.worldPosition.X(), b.worldPosition.X(), t),
                                  std::lerp(a.worldPosition.Y(), b.worldPosition.Y(), t),
                                  std::lerp(a.worldPosition.Z(), b.worldPosition.Z(), t));
    return result;
}

struct ScreenVertex
{
    double x, y, depth, inverseW;
    Spectrum color;
    Vertex worldPosition;
};

double edge(const ScreenVertex &a, const ScreenVertex &b, double x, double y)
{
    return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

std::uint32_t rgb(const Spectrum &color)
{
    auto channel = [](double value) {
        return static_cast<std::uint32_t>(std::lround(std::clamp(value, 0.0, 1.0) * 255));
    };
    return 0xff000000u | (channel(color[0]) << 16) | (channel(color[1]) << 8) | channel(color[2]);
}
}

double SpecularLighting::sample(const Vertex &point) const
{
    const Vertex toLight = light.position - point;
    const auto lightDirection = toLight.normalize();
    const auto viewDirection = (eye - point).normalize();
    const double incidence = normal.dot(lightDirection);
    if (incidence <= 0 || normal.dot(viewDirection) <= 0)
        return 0;

    const auto halfway = (lightDirection + viewDirection).normalize();
    const double alignment = std::clamp(normal.dot(halfway), 0.0, 1.0);
    return strength * incidence * std::pow(alignment, exponent) *
           pointLightStrength(light, toLight.dot(toLight));
}

RasterFrame::RasterFrame(int width, int height)
    : m_width(width), m_height(height),
      m_pixels(static_cast<size_t>(width) * height, 0),
      m_depth(m_pixels.size(), std::numeric_limits<double>::infinity()) {}

void RasterFrame::clear()
{
    std::fill(m_pixels.begin(), m_pixels.end(), 0);
    std::fill(m_depth.begin(), m_depth.end(), std::numeric_limits<double>::infinity());
}

bool RasterFrame::clipLine(Vertex &a, Vertex &b)
{
    for (int plane = 0; plane < 6; ++plane)
    {
        const double da = planeDistance(a, plane);
        const double db = planeDistance(b, plane);
        if (da < 0 && db < 0)
            return false;
        if ((da < 0) != (db < 0))
        {
            auto point = interpolate({a}, {b}, da / (da - db)).position;
            (da < 0 ? a : b) = point;
        }
    }
    return a.W() > EPS && b.W() > EPS;
}

void RasterFrame::fill(const std::vector<ClipVertex> &polygon, const SpecularLighting *gloss)
{
    auto clipped = polygon;
    std::vector<ClipVertex> next;
    for (int plane = 0; plane < 6 && !clipped.empty(); ++plane)
    {
        next.clear();
        auto previous = clipped.back();
        double distance = planeDistance(previous.position, plane);
        for (const auto &current : clipped)
        {
            const double currentDistance = planeDistance(current.position, plane);
            if ((distance < 0) != (currentDistance < 0))
                next.push_back(interpolate(previous, current, distance / (distance - currentDistance)));
            if (currentDistance >= 0)
                next.push_back(current);
            previous = current;
            distance = currentDistance;
        }
        clipped.swap(next);
    }
    for (size_t i = 2; i < clipped.size(); ++i)
        triangle(clipped[0], clipped[i - 1], clipped[i], gloss);
}

void RasterFrame::triangle(const ClipVertex &a, const ClipVertex &b, const ClipVertex &c,
                           const SpecularLighting *gloss)
{
    if (a.position.W() <= EPS || b.position.W() <= EPS || c.position.W() <= EPS)
        return;

    auto project = [this](const ClipVertex &v) {
        const double inv = 1 / v.position.W();
        return ScreenVertex{(1 + v.position.X() * inv) * m_width / 2,
                            (1 - v.position.Y() * inv) * m_height / 2,
                            v.position.Z() * inv, inv, v.color, v.worldPosition};
    };
    const auto p = project(a), q = project(b), r = project(c);
    const double area = edge(p, q, r.x, r.y);
    if (!std::isfinite(area) || std::abs(area) < EPS)
        return;

    const int x0 = std::max(0, static_cast<int>(std::floor(std::min({p.x, q.x, r.x}))));
    const int x1 = std::min(m_width - 1, static_cast<int>(std::ceil(std::max({p.x, q.x, r.x}))));
    const int y0 = std::max(0, static_cast<int>(std::floor(std::min({p.y, q.y, r.y}))));
    const int y1 = std::min(m_height - 1, static_cast<int>(std::ceil(std::max({p.y, q.y, r.y}))));

    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
        {
            const double u = edge(q, r, x + 0.5, y + 0.5) / area;
            const double v = edge(r, p, x + 0.5, y + 0.5) / area;
            const double w = 1 - u - v;
            if (u < -EPS || v < -EPS || w < -EPS)
                continue;

            const auto index = static_cast<size_t>(y) * m_width + x;
            const double depth = u * p.depth + v * q.depth + w * r.depth;
            if (depth >= m_depth[index])
                continue;

            const double pu = u * p.inverseW, qv = v * q.inverseW, rw = w * r.inverseW;
            const double normalization = 1.0 / (pu + qv + rw);
            Spectrum color;
            for (size_t i = 0; i < color.size(); ++i)
                color[i] = (pu * p.color[i] + qv * q.color[i] + rw * r.color[i]) * normalization;

            if (gloss)
            {
                const Vertex point(
                    (pu * p.worldPosition.X() + qv * q.worldPosition.X() + rw * r.worldPosition.X()) * normalization,
                    (pu * p.worldPosition.Y() + qv * q.worldPosition.Y() + rw * r.worldPosition.Y()) * normalization,
                    (pu * p.worldPosition.Z() + qv * q.worldPosition.Z() + rw * r.worldPosition.Z()) * normalization);
                const double highlight = gloss->sample(point);
                for (size_t i = 0; i < color.size(); ++i)
                    color[i] += gloss->light.spectrum[i] * highlight;
            }
            m_depth[index] = depth;
            m_pixels[index] = rgb(color);
        }
}
