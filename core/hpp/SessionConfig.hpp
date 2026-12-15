#pragma once
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "SensorKey.hpp"

namespace analysis {
    enum class ThresholdKind {
        Fixed,
        Margin,
        Hysteresis
    };
    enum class AnalysisKind {
        MinMax,
        MeanStdDev,
        Median,
        Peaks
    };

    struct SensorConfig {
        SensorKey key;
        double min = 0.0;
        double max = 0.0;
        ThresholdKind threshold = ThresholdKind::Margin;
        double threshold_param = 0.10;
        std::vector<AnalysisKind> analyses{AnalysisKind::MinMax, AnalysisKind::MeanStdDev};
    };

    struct AbortLimits {
        SensorKey key;
        double min = 0.0;
        double max = 0.0;
    };

    struct SessionConfig {
        std::string device_id;
        std::string operator_name;

        std::optional<std::chrono::seconds> duration;
        std::optional<std::uint64_t> packet_count;
        bool packets_per_sensor = false;
        std::optional<std::chrono::seconds> max_gap;
        bool gap_per_sensor = false;
        std::vector<AbortLimits> abort;

        bool zero_tolerance = false;
        std::uint64_t min_samples = 10;
        double max_out_ratio = 0.05;
    };
}