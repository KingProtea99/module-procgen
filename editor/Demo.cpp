// Places from a seed: the same map on every machine without sending it.
#include "procgen/sim/Placement.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::f32;
using mealkit::u32;
using mealkit::Vec3;

constexpr u32 kMax = 4096;
constexpr const char* kKinds[] = {"Trees", "Rocks", "Chests"};
constexpr ImU32 kColors[] = {IM_COL32(96, 168, 92, 255), IM_COL32(150, 150, 160, 255), IM_COL32(224, 176, 64, 255)};

} // namespace

MEALKIT_MODULE_DEMO(procgen_demo, "procgen", "Scatter trees, rocks and chests from a seed") {
    static mealkit::editor::ModuleDemo demo;
    static int seed = 7;
    static procgen::Scatter objects, grass;
    static int weight[3] = {8, 4, 1};
    static bool showGrass = true, showCells = false;

    demo.begin(window, "One number, the seed, gives the same places on every machine. Players only need to agree on the seed, not send the map.");
    if (demo.restarted()) {
        seed = 7;
        objects = {}, grass = {};
        objects.spacing = 3.0f, objects.jitter = 0.7f, objects.keep = 0.6f;
        grass.spacing = 0.8f, grass.jitter = 1.0f, grass.keep = 0.5f;
        weight[0] = 8, weight[1] = 4, weight[2] = 1;
    }

    demo.beginMain();
    constexpr f32 kWide = 40.0f, kDeep = 24.0f;
    const f32 px = ImGui::GetContentRegionAvail().x / (kWide + 2.0f);
    procgen::Area area;
    area.halfSize = {kWide * 0.5f, 0.0f, kDeep * 0.5f};
    static Vec3 points[kMax];
    const auto c = demo.canvas("##map", 0.0f, (kDeep + 2.0f) * px);
    const auto at = [&](f32 x, f32 z) { return c((x + kWide * 0.5f + 1.0f) * px, (z + kDeep * 0.5f + 1.0f) * px); };
    if (showGrass) { // its own seed: turning it on or off leaves the objects where they are
        const u32 n = procgen::scatter(area, grass, procgen::subSeed(static_cast<u32>(seed), 1), points, kMax);
        for (u32 i = 0; i < n; ++i) c.draw->AddCircleFilled(at(points[i].x, points[i].z), 1.5f, IM_COL32(96, 168, 92, 110), 6);
    }
    if (showCells) {
        const ImU32 line = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.4f);
        const u32 nx = static_cast<u32>(kWide / objects.spacing), nz = static_cast<u32>(kDeep / objects.spacing);
        const f32 hx = 0.5f * static_cast<f32>(nx) * objects.spacing, hz = 0.5f * static_cast<f32>(nz) * objects.spacing;
        for (u32 i = 0; i <= nx; ++i) c.draw->AddLine(at(static_cast<f32>(i) * objects.spacing - hx, -hz), at(static_cast<f32>(i) * objects.spacing - hx, hz), line);
        for (u32 i = 0; i <= nz; ++i) c.draw->AddLine(at(-hx, static_cast<f32>(i) * objects.spacing - hz), at(hx, static_cast<f32>(i) * objects.spacing - hz), line);
    }
    const u32 n = procgen::scatter(area, objects, static_cast<u32>(seed), points, kMax);
    mealkit::Pcg32 rng(procgen::subSeed(static_cast<u32>(seed), 2));
    const u32 weights[3] = {static_cast<u32>(weight[0]), static_cast<u32>(weight[1]), static_cast<u32>(weight[2])};
    u32 counts[3] = {};
    for (u32 i = 0; i < n; ++i) {
        const u32 kind = procgen::pickWeighted(rng, weights, 3);
        if (kind >= 3) continue; // every weight 0
        ++counts[kind];
        const ImVec2 p = at(points[i].x, points[i].z);
        if (kind == 0) c.draw->AddCircleFilled(p, px * 0.8f, kColors[0]);
        else if (kind == 1) c.draw->AddNgonFilled(p, px * 0.6f, kColors[1], 5);
        else c.draw->AddRectFilled(ImVec2(p.x - px * 0.5f, p.y - px * 0.4f), ImVec2(p.x + px * 0.5f, p.y + px * 0.4f), kColors[2]);
    }
    demo.endCanvas(c);
    demo.endMain();

    demo.beginSide();
    demo.section("Seed");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f);
    ImGui::InputInt("##seed", &seed);
    demo.section("Places");
    ImGui::PushItemWidth(-FLT_MIN);
    ImGui::SliderFloat("##spacing", &objects.spacing, 1.0f, 8.0f, "a cell every %.1f m", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderFloat("##jitter", &objects.jitter, 0.0f, 1.0f, "jitter %.2f", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderFloat("##keep", &objects.keep, 0.0f, 1.0f, "%.2f of the cells used", ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("%u places, at least %.1f m apart", n, static_cast<double>(procgen::minDistance(objects)));
    demo.section("What stands there (weights)");
    for (int k = 0; k < 3; ++k) {
        ImGui::PushID(k);
        char format[48];
        std::snprintf(format, sizeof(format), "%s: %%d (%u)", kKinds[k], counts[k]);
        ImGui::SliderInt("##weight", &weight[k], 0, 10, format);
        ImGui::PopID();
    }
    ImGui::PopItemWidth();
    mkkit::checkbox("Grass layer", &showGrass);
    mkkit::checkbox("Show the cells", &showCells);
    demo.endSide();

    demo.lookFor({{"Go to seed 8 and back to 7", "The same map again, down to the last tree."},
                  {"Lower the share of cells used", "Places disappear; the ones that stay don't move."},
                  {"Turn the grass off", "Nothing else changes: each layer draws from its own seed."}});
    demo.code("Vec3 points[kMaxTrees];                                          // once, when the match starts\n"
              "const u32 n = procgen::scatter(area, tuning.trees, procgen::subSeed(world.state.seed, kTreeLayer), points, kMaxTrees);\n"
              "mealkit::Pcg32 rng(procgen::subSeed(world.state.seed, kKindLayer));\n"
              "for (u32 i = 0; i < n; ++i) spawn(world, procgen::pickWeighted(rng, weights, kKinds), points[i]);");
}
