#include "predictors.hpp"

#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

struct PredictorRunner {
    std::unique_ptr<BranchPredictor> predictor;
    uint64_t mispredictions = 0;
};

static bool parse_line(std::string_view line, uint64_t& pc, bool& taken) {
    std::size_t i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    if (i >= line.size() || line[i] == '#') return false;

    std::size_t pc_start = i;
    while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != ',') ++i;
    std::string_view pc_tok = line.substr(pc_start, i - pc_start);
    if (pc_tok.starts_with("0x") || pc_tok.starts_with("0X")) {
        pc_tok.remove_prefix(2);
    }

    auto [ptr, ec] = std::from_chars(pc_tok.data(), pc_tok.data() + pc_tok.size(), pc, 16);
    if (ec != std::errc{}) return false;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == ',')) ++i;
    if (i >= line.size()) return false;

    char c = line[i];
    if (c == '1' || c == 'T' || c == 't') {
        taken = true;
        return true;
    }
    if (c == '0' || c == 'N' || c == 'n') {
        taken = false;
        return true;
    }
    return false;
}

static std::vector<PredictorRunner> create_predictors() {
    std::vector<PredictorRunner> runners;
    runners.push_back({std::make_unique<StaticPredictor>(true)});
    runners.push_back({std::make_unique<StaticPredictor>(false)});

    constexpr std::array<std::size_t, 4> kSizes = {64, 256, 1024, 4096};
    for (std::size_t sz : kSizes) {
        runners.push_back({std::make_unique<OneBitPredictor>(sz)});
    }
    for (std::size_t sz : kSizes) {
        runners.push_back({std::make_unique<TwoBitPredictor>(sz)});
    }
    return runners;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <output_csv> <trace_file_1> [trace_file_2 ...]\n";
        return 1;
    }

    const fs::path out_path = argv[1];
    if (out_path.has_parent_path()) {
        fs::create_directories(out_path.parent_path());
    }

    std::ofstream csv(out_path);
    if (!csv) {
        std::cerr << "Error: cannot open output file " << out_path << '\n';
        return 1;
    }

    csv << "trace,predictor,table_size,total_branches,mispredictions,"
           "accuracy_pct,mispred_rate_pct,penalty_3cyc,penalty_15cyc\n";

    constexpr uint64_t kClassicPenalty = 3;
    constexpr uint64_t kModernPenalty = 15;

    for (int arg = 2; arg < argc; ++arg) {
        const fs::path trace_path = argv[arg];
        std::ifstream fin(trace_path);
        if (!fin) {
            std::cerr << "Error: cannot open trace file " << trace_path << '\n';
            return 1;
        }

        auto runners = create_predictors();
        uint64_t total_branches = 0;
        std::string line;
        uint64_t pc = 0;
        bool taken = false;

        while (std::getline(fin, line)) {
            if (!parse_line(line, pc, taken)) continue;
            ++total_branches;
            for (auto& r : runners) {
                if (r.predictor->predict(pc) != taken) {
                    ++r.mispredictions;
                }
                r.predictor->update(pc, taken);
            }
        }

        const std::string trace_name = trace_path.filename().string();
        std::cout << "\n=== Trace: " << trace_name
                  << " (" << total_branches << " branches) ===\n";
        std::cout << std::left << std::setw(18) << "Predictor"
                  << std::right << std::setw(8) << "Size"
                  << std::setw(12) << "Accuracy%"
                  << std::setw(14) << "Mispreds"
                  << std::setw(16) << "Loss(15 cyc)\n";

        for (const auto& r : runners) {
            double acc = total_branches
                             ? 100.0 * static_cast<double>(total_branches - r.mispredictions) /
                                   static_cast<double>(total_branches)
                             : 0.0;
            double miss_rate = 100.0 - acc;
            uint64_t pen3 = r.mispredictions * kClassicPenalty;
            uint64_t pen15 = r.mispredictions * kModernPenalty;

            std::cout << std::left << std::setw(18) << r.predictor->name()
                      << std::right << std::setw(8) << r.predictor->table_size()
                      << std::fixed << std::setprecision(2)
                      << std::setw(12) << acc
                      << std::setw(14) << r.mispredictions
                      << std::setw(16) << pen15 << '\n';

            csv << trace_name << ','
                << r.predictor->name() << ','
                << r.predictor->table_size() << ','
                << total_branches << ','
                << r.mispredictions << ','
                << std::fixed << std::setprecision(4)
                << acc << ','
                << miss_rate << ','
                << pen3 << ','
                << pen15 << '\n';
        }
    }

    std::cout << "\nSaved results to " << out_path << '\n';
    return 0;
}