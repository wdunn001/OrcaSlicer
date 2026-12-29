#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Exception.hpp"
#include "libslic3r/GCodeReader.hpp"
#include "libslic3r/PrintConfig.hpp"

#include "test_helpers.hpp"

#include <string>

using namespace Slic3r;
using namespace Slic3r::Test;

namespace {

// Two filaments on a FibreSeek printer: tool 0 is the fiber head, tool 1 prints plastic. Every feature
// uses `plastic_filament`, sparse infill uses `infill_filament` (both counted from 1).
DynamicPrintConfig fibreseek_config(const std::string &plastic_filament, const std::string &infill_filament)
{
    DynamicPrintConfig config = multifilament_config(2, {
        {"gcode_flavor", "fibreseek"},
        {"fibreseek_fiber_tool", "0"},
        {"enable_prime_tower", "0"},
        {"skirt_loops", "0"},
        {"wall_loops", "1"},
        {"top_shell_layers", "1"},
        {"bottom_shell_layers", "1"},
        {"sparse_infill_density", "20%"},
        {"layer_height", "0.2"},
        {"initial_layer_print_height", "0.2"},
        {"sparse_infill_filament_id", infill_filament},
    });
    for (const char *key : {"outer_wall_filament_id", "inner_wall_filament_id", "internal_solid_filament_id",
                            "top_surface_filament_id", "bottom_surface_filament_id"})
        config.set_deserialize_strict(key, plastic_filament);
    return config;
}

} // namespace

TEST_CASE("Exporting a print that uses the FibreSeek fiber extruder fails", "[FibreSeek]")
{
    SECTION("for infill only") { CHECK_THROWS_AS(slice({cube(20)}, fibreseek_config("2", "1")), SlicingError); }
    SECTION("for every feature") { CHECK_THROWS_AS(slice({cube(20)}, fibreseek_config("1", "1")), SlicingError); }
}

TEST_CASE("A plastic FibreSeek print never extrudes below its layer and feeds no fiber", "[FibreSeek]")
{
    const std::string gcode = slice({cube(20)}, fibreseek_config("2", "2"));

    int         extrusions = 0;
    int         below_bed  = 0;
    int         fiber      = 0;
    GCodeReader reader;
    reader.apply_config(FullPrintConfig::defaults());
    reader.parse_buffer(gcode, [&](GCodeReader &self, const GCodeReader::GCodeLine &line) {
        const std::string raw = line.raw().substr(0, line.raw().find(';'));
        if (line.cmd_is("G1") && line.extruding(self) && line.dist_XY(self) > 0) {
            ++extrusions;
            if (line.new_Z(self) < 0.2 - EPSILON)
                ++below_bed;
        }
        for (const char *token : {" U", "M1001", "M1002", "M2800", "SET_EXTRUDER_MODE"})
            if (raw.find(token) != std::string::npos)
                ++fiber;
    });
    CHECK(extrusions > 0);
    CHECK(below_bed == 0);
    CHECK(fiber == 0);
}
