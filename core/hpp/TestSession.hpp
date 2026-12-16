#pragma once
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "AnalysisTypes.hpp"
#include "SessionConfig.hpp"
#include "Sample.hpp"

namespace analysis {
    class TestSession;

    /**
     * @class terminationCriterion
     * @brief Strategy: decides if the session has to be stopped
     */

    class TerminationCriterion {
        public:
        virtual ~TerminationCriterion() = default;
        virtual bool shouldStop(const TestSession& session, TimePoint now) const = 0;
        virtual std::string reason() const = 0;
        virtual std::optional<Outcome> forcedOutcome() const { return std::nullopt; }
    };

    class TimeLimit final : public TerminationCriterion {
        public:
        explicit TimeLimit(std::chrono::seconds max);
        bool shouldStop(const TestSession& session, TimePoint now) const override;
        std::string reason() const override;

        private:
        std::chrono::seconds max_;
    };

    class PacketCount final : public TerminationCriterion {
        public:
        PacketCount(std::uint64_t count, bool perSensor);
        bool shouldStop(const TestSession& session, TimePoint now) const override;
        std::string reason() const override;

        private:
        std::uint64_t count_;
        bool per_sensor_;
    };

    class MaxGap final : public TerminationCriterion {
        public:
        MaxGap(std::chrono::seconds max, bool perSensor);
        bool shouldStop(const TestSession& session, TimePoint now) const override;
        std::string reason() const override;
        std::optional<Outcome> forcedOutcome() const override { return Outcome::Inconclusive; }

        private:
        std::chrono::seconds max_;
        bool per_sensor_;
    };

    class AbortThreshold final : public TerminationCriterion {
        public:
        explicit AbortThreshold(AbortLimits limits);
        bool shouldStop(const TestSession& session, TimePoint now) const override;
        std::string reason() const override;
        std::optional<Outcome> forcedOutcome() const override { return Outcome::Fail; }

        private:
        AbortLimits limits_;
    };

    /**
     * @class OutcomeStrategy
     * @brief Strategy: picks the outcome once the session ends
     */

    class OutcomeStrategy {
        public:
        virtual ~OutcomeStrategy() = default;
        virtual Outcome evaluate(const TestSession& session) const = 0;
    };

    //less than minSamples, the outcome will be INCONCLUSIVE
    class PercentOutOfLimits final : public OutcomeStrategy {
        public:
        PercentOutOfLimits(std::uint64_t minSamples, double maxRatio);
        Outcome evaluate(const TestSession& session) const override;

        private: std::uint64_t min_samples_;
        double max_ratio_;
    };

    //zero tolerance, even one sample out of limits will make the outcome be FAIL
    class ZeroTolerance final : public OutcomeStrategy {
        public:
        Outcome evaluate(const TestSession& session) const override;
    };

    /**
     * @class TestSession
     * @brief a test session on a device
     */

    class TestSession {
        public:
        TestSession(SessionConfig config, std::vector<SensorKey> sensors, TimePoint start, std::vector<std::unique_ptr<TerminationCriterion>> criteria, std::unique_ptr<OutcomeStrategy> outcome);
        void onSample(const Sample<double>& sample, SensorState state);

        //true only if a criterion is met
        bool check(TimePoint now);

        //manual stop by the user
        void stopManually(std::string reason);

        Outcome finish() const;
        
        const SessionConfig& config() const { return config_; }
        const std::vector<SensorKey>& sensors() const { return sensors_; }
        TimePoint startedAt() const { return started_at_; }
        std::uint64_t packets() const { return packets_; }
        std::uint64_t samples() const { return samples_; }
        std::uint64_t outOfLimits() const { return out_of_limits_; }
        std::uint64_t packetsOf(const SensorKey& key) const;
        TimePoint lastPacketOf(const SensorKey& key) const;
        TimePoint lastDevicePacket() const { return last_device_packet_; }
        std::optional<double> lastValueOf(const SensorKey& key) const;
        const std::string& stopReason() const { return stop_reason_; }

        private:
        SessionConfig config_;
        std::vector<SensorKey> sensors_;
        TimePoint started_at_;
        TimePoint last_device_packet_;
        std::uint64_t packets_ = 0;
        std::uint64_t samples_ = 0;
        std::uint64_t out_of_limits_ = 0;
        std::unordered_map<SensorKey, std::uint64_t> packets_per_sensor_;
        std::unordered_map<SensorKey, TimePoint> last_packet_;
        std::unordered_map<SensorKey, double> last_value_;

        std::vector<std::unique_ptr<TerminationCriterion>> criteria_;
        std::unique_ptr<OutcomeStrategy> outcome_;

        std::string stop_reason_;
        std::optional<Outcome> forced_outcome_;
    };

    struct SessionResult {
        SessionConfig config;
        TimePoint started_at;
        TimePoint ended_at;
        std::string reason;
        Outcome outcome = Outcome::Inconclusive;
        std::uint64_t packets = 0;
        std::uint64_t samples = 0;
        std::uint64_t out_of_limits = 0;
    };
}