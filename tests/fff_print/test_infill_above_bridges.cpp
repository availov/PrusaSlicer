#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <libslic3r/InfillAboveBridges.hpp>
#include "test_data.hpp"

using namespace Slic3r;
using Catch::Approx;

namespace {

ExPolygon bridge(double left, double right)
{
    return ExPolygon{Polygon::new_scale({{left, -5}, {right, -5}, {right, 5}, {left, 5}})};
}

GCode::SmoothPath solid_infill(std::initializer_list<Vec2d> points)
{
    Geometry::ArcWelder::Path path;
    for (const Vec2d &point : points)
        path.push_back({Point::new_scale(point)});
    const ExtrusionFlow flow{0.1, 0.45f, 0.2f};
    const ExtrusionAttributes attributes{ExtrusionRole::SolidInfill, flow};
    return {{attributes, std::move(path)}};
}

} // namespace

TEST_CASE("Solid infill slows down on approach to a bridge", "[Bridging]")
{
    const GCode::BridgeBoundary boundary{to_linesf({bridge(20, 30)})};
    GCode::SmoothPath path = solid_infill({{0, 0}, {50, 0}});

    SECTION("The approach follows the direction selected by the path planner")
    {
        bool reversed = false;
        SECTION("Forward") {}
        SECTION("Reverse") {
            GCode::reverse(path);
            reversed = true;
        }
        GCode::apply_bridge_slowdown(path, boundary, 10.);
        REQUIRE(path.size() > 4);
        CHECK(path.front().bridge_slowdown == 0.);
        CHECK(path.front().path.back().point == Point::new_scale(reversed ? 40 : 10, 0));
        const auto &over = path[path.size() - 2];
        CHECK(over.path.front().point == Point::new_scale(reversed ? 30 : 20, 0));
        CHECK(over.path.back().point == Point::new_scale(reversed ? 20 : 30, 0));
        CHECK(over.bridge_slowdown == 1.);
        CHECK(path.back().bridge_slowdown == 0.);
        CHECK(GCode::length(path) == Approx(scaled<double>(50.)));
        for (size_t i = 1; i < path.size(); ++i) {
            CHECK(path[i].path.front().point == path[i - 1].path.back().point);
            CHECK(path[i].path_attributes == path.front().path_attributes);
            if (i + 1 < path.size())
                CHECK(path[i].bridge_slowdown > path[i - 1].bridge_slowdown);
        }
    }

    SECTION("Zero distance changes the speed only over the bridge")
    {
        GCode::apply_bridge_slowdown(path, boundary, 0.);
        REQUIRE(path.size() == 3);
        CHECK(path.front().bridge_slowdown == 0.);
        CHECK(path[1].bridge_slowdown == 1.);
        CHECK(path[1].path.front().point == Point::new_scale(20, 0));
        CHECK(path[1].path.back().point == Point::new_scale(30, 0));
        CHECK(path.back().bridge_slowdown == 0.);
    }

    SECTION("Distance is measured along the line through a corner")
    {
        path = solid_infill({{15, 15}, {15, 0}, {25, 0}});
        GCode::apply_bridge_slowdown(path, boundary, 10.);
        // The last 5 mm before the bridge are horizontal, the first 5 mm are vertical.
        CHECK(path.front().path.back().point == Point::new_scale(15, 5));
        CHECK(path.back().bridge_slowdown == 1.);
    }

    SECTION("A short gap between bridges does not restore full speed")
    {
        const GCode::BridgeBoundary two{to_linesf({bridge(0, 17), bridge(20, 30)})};
        GCode::apply_bridge_slowdown(path, two, 10.);
        REQUIRE(path.size() > 3);
        CHECK(path.front().bridge_slowdown == 1.);
        CHECK(path[1].bridge_slowdown >= 0.7);
        CHECK(path[path.size() - 2].bridge_slowdown == 1.);
        CHECK(path.back().bridge_slowdown == 0.);
    }

    SECTION("A line outside the bridge keeps its speed")
    {
        path = solid_infill({{0, 6}, {50, 6}});
        GCode::apply_bridge_slowdown(path, boundary, 10.);
        REQUIRE(path.size() == 1);
        CHECK(path.front().bridge_slowdown == 0.);
    }

    SECTION("The bridge itself keeps its own speed")
    {
        path.front().path_attributes.role = ExtrusionRole::BridgeInfill;
        GCode::apply_bridge_slowdown(path, boundary, 10.);
        REQUIRE(path.size() == 1);
        CHECK(path.front().bridge_slowdown == 0.);
    }
}

TEST_CASE("A circular infill path keeps its curvature when slowing down", "[Bridging]")
{
    // The bottom of this semicircle crosses the strip but its chord misses it.
    auto path = solid_infill({{-10, 0}, {10, 0}});
    path.front().path.back().radius = scaled<float>(10.);
    ExPolygon strip = bridge(0, 5);
    strip.translate(Point::new_scale(0, -10));
    const GCode::BridgeBoundary boundary{to_linesf({strip})};
    GCode::apply_bridge_slowdown(path, boundary, 5.);
    REQUIRE(path.size() > 3);
    const auto &over = path[path.size() - 2];
    CHECK(over.bridge_slowdown == 1.);
    CHECK(over.path.front().point == Point::new_scale(0, -10));
    CHECK(over.path.back().point.x() == scaled<coord_t>(5.));
    CHECK(GCode::length(path) == Approx(scaled<double>(10. * PI)));
    for (const auto &element : path)
        CHECK(element.path.back().radius == scaled<float>(10.));
}

TEST_CASE("G-code slows solid infill above a bridge and resumes after it", "[Bridging]")
{
    // Widen both 5 mm pillars so the whole 10 mm approach fits on either side.
    auto mesh = Test::mesh(Test::TestMesh::bridge, Vec3d::Zero(), Vec3d{3., 1., 1.});
    auto config = DynamicPrintConfig::full_print_config_with({
        {"layer_height", 0.2}, {"first_layer_height", 0.2},
        // Continue the solid infill across both pillars and the bridge in a single move.
        {"solid_infill_every_layers", 1}, {"fill_angle", 0},
        {"bottom_solid_layers", 4}, {"top_solid_layers", 0}, {"cooling", 0},
        {"solid_infill_speed", 80}, {"bridge_speed", 31}, {"over_bridge_speed", "25%"}
    });

    double target = 20.;
    double approach = 10.;
    SECTION("A quarter of 80 mm/s uses the default approach") {}
    SECTION("Absolute speed and a shorter approach")
    {
        config.set_deserialize_strict("over_bridge_speed", "35");
        config.set_deserialize_strict("over_bridge_slowdown_distance", "3");
        target = 35.;
        approach = 3.;
    }
    SECTION("Zero distance keeps the speed limit")
    {
        config.set_deserialize_strict("over_bridge_slowdown_distance", "0");
        approach = 0.;
    }
    SECTION("Zero speed disables the limit")
    {
        config.set_deserialize_strict("over_bridge_speed", "0");
        target = 80.;
        approach = 0.;
    }
    SECTION("A higher limit cannot speed up infill")
    {
        config.set_deserialize_strict("over_bridge_speed", "110");
        target = 80.;
        approach = 0.;
    }

    GCodeReader reader;
    bool solid = false;
    bool seen_bridge = false;
    bool seen_crossing = false;
    bool resumed = false;
    double previous = 80.;
    double slowing_length = 0.;
    reader.parse_buffer(Test::slice({mesh}, config),
        [&](GCodeReader &state, const GCodeReader::GCodeLine &line) {
            if (line.comment().substr(0, 5) == "TYPE:")
                solid = line.comment() == "TYPE:Solid infill";
            if (!line.extruding(state) || line.dist_XY(state) == 0)
                return;
            const double speed = line.new_F(state) / Test::MM_PER_MIN;
            // The opening is 5 mm high. The bridge is the first layer across it.
            if (std::abs(state.z() - 5.2) < EPSILON && speed == 31.)
                seen_bridge = true;
            if (!solid || std::abs(state.z() - 5.4) >= EPSILON || resumed)
                return;
            CHECK(speed >= target);
            CHECK(speed <= 80.);
            if (target == 80.) {
                // The 40 mm opening was scaled by three. An inactive limit must not split it.
                if (line.dist_XY(state) > 120.)
                    seen_crossing = true;
                return;
            }
            if (seen_crossing) {
                resumed = speed == 80.;
            } else if (speed == target) {
                CHECK(line.dist_XY(state) >= 120.);
                CHECK(slowing_length == Approx(approach).margin(0.002));
                seen_crossing = true;
            } else if (speed < 80.) {
                CHECK(speed < previous);
                slowing_length += line.dist_XY(state);
            }
            previous = speed;
        });
    CHECK(seen_bridge);
    CHECK(seen_crossing);
    if (target < 80.)
        CHECK(resumed);
}
