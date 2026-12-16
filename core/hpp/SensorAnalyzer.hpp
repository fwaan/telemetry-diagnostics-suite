#pragma once
#include <chrono>
#include <memory>
#include <optional>
#include <vector>
#include "AnalysisStrategy.hpp"
#include "AnalysisTypes.hpp"
#include "ThresholdStrategy.hpp"
#include "AnalysisResult.hpp"
#include "Sample.hpp"

namespace analysis{
    /**
     * @class SensorAnalyzer
     * @brief strategy context: each sensor has one with its limits, status and analysis
     */

    class SensorAnalyzer {
        public:
        SensorAnalyzer(SensorKey key, double min, double max, std::unique_ptr<ThresholdStrategy> threshold, std::vector<std::unique_ptr<AnalysisStrategy>> strategies);

        SensorState process(const Sample<double>& sample, std::vector<Event>& events);

        void checkTimeout(TimePoint now, std::chrono::milliseconds staleAfter, std::chrono::milliseconds offlineAfter, std::vector<Event>& events);

        void setOffline(TimePoint at, std::vector<Event>& events);

        std::vector<AnalysisResult> results() const;
        void reset();

        const SensorKey& key() const { return key_; }
        double min() const { return min_; }
        double max() const { return max_; }
        SensorState state() const { return state_; }
        double lastValue() const { return last_value_; }
        std::optional<TimePoint> lastArrival() const { return last_arrival_; }

        private:
        void changeState(SensorState next, TimePoint at, std::vector<Event>& events);

        SensorKey key_;
        double min_;
        double max_;
        SensorState state_ = SensorState::Offline;
        double last_value_ = 0.0;
        std::optional<TimePoint> last_arrival_;
        std::unique_ptr<ThresholdStrategy> threshold_;
        std::vector<std::unique_ptr<AnalysisStrategy>> strategies_;
    };
}