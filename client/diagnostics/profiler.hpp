#pragma once
#include "environment.hpp"
#include "preview.hpp"
#include <windows.h>
#include <psapi.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <array>
#include <string_view>

namespace clearing {
struct Profiler {
    using Clock = std::chrono::steady_clock;
    static double elapsed(Clock::time_point start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }
    struct Sample {
        preview::FrameStats render;
        double copyMs{}, paintMs{}, pacingMs{};
        preview::Presentation effective{};
        std::string_view mode{};
        std::string_view surfacePath{},lightPath{};
        unsigned sources{},activeLights{},panelLot{};
        size_t flowCells{},tracers{},prepared{},sleeping{},skippedFaces{},idleSheets{},fieldMerges{};
        double probeC{},probeSmoke{},upward{},heatError{};
        double panelInner{},panelOuter{},panelRoomW{},panelOutsideW{},panelRoomJ{},panelOutsideJ{},panelEnergy{};
        size_t lightBytes{};
        double lightingMs{};
        size_t meshBytes{},triangles{},fileRead{},fileWrite{},pageBytes{},patchBlocks{};
        spatial::AtmosphereWork air;
        double interval{}, simulation{}, publish{}, draw{}, edit{}, backlog{}, remainder{};
        unsigned steps{}, advances{}, targetHz{}, queries{};
        std::array<double,3> labMs{};
        bool threeModels{};
        unsigned resident{}, inView{}, fires{}, focus{};
        size_t puffs{}, drawnPuffs{};
        size_t upload{}, placement{}, geometry{}, tracked{}, gpu{}, working{}, committed{}, links{};
        bool fixedCooling{};
        bool direct{};
        bool secondary{};
        double secondaryWatts{}, radiated{}, surfaceMs{};
        size_t opticalBytes{};
        double oxygen{}, oxygenUse{}, intensity{}, flue{}, inlet{}, panC{}, panContact{}, wallWatts{};
        double liquidKg{}, waterC{}, vapourKg{}, vapourJ{}, boilRate{}, vapourRate{}, resistance{};
        double roomVapour{}, relativeHumidity{}, glassC{}, filmKg{}, moistureOut{}, moistureOutJ{};
        double cupA{}, cupB{}, running{}, missed{}, overflow{}, rainIn{}, poured{};
        double tank{}, tapRate{}, tapArea{};
        double ironC{}, waxC{}, liquid{}, waxNet{}, waxContact{}, waxAir{}, waxFire{}, ironFire{},
            waxSecondary{};
        double absorbed[4]{};
        double exposure{}, plateToAir{}, plateFromStone{}, plateRate{};
        double conduction{}, fuel{}, burned{}, toAir{}, ventilation{};
    };
    Sample pending{};
    static constexpr size_t capacity = 600;
    std::array<Sample, capacity> history{};
    size_t total{};
    bool active{}, request{}, right{};
    ULONGLONG feedback{};
    bool saved{};
    double fps{}, hz{}, p50{}, p95{}, p99{}, worst{}, meanTick{}, meanDraw{}, lastPublication{};
    std::string cap;
    preview::Presentation requested{};
    std::array<double,3> labUs{};
    size_t lastBytes{};
    const Sample &last() const { return history[(total + capacity - 1) % capacity]; }
    void toggle() {
        active = !active;
        request = false;
        if (active) {
            total = 0;
            history.back() = {};
            pending = {};
            lastBytes = 0;
            fps = hz = p50 = p95 = p99 = worst = meanTick = meanDraw = lastPublication = 0;
            feedback = 0;
        }
    }
    void record() {
        const bool changed = !total || pending.mode != last().mode;
        if (changed) {
            lastBytes = 0;
            lastPublication = 0;
        }
        PROCESS_MEMORY_COUNTERS_EX info{};
        info.cb = sizeof(info);
        if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&info),
                                 sizeof(info))) {
            pending.working = info.WorkingSetSize;
            pending.committed = info.PrivateUsage;
        }
        if (pending.upload || pending.placement) {
            lastBytes = pending.upload + pending.placement;
            lastPublication = pending.publish;
        }
        history[total % capacity] = pending;
        ++total;
        pending = {};
        if (!changed && total % 12)
            return;
        std::array<double, 120> times{};
        double wall = 0, sim = 0, draw = 0, advances = 0;
        labUs={};
        size_t n = 0;
        while (n < std::min(total, times.size())) {
            auto &s = history[(total - n - 1) % capacity];
            if (s.mode != last().mode || s.threeModels!=last().threeModels)
                break;
            times[n++] = s.interval;
            wall += s.interval;
            sim += s.simulation;
            advances += s.advances;
            for(size_t i=0;i<3;++i) labUs[i]+=s.labMs[i];
            draw += s.draw;
        }
        std::sort(times.begin(), times.begin() + n);
        fps = wall > 0 ? n * 1000. / wall : 0;
        hz = wall > 0 ? advances * 1000. / wall : 0;
        if(advances) for(auto &v:labUs) v*=1000/advances;
        meanTick = sim / n;
        meanDraw = draw / n;
        p50 = times[(50 * n - 1) / 100];
        p95 = times[(95 * n - 1) / 100];
        p99 = times[(99 * n - 1) / 100];
        worst = times[n - 1];
    }
    void exportCsv(const std::filesystem::path &file) {
        request = false;
        feedback = GetTickCount64() + 2500;
        saved = false;
        std::ofstream out(file);
        out << "frame,mode,interval_ms,steps,advances,target_hz,simulation_ms,publication_ms,draw_present_ms,"
               "edit_ms,backlog_ms,remainder_ms,pick_queries,geometry_upload_B,scene_items,tracked_B,vulkan_"
               "alloc_B,working_set_B,private_commit_B,air_setup_ms,flow_ms,rooms_ms,collect_ms,drift_ms,"
               "inlet_samples,cloud_visits,placement_B,contact_links,conducted_J,"
               "loaded_fuel_J,burned_J,solids_to_air_J,ventilation_loss_J,"
               "fixed_cooling,copper_exposed_fraction,copper_to_air_W,stones_to_copper_W,copper_rate_C_s,"
               "radiant_enabled,stone_a_rad_W,stone_b_rad_W,stone_c_rad_W,copper_rad_W,"
               "secondary_enabled,net_secondary_to_copper_W,internal_radiation_J,surface_prep_ms,"
               "optics_upload_B,iron_C,wax_C,wax_liquid_fraction,wax_net_W,wax_contact_W,wax_to_air_W,"
               "wax_fire_rad_W,iron_fire_rad_W,wax_secondary_W,oxygen_fraction,oxygen_m3_s,fire_fraction,"
               "flue_out_m3_s,firebox_m2,pan_C,pan_contact_W,solids_to_wall_W,"
               "water_kg,water_C,vapour_kg,vapour_J,boiling_kg_s,vapour_kg_s,resistance_m2K_W,"
               "room_vapour_kg,relative_humidity,glass_C,film_kg,moisture_net_out_kg,moisture_net_out_J,"
               "resident_houses,frustum_houses,fires,house,live_clouds,submitted_clouds,air_pairs,air_candidates,"
               "cup_a_kg,cup_b_kg,runoff_kg,missed_kg,overflow_kg,rain_in_kg,to_pan_kg,"
               "tank_kg,tap_kg_s,tap_m2,gpu_compute_ms,gpu_tail_ms,wait_ms,acquire_ms,submit_ms,"
               "present_call_ms,hud_pack_ms,cpu_copy_ms,finish_frame_ms,nodes_B,node_span_B,hud_B,"
               "readback_B,local_alloc_B,swap_images,raster_ms,surface_path,mesh_B,submitted_triangles,edit_read_B,edit_write_B,private_page_B,cut_blocks,candidates,visible,coarse,"
               "light_path,sources,lit,light_write_B,light_prepare_ms,sampled_candidates,sampled_shadows,sampled_contributions,group_tests,part_tests,region_B,region_build_ms,cpu_select_draw_ms,"
               "panel_house,panel_inner_C,panel_outer_C,room_to_panel_W,outside_to_panel_W,"
               "room_to_panel_J,outside_to_panel_J,panel_stored_J,flow_cells,smoke_records,at_fire_C,at_fire_smoke,up_m3s,field_error_J,"
               "prepared_blocks,sleeping_cells,skipped_faces,idle_panels,field_merges,lab_series_ms,lab_control_ms,lab_experimental_ms,"
               "app_cap,requested_present,effective_present,prior_pace_ms,scene_reused\n";
        for (auto i = total - std::min(total, capacity); i < total; i++) {
            auto &s = history[i % capacity];
            out << i << ',' << s.mode << ',' << s.interval << ',' << s.steps << ',' << s.advances << ','
                << s.targetHz << ',' << s.simulation << ',' << s.publish << ',' << s.draw << ',' << s.edit
                << ',' << s.backlog << ',' << s.remainder << ',' << s.queries << ',' << s.upload << ','
                << s.geometry << ',' << s.tracked << ',' << s.gpu << ',' << s.working << ',' << s.committed
                << ',' << s.air.setupMs << ',' << s.air.airflowMs << ',' << s.air.roomsMs << ','
                << s.air.collectMs << ',' << s.air.driftMs << ',' << s.air.samples << ',' << s.air.clouds
                << ',' << s.placement << ',' << s.links << ',' << s.conduction << ',' << s.fuel << ','
                << s.burned << ',' << s.toAir << ',' << s.ventilation << ',' << s.fixedCooling << ','
                << s.exposure << ',' << s.plateToAir << ',' << s.plateFromStone << ',' << s.plateRate << ','
                << s.direct;
            for (double power : s.absorbed)
                out << ',' << power;
            out << ',' << s.secondary << ',' << s.secondaryWatts << ',' << s.radiated << ',' << s.surfaceMs
                << ',' << s.opticalBytes << ',' << s.ironC << ',' << s.waxC << ',' << s.liquid << ','
                << s.waxNet << ',' << s.waxContact << ',' << s.waxAir << ',' << s.waxFire << ',' << s.ironFire
                << ',' << s.waxSecondary << ',' << s.oxygen << ',' << s.oxygenUse << ',' << s.intensity
                << ',' << s.flue << ',' << s.inlet << ',' << s.panC << ',' << s.panContact << ','
                << s.wallWatts << ',' << s.liquidKg << ',' << s.waterC << ',' << s.vapourKg << ','
                << s.vapourJ << ',' << s.boilRate << ',' << s.vapourRate << ',' << s.resistance << ','
                << s.roomVapour << ',' << s.relativeHumidity << ',' << s.glassC << ',' << s.filmKg
                << ',' << s.moistureOut << ',' << s.moistureOutJ << ',' << s.resident << ',' << s.inView
                << ',' << s.fires << ',' << s.focus << ',' << s.puffs << ',' << s.drawnPuffs
                << ',' << s.air.pairs << ',' << s.air.candidates
                << ',' << s.cupA << ',' << s.cupB << ',' << s.running << ',' << s.missed
                << ',' << s.overflow << ',' << s.rainIn << ',' << s.poured
                << ',' << s.tank << ',' << s.tapRate << ',' << s.tapArea
                << ',' << s.render.computeMs << ',' << s.render.transferMs << ',' << s.render.waitMs
                << ',' << s.render.acquireMs << ',' << s.render.submitMs << ',' << s.render.presentMs
                << ',' << s.render.overlayMs << ',' << s.copyMs << ',' << s.paintMs
                << ',' << s.render.nodeBytes << ',' << s.render.reservedNodeBytes << ',' << s.render.overlayBytes
                << ',' << s.render.readbackBytes << ',' << s.render.localBytes << ',' << s.render.images
                << ',' << s.render.rasterMs << ',' << s.surfacePath << ',' << s.meshBytes << ',' << (s.render.candidates?s.render.triangles:s.triangles)
                << ',' << s.fileRead << ',' << s.fileWrite << ',' << s.pageBytes << ',' << s.patchBlocks << ',' << s.render.candidates
                << ',' << s.render.visible << ',' << s.render.coarse
                << ',' << s.lightPath << ',' << s.sources << ',' << s.activeLights << ',' << s.lightBytes
                << ',' << s.lightingMs << ',' << s.render.lightVisits << ',' << s.render.shadowRays
                << ',' << s.render.lightHits
                << ',' << s.render.groupTests << ',' << s.render.partTests << ',' << s.render.regionBytes
                << ',' << s.render.regionBuildMs << ',' << s.render.selectionMs;
            auto precision=out.precision(12);
            out << ',' << s.panelLot << ',' << s.panelInner << ',' << s.panelOuter << ',' << s.panelRoomW
                << ',' << s.panelOutsideW << ',' << s.panelRoomJ << ',' << s.panelOutsideJ
                << ',' << s.panelEnergy << ',' << s.flowCells << ',' << s.tracers << ',' << s.probeC
                << ',' << s.probeSmoke << ',' << s.upward << ',' << s.heatError
                << ',' << s.prepared << ',' << s.sleeping << ',' << s.skippedFaces
                << ',' << s.idleSheets << ',' << s.fieldMerges
                << ',' << s.labMs[0] << ',' << s.labMs[1] << ',' << s.labMs[2]
                << ',' << cap << ',' << preview::name(requested) << ',' << preview::name(s.effective) << ',' << s.pacingMs << ',' << s.render.reusedScene << '\n';
            out.precision(precision);
        }
        out.close();
        saved = bool(out);
    }
};
} // namespace clearing
