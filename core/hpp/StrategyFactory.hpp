#pragma once
#include <memory>
#include <vector>
#include "AnalysisStrategy.hpp"
#include "SessionConfig.hpp"
#include "TestSession.hpp"
#include "ThresholdStrategy.hpp"

namespace analysis {

    /**
     * @class StrategyFactory
     * @brief Factory for the strategy, creates the strategy based on the user configuration
     */
    class StrategyFactory {
    public:
        std::unique_ptr<ThresholdStrategy> makeThreshold(const SensorConfig& config) const;
        std::vector<std::unique_ptr<AnalysisStrategy>> makeAnalyses(const SensorConfig& config) const;
        std::vector<std::unique_ptr<TerminationCriterion>> makeCriteria(const SessionConfig& config) const;
        std::unique_ptr<OutcomeStrategy> makeOutcome(const SessionConfig& config) const;
    };

}