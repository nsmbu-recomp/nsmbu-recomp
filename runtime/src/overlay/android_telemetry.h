#pragma once
#include "core/env.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace overlay {
struct AndroidTelemetry {
    double busy = -1;
    std::vector<std::pair<std::string, double>> temperatures;
    static bool number(const std::filesystem::path& path, double& value) {
        FILE* f = fopen(path.string().c_str(), "r");
        if (!f) return false;
        bool ok = fscanf(f, "%lf", &value) == 1 && std::isfinite(value);
        fclose(f); return ok;
    }
    void read_cxx(const std::filesystem::path& root) {
        busy = -1; temperatures.clear();

        auto kgsl = root / "class/kgsl/kgsl-3d0/gpubusy";
        if (FILE* f = fopen(kgsl.string().c_str(), "r")) {
            double active = 0, total = 0;
            if (fscanf(f, "%lf %lf", &active, &total) == 2 && total > 0 && active >= 0 && active <= total)
                busy = 100 * active / total;
            fclose(f);
        }

        std::error_code ec;
        if (busy < 0) for (const auto& entry : std::filesystem::directory_iterator(root / "class/devfreq", ec)) {
            auto name = entry.path().filename().string();
            if (name.find("gpu") == std::string::npos && name.find("mali") == std::string::npos) continue;
            double value;
            if (number(entry.path() / "load", value) && value >= 0 && value <= 100) { busy = value; break; }
        }
        ec.clear();
        for (const auto& entry : std::filesystem::directory_iterator(root / "class/thermal", ec)) {
            if (!entry.path().filename().string().starts_with("thermal_zone")) continue;
            char type[80] = {};
            FILE* f = fopen((entry.path() / "type").string().c_str(), "r");
            if (!f) continue;
            bool ok = fscanf(f, "%79s", type) == 1; fclose(f);
            std::string name(type);
            if (!ok || (name.find("gpu") == std::string::npos && name.find("cpu") == std::string::npos &&
                        name.find("soc") == std::string::npos)) continue;
            double value;
            if (number(entry.path() / "temp", value) && value >= -40000 && value <= 200000)
                temperatures.emplace_back(name, value / 1000);
            if (temperatures.size() == 8) break;
        }
    }

    bool odin_take_read(const char* root, double* busy, char names[][80], double* values, int* count) const;
    void odin_compare_read(const char* root, double busy, const std::vector<std::pair<std::string, double>>& temperatures) const;

    void read(const std::filesystem::path& root = "/sys") {
        const std::string text = root.string();
        NSMBU_IF_ODIN(env::odin_bodies_on() && text.size() <= 4000) {
            double next = -1;
            char names[8][80] = {};
            double values[8] = {};
            int count = 0;
            if (odin_take_read(text.c_str(), &next, names, values, &count)) {
                busy = next;
                temperatures.clear();
                for (int i = 0; i < count && i < 8; ++i)
                    temperatures.emplace_back(names[i], values[i]);
                return;
            }
        }
        read_cxx(root);
        env::odin_only_note_fallback();
        NSMBU_IF_ODIN(text.size() <= 4000 && env::odin_compare_on())
            odin_compare_read(text.c_str(), busy, temperatures);
    }
};
}
