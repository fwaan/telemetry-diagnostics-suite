#include "Analysis.hpp"

#include <utility>

namespace analysis {

    Analysis::Analysis(std::chrono::milliseconds staleAfter, std::chrono::milliseconds offlineAfter)
        : stale_after_(staleAfter), offline_after_(offlineAfter) {}

    void Analysis::setEventListener(EventListener listener) {
        std::lock_guard lock(mux_);
        listener_ = std::move(listener);
    }

    void Analysis::configureSensor(const SensorConfig& config) {
        std::lock_guard lock(mux_);
        analyzers_.insert_or_assign(
            config.key,
            SensorAnalyzer(config.key, config.min, config.max,
                        factory_.makeThreshold(config), factory_.makeAnalyses(config)));
    }

    void Analysis::removeSensor(const SensorKey& key) {
        std::lock_guard lock(mux_);
        analyzers_.erase(key);
    }

    void Analysis::process(const Sample<double>& sample) {
        std::vector<Event> events;
        {
            std::lock_guard lock(mux_);
            const auto it = analyzers_.find(sample.key);
            if (it == analyzers_.end())
                return;   // sensor not configured: ignore it

            const SensorState state = it->second.process(sample, events);

            const auto s = sessions_.find(sample.key.device_id);
            if (s != sessions_.end()) {
                s->second.onSample(sample, state);
                // abort and package number have to be check now, not on next tick 
                if (s->second.check(sample.reception_time))
                    finished_.push_back(finishSession(sample.key.device_id, sample.reception_time, events));
            }
        }
        emit(events);
    }

    void Analysis::update(const DeviceStatus& status) {
        std::vector<Event> events;
        {
            std::lock_guard lock(mux_);
            device_online_[status.device_id] = status.s;
            if (!status.s) {
                for (auto& [key, analyzer] : analyzers_)
                    if (key.device_id == status.device_id)
                        analyzer.setOffline(status.timestamp, events);
            }
        }
        emit(events);
    }

    bool Analysis::isDeviceOnline(const std::string& deviceId) const {
        std::lock_guard lock(mux_);
        const auto it = device_online_.find(deviceId);
        return it != device_online_.end() && toBool(it->second);
    }

    void Analysis::tick(TimePoint now) {
        std::vector<Event> events;
        {
            std::lock_guard lock(mux_);
            for (auto& [key, analyzer] : analyzers_)
                analyzer.checkTimeout(now, stale_after_, offline_after_, events);

            std::vector<std::string> ended;
            for (auto& [deviceId, session] : sessions_)
                if (session.check(now))
                    ended.push_back(deviceId);
            for (const auto& deviceId : ended)
                finished_.push_back(finishSession(deviceId, now, events));
        }
        emit(events);
    }

    bool Analysis::startSession(const SessionConfig& config, TimePoint now) {
        std::vector<Event> events;
        {
            std::lock_guard lock(mux_);
            if (sessions_.contains(config.device_id))
                return false;

            std::vector<SensorKey> sensors;
            for (auto& [key, analyzer] : analyzers_) {
                if (key.device_id == config.device_id) {
                    sensors.push_back(key);
                    analyzer.reset();   // stats restart with the session
                }
            }

            sessions_.emplace(config.device_id,
                            TestSession(config, std::move(sensors), now,
                                        factory_.makeCriteria(config), factory_.makeOutcome(config)));

            Event e;
            e.type = EventType::SessionStarted;
            e.key.device_id = config.device_id;
            e.at = now;
            e.message = "Session started by " + config.operator_name;
            events.push_back(std::move(e));
        }
        emit(events);
        return true;
    }

    std::optional<SessionResult> Analysis::stopSession(const std::string& deviceId, TimePoint now,
                                                    const std::string& reason) {
        std::vector<Event> events;
        std::optional<SessionResult> result;
        {
            std::lock_guard lock(mux_);
            const auto it = sessions_.find(deviceId);
            if (it == sessions_.end())
                return std::nullopt;
            it->second.stopManually(reason);
            result = finishSession(deviceId, now, events);
        }
        emit(events);
        return result;
    }

    bool Analysis::hasSession(const std::string& deviceId) const {
        std::lock_guard lock(mux_);
        return sessions_.contains(deviceId);
    }

    std::vector<SessionResult> Analysis::takeFinishedSessions() {
        std::lock_guard lock(mux_);
        return std::exchange(finished_, {});
    }

    std::vector<Analysis::SensorSnapshot> Analysis::snapshot() const {
        std::lock_guard lock(mux_);
        std::vector<SensorSnapshot> out;
        out.reserve(analyzers_.size());
        for (const auto& [key, a] : analyzers_)
            out.push_back({key, a.state(), a.lastValue(), a.min(), a.max(), a.lastArrival()});
        return out;
    }

    std::vector<AnalysisResult> Analysis::resultsOf(const SensorKey& key) const {
        std::lock_guard lock(mux_);
        const auto it = analyzers_.find(key);
        return it != analyzers_.end() ? it->second.results() : std::vector<AnalysisResult>{};
    }

    SessionResult Analysis::finishSession(const std::string& deviceId, TimePoint now, std::vector<Event>& events) {
        const auto it = sessions_.find(deviceId);
        const TestSession& s = it->second;

        SessionResult r;
        r.config = s.config();
        r.started_at = s.startedAt();
        r.ended_at = now;
        r.reason = s.stopReason();
        r.outcome = s.finish();
        r.packets = s.packets();
        r.samples = s.samples();
        r.out_of_limits = s.outOfLimits();

        Event e;
        e.type = EventType::SessionEnded;
        e.key.device_id = deviceId;
        e.at = now;
        e.message = r.reason;
        e.outcome = r.outcome;
        events.push_back(std::move(e));

        sessions_.erase(it);
        return r;
    }

    void Analysis::emit(const std::vector<Event>& events) {
        EventListener listener;
        {
            std::lock_guard lock(mux_);
            listener = listener_;
        }
        if (!listener)
            return;
        for (const auto& e : events)
            listener(e);
    }

}