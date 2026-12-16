#include "SensorAnalyzer.hpp"
#include <string>
#include <utility>

namespace analysis {
    SensorAnalyzer::SensorAnalyzer(SensorKey key, double min, double max, std::unique_ptr<ThresholdStrategy> threshold, std::vector<std::unique_ptr<AnalysisStrategy>> strategies) : key_(std::move(key)), min_(min), max_(max), threshold_(std::move(threshold)), strategies_(std::move(strategies)) {}

    SensorState SensorAnalyzer::process(const Sample<double>& sample, std::vector<Event>& events) {
        last_value_ = sample.value;
        last_arrival_ = sample.reception_time;

        for (auto& s : strategies_)
            s->add(sample);

        changeState(threshold_->evaluate(sample.value, min_, max_), sample.reception_time, events);
        return state_;
    }

    void SensorAnalyzer::checkTimeout(TimePoint now, std::chrono::milliseconds staleAfter, std::chrono::milliseconds offlineAfter, std::vector<Event> & events) {
        if (!last_arrival_ || state_ == SensorState::Offline)
            return;
        const auto silence = now - *last_arrival_;
        if (silence > offlineAfter)
            changeState(SensorState::Offline, now, events);
        else if (silence > staleAfter && state_ != SensorState::Stale)
            changeState(SensorState::Stale, now, events);
    }

    void SensorAnalyzer::setOffline(TimePoint at, std::vector<Event>& events) {
        changeState(SensorState::Offline, at, events);
    }

    void SensorAnalyzer::changeState(SensorState next, TimePoint at, std::vector<Event>& events) {
        if (next == state_)
            return;
        
        Event e;
        e.type = EventType::StateChanged;
        e.key = key_;
        e.from = state_;
        e.to = next;
        e.value = last_value_;
        e.at = at;
        e.message = key_.sensor_id + ": " + toString(state_) + " -> " + toString(next);
        events.push_back(std::move(e));

        state_ = next;
    }

    std::vector<AnalysisResult> SensorAnalyzer::results() const {
        std::vector<AnalysisResult> out;
        out.reserve(strategies_.size());
        for (const auto& s : strategies_)
            out.push_back(s->analysis());
        return out;
    }

    void SensorAnalyzer::reset() {
        for(auto& s : strategies_)
            s->reset();
        threshold_->reset();
    }
}