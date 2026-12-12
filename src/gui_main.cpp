// SDL3 and Dear ImGui desktop front end.
#include <cachescope/benchmark.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

namespace {

using cachescope::BenchmarkResult;
using Path = std::filesystem::path;

struct SharedState {
    std::mutex mutex;
    std::optional<BenchmarkResult> result;
    std::optional<cachescope::ReportPaths> reports;
    cachescope::Progress progress;
    std::string error;
    std::atomic<bool> running{false};
    std::atomic<bool> cancel{false};
};

Path utf8_path(std::string_view value) {
    return Path(std::u8string(value.begin(), value.end()));
}

std::string utf8_string(const Path& path) {
    const auto text = path.generic_u8string();
    return {text.begin(), text.end()};
}

Path default_results_folder() {
    if (const char* documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS); documents && *documents) {
        return utf8_path(documents) / "CacheScope" / "results";
    }
    if (char* data = SDL_GetPrefPath("CacheScope", "CacheScope")) {
        const auto path = utf8_path(data) / "results";
        SDL_free(data);
        return path;
    }
    return std::filesystem::current_path() / "results";
}

bool open_path(const Path& path) {
    const auto name = utf8_string(std::filesystem::absolute(path));
    std::string url = name.starts_with('/') ? "file://" : "file:///";
    if (name.starts_with("//")) url = "file:";  // Windows network path
    constexpr char digits[] = "0123456789ABCDEF";
    for (const unsigned char c : name) {
        const bool plain = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                           (c >= '0' && c <= '9') || std::string_view("/:-._~").find(c) != std::string_view::npos;
        if (plain) url += static_cast<char>(c);
        else {
            url += '%';
            url += digits[c >> 4];
            url += digits[c & 15];
        }
    }
    return SDL_OpenURL(url.c_str());
}

void apply_style(float display_scale) {
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(24, 18);
    style.FramePadding = ImVec2(12, 7);
    style.CellPadding = ImVec2(9, 6);
    style.ItemSpacing = ImVec2(12, 10);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.FrameRounding = 5;
    style.TabRounding = 5;
    style.GrabRounding = 4;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(.05f, .08f, .12f, 1);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(.10f, .15f, .21f, 1);
    style.Colors[ImGuiCol_Header] = ImVec4(.14f, .23f, .30f, 1);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(.12f, .25f, .30f, 1);
    style.Colors[ImGuiCol_Tab] = ImVec4(.10f, .15f, .21f, 1);
    style.Colors[ImGuiCol_Button] = ImVec4(.10f, .39f, .40f, 1);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(.14f, .49f, .48f, 1);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(.10f, .33f, .35f, 1);
    style.Colors[ImGuiCol_PlotHistogram] = ImVec4(.37f, .81f, .73f, 1);
    style.ScaleAllSizes(display_scale);
    style.FontScaleDpi = display_scale;
}

constexpr ImGuiTableFlags table_flags =
    ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp;

void cache_table(const cachescope::SystemInfo& system) {
    if (system.caches.empty()) {
        ImGui::TextDisabled("Cache geometry is unavailable on this system.");
        return;
    }
    if (system.cache_geometry_cpu >= 0) {
        ImGui::TextDisabled("Cache records visible to logical CPU %d", system.cache_geometry_cpu);
    }
    if (ImGui::BeginTable("cache-table", 6, table_flags)) {
        for (const auto* name : {"Cache", "Size", "Line", "Ways", "Shared by", "Instances"}) {
            ImGui::TableSetupColumn(name);
        }
        ImGui::TableHeadersRow();
        for (const auto& cache : system.caches) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("L%d %s", cache.level, cachescope::cache_type_name(cache.type).c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(cachescope::format_bytes(cache.size_bytes).c_str());
            ImGui::TableNextColumn();
            if (cache.line_size_bytes) ImGui::Text("%u B", cache.line_size_bytes);
            else ImGui::TextDisabled("—");
            ImGui::TableNextColumn();
            if (cache.associativity_ways == 0xFFFFFFFFu) ImGui::TextUnformatted("Full");
            else if (cache.associativity_ways) ImGui::Text("%u", cache.associativity_ways);
            else ImGui::TextDisabled("—");
            ImGui::TableNextColumn();
            if (cache.sharing_threads) ImGui::Text("%u", cache.sharing_threads);
            else ImGui::TextDisabled("—");
            ImGui::TableNextColumn();
            ImGui::Text("%u", cache.instances);
        }
        ImGui::EndTable();
    }
    for (const auto& note : system.notes) ImGui::TextWrapped("%s", note.c_str());
}

void plot_latency(const BenchmarkResult& result) {
    const auto* series = result.find("dependent_latency");
    if (!series || series->points.size() < 2) return;
    const auto& points = series->points;
    const auto first = std::log2(static_cast<double>(points.front().working_set_bytes));
    const auto last = std::log2(static_cast<double>(points.back().working_set_bytes));
    if (first == last) return;

    const auto font = ImGui::GetFontSize();
    const auto top = ImGui::GetCursorScreenPos();
    const auto width = ImGui::GetContentRegionAvail().x;
    const auto height = font * 11.0f;
    ImGui::InvisibleButton("latency-chart", ImVec2(width, height));
    if (width < 12 * font) return;
    ImDrawList& draw = *ImGui::GetWindowDrawList();
    const auto left = top.x + font * 3.5f;
    const auto right = top.x + width - font * 2;
    const auto bottom = top.y + height - font * 1.8f;
    const auto plot_top = top.y + font;
    double peak = 1.0;
    for (const auto& point : points) peak = std::max(peak, point.ns_per_access.p95);
    auto x = [&](std::uint64_t bytes) {
        return left + (right - left) * static_cast<float>((std::log2(static_cast<double>(bytes)) - first) /
                                                         (last - first));
    };
    auto y = [&](double ns) { return bottom - (bottom - plot_top) * static_cast<float>(ns / peak); };
    constexpr ImU32 muted = IM_COL32(142, 162, 179, 255);
    constexpr ImU32 grid = IM_COL32(53, 70, 87, 255);
    constexpr ImU32 teal = IM_COL32(96, 218, 191, 255);
    const std::array labels{0.0, peak / 2, peak};
    for (const auto value : labels) {
        char label[24]{};
        std::snprintf(label, sizeof(label), "%.1f", value);
        draw.AddLine(ImVec2(left, y(value)), ImVec2(right, y(value)), grid);
        draw.AddText(ImVec2(top.x, y(value) - font * .5f), muted, label);
    }
    const auto first_label = cachescope::format_bytes(points.front().working_set_bytes);
    const auto last_label = cachescope::format_bytes(points.back().working_set_bytes);
    draw.AddText(ImVec2(left, bottom + 5), muted, first_label.c_str());
    draw.AddText(ImVec2(right - ImGui::CalcTextSize(last_label.c_str()).x, bottom + 5), muted, last_label.c_str());

    for (std::size_t i = 1; i < points.size(); ++i) {
        const auto& a = points[i - 1];
        const auto& b = points[i];
        draw.AddLine(ImVec2(x(a.working_set_bytes), y(a.ns_per_access.median)),
                     ImVec2(x(b.working_set_bytes), y(b.ns_per_access.median)), teal, 2);
    }
    if (ImGui::IsItemHovered()) {
        const auto hover_x = ImGui::GetMousePos().x;
        const auto point = std::min_element(points.begin(), points.end(), [&](const auto& a, const auto& b) {
            return std::abs(x(a.working_set_bytes) - hover_x) < std::abs(x(b.working_set_bytes) - hover_x);
        });
        const auto tip = ImVec2(x(point->working_set_bytes), y(point->ns_per_access.median));
        draw.AddLine(ImVec2(tip.x, plot_top), ImVec2(tip.x, bottom), muted);
        draw.AddCircleFilled(tip, 4, teal);
        ImGui::SetTooltip("%s  |  %.2f ns/access\np05–p95  %.2f–%.2f ns  |  %zu samples",
                          cachescope::format_bytes(point->working_set_bytes).c_str(),
                          point->ns_per_access.median, point->ns_per_access.p05, point->ns_per_access.p95,
                          point->ns_per_access.sample_count);
    }
}

void result_view(const BenchmarkResult& result) {
    if (result.cancelled) ImGui::TextColored(ImVec4(1, .75f, .42f, 1), "Run cancelled. Partial data saved.");
    const auto placement = result.system.affinity_applied
                               ? "CPU " + std::to_string(result.system.pinned_cpu) : "Scheduler placement";
    ImGui::TextDisabled("%s  |  %s  |  %.1f seconds", result.config.preset.c_str(), placement.c_str(),
                        result.duration_seconds);

    if (ImGui::BeginTable("summary-table", 6, table_flags)) {
        for (const auto* header : {"Region", "Working set", "Latency  ns", "Read  GiB/s", "Write  GiB/s", "Copy  GiB/s"}) {
            ImGui::TableSetupColumn(header);
        }
        ImGui::TableHeadersRow();
        for (const auto& level : result.level_summary) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(level.label.c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(cachescope::format_bytes(level.representative_working_set_bytes).c_str());
            for (const double value : {level.latency_ns, level.sequential_read_gib_s,
                                       level.sequential_write_gib_s, level.copy_gib_s}) {
                ImGui::TableNextColumn();
                if (value > 0.0) ImGui::Text("%.2f", value);
                else ImGui::TextDisabled("—");
            }
        }
        ImGui::EndTable();
    }

    ImGui::SeparatorText("Dependent latency  ·  ns/access");
    ImGui::TextDisabled("Working set on a log2 scale. Hover to inspect a measured point.");
    plot_latency(result);
    if (!result.warnings.empty()) {
        ImGui::SeparatorText("Run notes");
        for (const auto& warning : result.warnings) ImGui::TextWrapped("%s", warning.c_str());
    }
}

void run_to_folder(SharedState& state, cachescope::BenchmarkConfig config, const Path& folder) {
    try {
        // Resolve the destination before timing so a path error is immediate.
        std::filesystem::create_directories(folder);
        auto result = cachescope::run_benchmark(std::move(config), [&](const cachescope::Progress& progress) {
            std::lock_guard lock(state.mutex);
            state.progress = progress;
            return !state.cancel.load();
        });
        {
            std::lock_guard lock(state.mutex);
            state.progress.stage = "Exporting reports";
            state.progress.detail.clear();
        }
        auto reports = cachescope::write_reports(result, folder);
        std::lock_guard lock(state.mutex);
        state.result = std::move(result);
        state.reports = std::move(reports);
    } catch (const std::exception& error) {
        std::lock_guard lock(state.mutex);
        state.error = error.what();
    }
    state.running.store(false);
}

} // namespace

int main(int argc, char** argv) {
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke-test";
    auto init_error = [&](const char* message, SDL_Window* window = nullptr) {
        std::fprintf(stderr, "%s: %s\n", message, SDL_GetError());
        if (!smoke) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, message, SDL_GetError(), window);
    };
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        init_error("CacheScope could not start");
        return 1;
    }

#if defined(__APPLE__)
    const char* glsl = "#version 150";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#else
    const char* glsl = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow("CacheScope", 1080, 740,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) {
        init_error("CacheScope could not open a window");
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 680, 450);
    SDL_GLContext gl = SDL_GL_CreateContext(window);
    if (!gl || !SDL_GL_MakeCurrent(window, gl)) {
        init_error("CacheScope requires an OpenGL 3 context", window);
        if (gl) SDL_GL_DestroyContext(gl);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    const bool vsync = SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    float display_scale = std::max(1.0f, SDL_GetWindowDisplayScale(window));
    apply_style(display_scale);
    const bool sdl_backend = ImGui_ImplSDL3_InitForOpenGL(window, gl);
    const bool gl_backend = sdl_backend && ImGui_ImplOpenGL3_Init(glsl);

    if (!gl_backend) init_error("CacheScope could not initialize its renderer", window);
    const auto system = cachescope::detect_system();
    const char* presets[] = {"Quick", "Standard", "Deep"};
    constexpr std::array preset_keys{"quick", "standard", "deep"};
    int preset = 0;
    int cpu = -1;
    int max_mib = 0;
    bool pin = system.affinity_supported && !system.eligible_cpus.empty();
    bool extra_probes = true;
    bool show_result = false;
    std::array<char, 192> label{};
    std::array<char, 4096> folder{};
    const auto default_folder = utf8_string(default_results_folder());
    std::snprintf(folder.data(), folder.size(), "%s", default_folder.c_str());
    std::string ui_error;

    SharedState state;
    std::thread worker;
    bool done = !gl_backend;
    int exit_status = gl_backend ? 0 : 1;
    while (!done) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window))) {
                done = true;
            }
            if (event.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) {
                const auto new_scale = std::max(1.0f, SDL_GetWindowDisplayScale(window));
                if (new_scale != display_scale) {
                    ImGui::GetStyle() = ImGuiStyle{};
                    display_scale = new_scale;
                    apply_style(display_scale);
                }
            }
        }
        if (done) break;
        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(32);
            continue;
        }

        if (worker.joinable() && !state.running.load()) {
            worker.join();
            show_result = state.reports.has_value() && state.error.empty();
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);
        ImGui::Begin("CacheScope", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                           ImGuiWindowFlags_NoResize);
        ImGui::PushFont(nullptr, 27.0f);
        ImGui::TextUnformatted("CacheScope");
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::TextDisabled("v%s", cachescope::kVersion.data());
        ImGui::TextDisabled("%s  |  %s  |  %d-bit", system.cpu_name.c_str(), system.architecture.c_str(), system.pointer_bits);

        if (ImGui::BeginTabBar("workspace")) {
            if (ImGui::BeginTabItem("Benchmark")) {
                ImGui::Spacing();
                ImGui::TextWrapped("Run on an idle system with a stable power profile. Start with Quick for a preview.");
                const bool running = state.running.load();
                ImGui::BeginDisabled(running);
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 13);
                ImGui::Combo("Preset", &preset, presets, 3);
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 13);
                ImGui::InputInt("Maximum MiB (0 = automatic)", &max_mib);
                max_mib = std::clamp(max_mib, 0, static_cast<int>(cachescope::kMaxWorkingSetBytes / (1024 * 1024)));
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 19);
                ImGui::InputTextWithHint("Run label", "Optional machine or workload label", label.data(), label.size());

                const bool can_pin = system.affinity_supported && !system.eligible_cpus.empty();
                ImGui::BeginDisabled(!can_pin);
                ImGui::Checkbox("Pin benchmark thread", &pin);
                ImGui::EndDisabled();
                if (can_pin && pin) {
                    const std::string selected = cpu < 0 ? "Automatic" : "CPU " + std::to_string(cpu);
                    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 13);
                    if (ImGui::BeginCombo("Logical CPU", selected.c_str())) {
                        if (ImGui::Selectable("Automatic", cpu < 0)) cpu = -1;
                        for (const auto id : system.eligible_cpus) {
                            if (ImGui::Selectable(("CPU " + std::to_string(id)).c_str(), cpu == id)) cpu = id;
                        }
                        ImGui::EndCombo();
                    }
                }
                ImGui::Checkbox("Include additional probes for this preset", &extra_probes);
                ImGui::SeparatorText("Export location");
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##folder", "Results folder", folder.data(), folder.size());
                const bool start = ImGui::Button("Run benchmark");
                ImGui::EndDisabled();

                if (start) {
                    ui_error.clear();
                    try {
                        if (!folder[0]) throw std::invalid_argument("Enter a results folder.");
                        const auto output = std::filesystem::absolute(utf8_path(folder.data()));
                        if (worker.joinable()) worker.join();
                        auto config = cachescope::preset_config(preset_keys[static_cast<std::size_t>(preset)]);
                        config.label = label.data();
                        config.maximum_working_set_bytes = static_cast<std::uint64_t>(max_mib) * 1024 * 1024;
                        config.pin_thread = pin;
                        config.preferred_cpu = pin ? cpu : -1;
                        if (!extra_probes) {
                            config.include_line_probe = config.include_stride_probe =
                                config.include_associativity_probe = config.include_tlb_probe =
                                config.include_coherency_probe = false;
                        }
                        {
                            std::lock_guard lock(state.mutex);
                            state.progress = {"Starting benchmark", {}, 0, 0};
                            state.error.clear();
                        }
                        state.cancel.store(false);
                        state.running.store(true);
                        worker = std::thread(run_to_folder, std::ref(state), std::move(config), output);
                    } catch (const std::exception& error) {
                        state.running.store(false);
                        ui_error = error.what();
                    }
                }
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Hardware")) {
                ImGui::Spacing();
                ImGui::TextWrapped("%s · %s · %u logical CPUs · %s pages", system.operating_system.c_str(),
                                   system.compiler.c_str(), system.logical_cpus,
                                   cachescope::format_bytes(system.page_size_bytes).c_str());
                ImGui::SeparatorText("Cache geometry");
                cache_table(system);
                ImGui::EndTabItem();
            }
            const auto result_flags = show_result ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem("Results", nullptr, result_flags)) {
                std::lock_guard lock(state.mutex);
                ImGui::Spacing();
                if (state.result && state.reports) {
                    const auto& html = state.reports->html;
                    if (ImGui::Button("Open HTML report") && !open_path(html)) ui_error = SDL_GetError();
                    ImGui::SameLine();
                    if (ImGui::Button("Open results folder") && !open_path(html.parent_path())) ui_error = SDL_GetError();
                    ImGui::TextWrapped("%s", utf8_string(html).c_str());
                    result_view(*state.result);
                } else {
                    ImGui::TextDisabled("Run a benchmark to view and export results.");
                }
                ImGui::EndTabItem();
            }
            show_result = false;
            ImGui::EndTabBar();
        }

        {
            std::lock_guard lock(state.mutex);
            if (state.running.load()) {
                const auto& progress = state.progress;
                const auto fraction = progress.total > 0
                                          ? static_cast<float>(progress.completed) / static_cast<float>(progress.total)
                                          : 0.0f;
                ImGui::SeparatorText("Run in progress");
                ImGui::ProgressBar(std::clamp(fraction, 0.0f, 1.0f), ImVec2(-1, 0));
                ImGui::TextWrapped("%s %s", progress.stage.c_str(), progress.detail.c_str());
                const bool cancelling = state.cancel.load();
                ImGui::BeginDisabled(cancelling);
                if (ImGui::Button(cancelling ? "Cancelling after current measurement" : "Cancel")) {
                    state.cancel.store(true);
                }
                ImGui::EndDisabled();
            }
            if (!state.error.empty()) ImGui::TextWrapped("%s", state.error.c_str());
        }
        if (!ui_error.empty()) ImGui::TextWrapped("%s", ui_error.c_str());
        ImGui::End();
        ImGui::Render();

        int width = 0, height = 0;
        SDL_GetWindowSizeInPixels(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(.05f, .08f, .12f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        if (!SDL_GL_SwapWindow(window)) {
            init_error("CacheScope could not present its window", window);
            done = true;
            exit_status = 1;
        }
        if (smoke) done = true;
        if (!vsync) SDL_Delay(16);
    }

    state.cancel.store(true);
    if (worker.joinable()) worker.join();
    if (gl_backend) ImGui_ImplOpenGL3_Shutdown();
    if (sdl_backend) ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exit_status;
}
