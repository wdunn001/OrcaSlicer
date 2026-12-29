#ifndef slic3r_GCode_FibreSeekGCode_hpp_
#define slic3r_GCode_FibreSeekGCode_hpp_

#include <string>
#include <vector>

namespace Slic3r {

// Parameters of the FibreSeek 3 G-code dialect.
struct FibreSeekOptions
{
    // Extruder that drives the continuous fiber head. Extruding with it is refused.
    int    fiber_tool = 0;
    // Tool that is active before the first T command, or -1 if the G-code always selects one.
    // OrcaSlicer writes no T command at all when a print uses only the first extruder.
    int    initial_tool = -1;
    // Port selector for the part-cooling fan in M106 P<n> S<speed>.
    int    part_fan_port = 1;
    // Nozzle temperatures in degrees Celsius for the fiber and plastic tools.
    // Set from the active filament presets during export; 0 disables the
    // temperature commands for that tool.
    int    fiber_temperature = 270;
    int    plastic_temperature = 240;
    // Standby/cooling temperature written for the tool being left behind.
    int    standby_temperature = 150;
    // Whether to emit the Klipper/FibreSeek preamble settings.
    bool   emit_preamble = true;
    // Chord tolerance used when replacing G2/G3 with linear segments.
    double arc_tolerance = 0.005;

    // Per-band overrides of the knobs above, keyed by absolute Z range.
    // Populated from PrintObjectRegions::LayerRangeRegions.config (the resolved
    // per-range DynamicPrintConfig that Setting Overrides produce); bands are
    // matched against the current Z of each move, and moves outside every band
    // fall back to the global values so a missing entry never breaks slicing.
    struct LayerKnobs {
        int    part_fan_port  = -1;    // -1 = use global
    };
    struct LayerBand {
        double      z_min = 0.0;
        double      z_max = 0.0;
        LayerKnobs  knobs;
    };
    std::vector<LayerBand> layer_bands;

    const LayerKnobs& knobs_for_z(double z) const {
        static const LayerKnobs kGlobal{};
        for (const LayerBand &band : layer_bands)
            if (z >= band.z_min && z <= band.z_max)
                return band.knobs;
        return kGlobal;
    }
};

// Rewrite standard Klipper-flavored OrcaSlicer G-code into the plastic part of the dialect emitted by
// FibreSeek Rocket Slicer: layer and feature comments, fan ports, tool changes and the preamble.
// GCode::do_export() calls it when gcode_flavor is gcfFibreSeek.
//
// Throws SlicingError if the fiber tool extrudes. A fiber strand has to be planned as a whole, which is
// not possible from finished extrusion moves, so nothing is written instead of something unsafe.
std::string fibreseek_transform_gcode(const std::string &input, const FibreSeekOptions &options);

} // namespace Slic3r

#endif // slic3r_GCode_FibreSeekGCode_hpp_
