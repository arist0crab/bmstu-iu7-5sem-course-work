#include "DefaultCameraImplementation.hpp"
#include "DrawSurfaceVisitor.hpp"
#include "PrimitiveModel.hpp"
#include "RasterFrame.hpp"
#include "TransformException.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <set>
#include <tuple>

namespace
{
void check(bool result, const char *description)
{
    if (!result)
        throw std::runtime_error(description);
}

bool near(double value, double expected)
{
    return std::abs(value - expected) < 1e-9;
}

void primitiveConstruction()
{
    for (const auto [kind, vertexCount, faceCount] :
         {std::tuple{PrimitiveKind::Cube, 8, 6}, {PrimitiveKind::Box, 8, 6},
          {PrimitiveKind::Pyramid, 6, 6}, {PrimitiveKind::Prism, 10, 7}})
    {
        PrimitiveSettings settings;
        settings.kind = kind;
        settings.sides = 5;
        settings.position = {2, 0, -1};
        const auto model = PrimitiveBuilder::build(settings);
        const auto mesh = std::dynamic_pointer_cast<SurfaceStructure>(model->getStructure());
        check(mesh->localVertices().size() == vertexCount && mesh->faces().size() == faceCount,
              "primitive topology must match its shape and side count");
        check(mesh->getEdges().size() == vertexCount + faceCount - 2,
              "primitive must have the edges of a closed polyhedron");
        check(model->getCenter().equal(settings.position), "model center must match its placement");
    }

    PrimitiveSettings pyramid;
    pyramid.kind = PrimitiveKind::Pyramid;
    pyramid.sides = 7;
    pyramid.width = 4;
    pyramid.slope = 45;
    pyramid.pyramidByAngle = true;
    const auto model = PrimitiveBuilder::build(pyramid);
    const auto mesh = std::dynamic_pointer_cast<SurfaceStructure>(model->getStructure());
    const auto &vertices = mesh->localVertices();
    check(mesh->faces().back().size() == 7 && near(vertices.back().Y() - vertices.front().Y(), 2),
          "pyramid base and height must match the specified side count and angle");
}

void transforms()
{
    Vertex point{1, 2, 3};
    point.transform(Transform::rotateZ(std::numbers::pi / 2) *
                    Transform::translation(3, -1, 2));
    check(near(point.X(), 1) && near(point.Y(), 0) && near(point.Z(), 5) && near(point.W(), 1),
          "rotation followed by translation");

    Vertex scaled{1, 2, 3};
    scaled.transform(Transform::scale(2));
    check(scaled.equal(Vertex{2, 4, 6}), "uniform scaling");

    bool rejected = false;
    try
    {
        Transform::scale(0, 1, 1);
    }
    catch (const InvalidScaleException &)
    {
        rejected = true;
    }
    check(rejected, "zero scale must be rejected");
}

void lineClipping()
{
    Vertex a{-3, 0, 0}, b{1, 0, 0};
    a.setW(2);
    b.setW(2);
    check(RasterFrame::clipLine(a, b), "segment crossing the left plane should be visible");
    check(near(a.X(), -2) && near(a.W(), 2) && near(b.X(), 1), "left plane intersection in clip coordinates");

    Vertex beforeNear{0, 0, -2}, inside{0, 0, 0};
    check(RasterFrame::clipLine(inside, beforeNear) && near(beforeNear.Z(), -1),
          "near plane clips the ending vertex");

    Vertex outsideA{0, 2, 0}, outsideB{0.5, 3, 0.5};
    check(!RasterFrame::clipLine(outsideA, outsideB), "segment outside one plane must be rejected");
}

std::vector<ClipVertex> triangle(double depth, Spectrum color)
{
    return {{{-0.8, -0.8, depth}, color, {}},
            {{0.8, -0.8, depth}, color, {}},
            {{0, 0.8, depth}, color, {}}};
}

void rasterization()
{
    const auto nearTriangle = triangle(-0.3, {1, 0, 0});
    const auto farTriangle = triangle(0.5, {0, 0, 1});
    RasterFrame frame(16, 16);
    frame.fill(nearTriangle);
    frame.fill(farTriangle);
    check(frame.pixels()[8 * 16 + 8] == 0xffff0000u, "near fragment must hide the far fragment");
    check(frame.pixels().front() == 0, "pixel outside triangle remains transparent");

    RasterFrame reverse(16, 16);
    reverse.fill(farTriangle);
    reverse.fill(nearTriangle);
    check(reverse.pixels() == frame.pixels(), "depth resolution must be independent of drawing order");

    RasterFrame clipped(16, 16);
    clipped.fill(triangle(1.5, {1, 1, 1}));
    check(std::all_of(clipped.pixels().begin(), clipped.pixels().end(),
                      [](auto pixel) { return pixel == 0; }),
          "triangle beyond the far plane must not draw");
}

void surfaceLighting()
{
    const auto camera = std::make_shared<DefaultCameraImplementation>(Vertex(0, 0, 10), Vertex{});
    PrimitiveSettings settings;
    settings.width = 5;
    settings.material.reflection = {0.25, 0.25, 0.25};
    const PointLight light{Vertex(-1, 0, 6), {1, 0.5, 0.2}, 1.2};

    const auto render = [&](double roughness) {
        settings.material.roughness = roughness;
        const auto visitor = std::make_shared<DrawSurfaceVisitor>(96, 96, light);
        visitor->setCamera(camera);
        PrimitiveBuilder::build(settings)->accept(visitor);
        return visitor->frame().pixels();
    };

    const auto matte = render(1.0);
    const auto glossy = render(0.16);
    const auto center = 48 * 96 + 48;
    const auto red = [](std::uint32_t pixel) { return (pixel >> 16) & 255; };
    check(red(matte[center]) > (matte[center] & 255), "surface must reflect the spectrum of the light");
    check(red(glossy[center]) > red(matte[center]) + 40, "low roughness must produce a visible highlight");
    check(std::set<std::uint32_t>(matte.begin(), matte.end()).size() > 8,
          "rasterized face must contain an illumination gradient");
}

}

int main()
{
    try
    {
        primitiveConstruction();
        transforms();
        lineClipping();
        rasterization();
        surfaceLighting();
    }
    catch (const std::exception &error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
