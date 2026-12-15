#pragma once
#include <chrono>
#include <optional>
#include <string>
#include "SensorKey.hpp"

namespace analysis {
    
    using TimePoint = std::chrono::system_clock::time_point;

    enum class SensorState {
        Ok,
        Warning,
        Critical,
        Offline,
        Stale
    };

    enum class Outcome {
        Pass,
        Fail,
        Inconclusive
    };

    enum class EventType {
        StateChanged,
        SessionStarted,
        SessionEnded
    };

    /**
    * @struct Event
    * @brief something triggered an event(eg: a sensor went over their limits)
     */
    struct Event {
        EventType type = EventType::StateChanged;
        SensorKey key;
        SensorState from = SensorState::Offline;
        SensorState to = SensorState::Offline;
        double value = 0.0;
        TimePoint at;
        std::string message;
        std::optional<Outcome> outcome;
    };

    constexpr const char* toString(SensorState s){
        switch (s) {
            case SensorState::Ok: return "OK";
            case SensorState::Warning: return "WARNING";
            case SensorState::Critical: return "CRITICAL";
            case SensorState::Offline: return "OFFLINE";
            case SensorState::Stale: return "STALE";
        }
        return "?";
    }

    constexpr const char* toString(Outcome o) {
        switch (o) {
            case Outcome::Pass: return "PASS";
            case Outcome::Fail: return "FAIL";
            case Outcome::Inconclusive: return "INCONCLUSIVE";
        }
        return "?";
    }
}