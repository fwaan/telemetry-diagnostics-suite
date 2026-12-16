#pragma once
#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "AnalysisTypes.hpp"
#include "SensorAnalyzer.hpp"
#include "SessionConfig.hpp"
#include "StrategyFactory.hpp"
#include "TestSession.hpp"
#include "DeviceStatus.hpp"
#include "Sample.hpp"

namespace analysis {

    /**
     * @class Analysis
     * @brief distributes sensors to the SensorAnalyzer and manages test sessions
     *
     * @details process() is called by Reader thread; tick(), sessions and snapshot()
     * are called by the GUI thread. For this reason, all state is protected by a mutex.
     * The event listener is called outside the lock, by the thread that triggered the event.
     */
    class Analysis {
    public:
        using EventListener = std::function<void(const Event&)>;

        struct SensorSnapshot {
            SensorKey key;
            SensorState state = SensorState::Offline;
            double value = 0.0;
            double min = 0.0;
            double max = 0.0;
            std::optional<TimePoint> last_arrival;
        };

        explicit Analysis(std::chrono::milliseconds staleAfter = std::chrono::seconds(3),
                        std::chrono::milliseconds offlineAfter = std::chrono::seconds(10));

        void setEventListener(EventListener listener);

        void configureSensor(const SensorConfig& config);
        void removeSensor(const SensorKey& key);

        /// new Buffer sample
        void process(const Sample<double>& sample);

        /// online/offline devices (retained values): if the device goes offline, all its sensors go OFFLINE
        void update(const DeviceStatus& status);
        bool isDeviceOnline(const std::string& deviceId) const;

        /// to call every second: STALE/OFFLINE and time based criteria
        void tick(TimePoint now);

        bool startSession(const SessionConfig& config, TimePoint now);
        std::optional<SessionResult> stopSession(const std::string& deviceId, TimePoint now,
                                                const std::string& reason = "Stopped by operator");
        bool hasSession(const std::string& deviceId) const;

        /// sessions that ended by themselves (criteria met)
        std::vector<SessionResult> takeFinishedSessions();

        std::vector<SensorSnapshot> snapshot() const;
        std::vector<AnalysisResult> resultsOf(const SensorKey& key) const;

    private:
        // calls with mux_ already acquired
        SessionResult finishSession(const std::string& deviceId, TimePoint now, std::vector<Event>& events);
        void emit(const std::vector<Event>& events);

        mutable std::mutex mux_;
        std::chrono::milliseconds stale_after_;
        std::chrono::milliseconds offline_after_;
        StrategyFactory factory_;
        std::unordered_map<SensorKey, SensorAnalyzer> analyzers_;
        std::unordered_map<std::string, TestSession> sessions_;
        std::unordered_map<std::string, device_status> device_online_;
        std::vector<SessionResult> finished_;
        EventListener listener_;
    };

}