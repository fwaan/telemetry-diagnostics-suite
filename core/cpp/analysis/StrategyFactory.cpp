#include "StrategyFactory.hpp"

namespace analysis {

    std::unique_ptr<ThresholdStrategy> StrategyFactory::makeThreshold(const SensorConfig& config) const {
        switch (config.threshold) {
        case ThresholdKind::Fixed:      return std::make_unique<FixedLimits>();
        case ThresholdKind::Hysteresis: return std::make_unique<Hysteresis>(config.threshold_param);
        case ThresholdKind::Margin:     break;
        }
        return std::make_unique<MarginLimits>(config.threshold_param);
    }

    std::vector<std::unique_ptr<AnalysisStrategy>> StrategyFactory::makeAnalyses(const SensorConfig& config) const {
        std::vector<std::unique_ptr<AnalysisStrategy>> out;
        for (const auto kind : config.analyses) {
            switch (kind) {
            case AnalysisKind::MinMax:     out.push_back(std::make_unique<MinMax>()); break;
            case AnalysisKind::MeanStdDev: out.push_back(std::make_unique<MeanStdDev>()); break;
            case AnalysisKind::Median:     out.push_back(std::make_unique<Median>()); break;
            case AnalysisKind::Peaks:      out.push_back(std::make_unique<PeakDetector>()); break;
            }
        }
        return out;
    }

    std::vector<std::unique_ptr<TerminationCriterion>> StrategyFactory::makeCriteria(const SessionConfig& config) const {
        std::vector<std::unique_ptr<TerminationCriterion>> out;
        // order matters: the first wins over the others(abort is above all)
        for (const auto& a : config.abort)
            out.push_back(std::make_unique<AbortThreshold>(a));
        if (config.max_gap)
            out.push_back(std::make_unique<MaxGap>(*config.max_gap, config.gap_per_sensor));
        if (config.duration)
            out.push_back(std::make_unique<TimeLimit>(*config.duration));
        if (config.packet_count)
            out.push_back(std::make_unique<PacketCount>(*config.packet_count, config.packets_per_sensor));
        return out;
    }

    std::unique_ptr<OutcomeStrategy> StrategyFactory::makeOutcome(const SessionConfig& config) const {
        if (config.zero_tolerance)
            return std::make_unique<ZeroTolerance>();
        return std::make_unique<PercentOutOfLimits>(config.min_samples, config.max_out_ratio);
    }

}