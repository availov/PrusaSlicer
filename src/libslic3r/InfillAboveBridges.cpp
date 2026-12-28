#include "InfillAboveBridges.hpp"

#include "ClipperUtils.hpp"
#include "Geometry/Circle.hpp"
#include "Layer.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Slic3r::GCode {

BridgeBoundary bridges_below(const Layer &layer)
{
    ExPolygons bridges;
    if (layer.lower_layer) {
        for (const LayerRegion *region : layer.lower_layer->regions())
            for (const Surface *surface : region->fill_surfaces().filter_by_type(stBottomBridge))
                bridges.push_back(surface->expolygon);
    }
    if (bridges.empty())
        return {};
    return BridgeBoundary{to_linesf(union_ex(bridges))};
}

namespace {
namespace Arc = Geometry::ArcWelder;

// Distances and coordinates stay in scaled units, including the arc radius.
struct Move {
    const Arc::Segment &end;
    Vec2d start, finish, center;
    double length;

    Move(const Arc::Segment &a, const Arc::Segment &b) :
        end(b), start(a.point.cast<double>()), finish(b.point.cast<double>()),
        length(Arc::segment_length<double>(a, b))
    {
        if (!end.linear())
            center = Arc::arc_center(start, finish, double(end.radius), end.ccw());
    }

    Vec2d at(double distance) const
    {
        if (end.linear())
            return start + (finish - start) * (distance / length);
        return Arc::arc_point_at_distance(start, finish, center, end.ccw(), distance);
    }

    std::vector<double> crossings(const BridgeBoundary &bridges) const
    {
        std::vector<double> cuts;
        if (end.linear()) {
            for (const auto &hit : bridges.intersections_with_line<true>({start, finish})) {
                const double d = (hit.first - start).norm();
                if (d > 0. && d < length)
                    cuts.push_back(d);
            }
        } else {
            const double radius = (start - center).norm();
            for (size_t index : bridges.all_lines_in_radius(center, radius)) {
                const Linef &edge = bridges.get_line(index);
                const Vec2d a = edge.a - center;
                const Vec2d b = edge.b - center;
                const Vec2d delta = b - a;
                std::pair<Vec2d, Vec2d> hits;
                // Split at a tangent too, so the midpoint test cannot sample the contact point.
                if (Geometry::ray_circle_intersections(
                        radius, delta.y(), -delta.x(), cross2(b, a), hits) == 0)
                    continue;
                for (const Vec2d &hit : {hits.first, hits.second}) {
                    if ((hit - a).dot(hit - b) > 0.)
                        continue;
                    const double d = Arc::arc_length(start, hit + center, center, end.ccw());
                    if (d > 0. && d < length)
                        cuts.push_back(d);
                }
            }
            std::sort(cuts.begin(), cuts.end());
        }
        return cuts;
    }
};

struct Interval {
    double begin, end;
};

std::vector<Interval> bridge_intervals(const SmoothPath &path, const BridgeBoundary &bridges)
{
    std::vector<Interval> intervals;
    double offset = 0.;
    for (const SmoothPathElement &element : path) {
        for (size_t i = 1; i < element.path.size(); ++i) {
            const Move move(element.path[i - 1], element.path[i]);
            if (element.path_attributes.role == ExtrusionRole::SolidInfill) {
                auto cuts = move.crossings(bridges);
                cuts.push_back(move.length);
                double start = 0.;
                for (double end : cuts) {
                    if (end > start && bridges.outside(move.at((start + end) * 0.5)) < 0) {
                        if (!intervals.empty() && intervals.back().end == offset + start)
                            intervals.back().end = offset + end;
                        else
                            intervals.push_back({offset + start, offset + end});
                    }
                    start = end;
                }
            }
            offset += move.length;
        }
    }
    return intervals;
}

struct SpeedSection {
    double end;
    double slowdown;
};

std::vector<SpeedSection> speed_sections(const std::vector<Interval> &bridges, double distance)
{
    std::vector<SpeedSection> sections;
    double previous_end = 0.;
    for (const Interval &bridge : bridges) {
        const double start = std::max(previous_end, bridge.begin - distance);
        if (start > previous_end)
            sections.push_back({start, 0.});

        // Each G-code move has one feed rate. Sample the ramp at the midpoint of each step.
        if (bridge.begin > start) {
            const double approach = bridge.begin - start;
            const double step = std::max(distance / 20., scaled<double>(0.05));
            const int steps = int(std::ceil(approach / step));
            for (int i = 0; i < steps; ++i) {
                const double remaining = approach * (steps - i - 0.5) / steps;
                const double end = bridge.begin - approach * (steps - i - 1) / steps;
                sections.push_back({end, 1. - remaining / distance});
            }
        }
        sections.push_back({bridge.end, 1.});
        previous_end = bridge.end;
    }
    sections.push_back({std::numeric_limits<double>::infinity(), 0.});
    return sections;
}
} // namespace

void apply_bridge_slowdown(SmoothPath &path, const BridgeBoundary &bridges, double distance_mm)
{
    if (bridges.get_lines().empty())
        return;
    const auto intervals = bridge_intervals(path, bridges);
    if (intervals.empty())
        return;
    const auto sections = speed_sections(intervals, scaled<double>(distance_mm));
    auto section = sections.begin();
    SmoothPath result;
    double offset = 0.;
    for (const SmoothPathElement &element : path) {
        const bool solid = element.path_attributes.role == ExtrusionRole::SolidInfill;
        bool new_section = true;
        for (size_t i = 1; i < element.path.size(); ++i) {
            const auto &a = element.path[i - 1];
            const auto &b = element.path[i];
            const Move move(a, b);
            Point point = a.point;
            double from = 0.;
            while (from < move.length) {
                const bool split = section->end < offset + move.length;
                const double to = split ? section->end - offset : move.length;
                Arc::Segment end = b;
                if (split)
                    end.point = move.at(to).array().round().cast<coord_t>().matrix();
                if (end.radius < 0 && to - from <= -PI * end.radius)
                    end.radius = -end.radius;
                if (point != end.point) {
                    if (new_section) {
                        result.push_back({element.path_attributes, {{point}},
                                          solid ? section->slowdown : 0.});
                        new_section = false;
                    }
                    result.back().path.push_back(end);
                    point = end.point;
                }
                from = to;
                if (section->end <= offset + move.length) {
                    ++section;
                    new_section = true;
                }
            }
            offset += move.length;
        }
    }
    path = std::move(result);
}

} // namespace Slic3r::GCode
