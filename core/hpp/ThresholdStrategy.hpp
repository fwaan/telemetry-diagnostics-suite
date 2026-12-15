#pragma once
#include "AnalysisTypes.hpp"

namespace analysis {
    /**
     * @class ThresholdStrategy
     * @brief Strategy: makes up a sensor status based on value and limits
     */

    class ThresholdStrategy {
        public:
        virtual ~ThresholdStrategy() = default;
        virtual SensorState evaluate(double value, double min, double max) = 0;
        virtual void reset() {}
    };

    //hard limits, out of them = CRITICAL, otherwise OK
    class FixedLimits final : public ThresholdStrategy {
        public:
        SensorState evaluate(double value, double min, double max) override;
    };

    //hard limits but with margins, while within the limits' margins it will be WARNING, otherwise ok, out of limits = CRITICAL (like fixedlimits)
    class MarginLimits final : public ThresholdStrategy {
        public:
        explicit MarginLimits(double margin = 0.10);
        SensorState evaluate(double value, double min, double max) override;

        private:
        double margin_;
    };

    //once out of the limits it only goes back to OK if it's in between band * range.
    class Hysteresis final : public ThresholdStrategy {
        public:
        explicit Hysteresis(double band = 0.05);
        SensorState evaluate(double value, double min, double max) override;
        void reset() override;

        private:
        double band_;
        bool out_ = false;
    };
}