#ifndef slic3r_InfillAboveBridges_hpp_
#define slic3r_InfillAboveBridges_hpp_

#include "AABBTreeLines.hpp"
#include "GCode/SmoothPath.hpp"

namespace Slic3r {
class Layer;

namespace GCode {

using BridgeBoundary = AABBTreeLines::LinesDistancer<Linef>;

BridgeBoundary bridges_below(const Layer &layer);

// The path must already be ordered in the direction of printing.
void apply_bridge_slowdown(SmoothPath &path, const BridgeBoundary &bridges, double distance_mm);

} // namespace GCode
} // namespace Slic3r

#endif
