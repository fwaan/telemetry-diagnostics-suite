#include "ThresholdStrategy.hpp"

namespace analysis {
    SensorState FixedLimits::evaluate(double value, double min, double max) {
        return (value < min || value > max) ? SensorState::Critical : SensorState::Ok;
    }
    
    MarginLimits::MarginLimits(double margin) : margin_(margin) {}

    SensorState MarginLimits::evaluate(double value, double min, double max) {
        if (value < min || value > max)
            return SensorState::Critical;
        const double m = (max - min) * margin_;
        if (value < min + m || value > max - m)
            return SensorState::Warning;
        return SensorState::Ok;
    }

    Hysteresis::Hysteresis(double band) : band_(band) {}

    SensorState Hysteresis::evaluate(double value, double min, double max) {
        const double b = (max - min) * band_;
        if (!out_ && (value < min || value > max))
            out_ = true;
        else if (out_ && value > min + b && value < max - b)
            out_ = false;
        return out_ ? SensorState::Critical : SensorState::Ok;
    }

    void Hysteresis::reset() {
        out_ = false;
    }
}