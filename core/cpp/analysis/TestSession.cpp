#include "TestSession.hpp"

#include <utility>

namespace analysis {
    TimeLimit::TimeLimit(std::chrono::seconds max) : max_(max) {}

    bool TimeLimit::shouldStop(const TestSession& session, TimePoint now) const {
        return now - session.startedAt() >= max_;
    }

    std::string TimeLimit::reason() const {
        return "Time limit reached";
    }

    PacketCount::PacketCount(std::uint64_t count, bool perSensor) : count_(count), per_sensor_(perSensor) {}

    bool PacketCount::shouldStop(const TestSession& session, TimePoint) const {
        if (!per_sensor_)
            return session.packets() >= count_;
        for (const auto& key : session.sensors())
            if (session.packetsOf(key) < count_)
                return false;
        return !session.sensors().empty();
    }

    std::string PacketCount::reason() const {
        return per_sensor_ ? "Packet count reached on every sensor" : "Packet count reached";
    }

    MaxGap::MaxGap(std::chrono::seconds max, bool perSensor) : max_(max), per_sensor_(perSensor) {}

    bool MaxGap::shouldStop(const TestSession& session, TimePoint now) const {
        if (!per_sensor_)
            return now - session.lastDevicePacket() > max_;
        for (const auto& key : session.sensors())
            if (now - session.lastPacketOf(key) > max_)
                return true;
        return false;
    }

    std::string MaxGap::reason() const {
        return "No packets for more than " + std::to_string(max_.count()) + " s";
    }

    AbortThreshold::AbortThreshold(AbortLimits limits) : limits_(std::move(limits)) {}

    bool AbortThreshold::shouldStop(const TestSession& session, TimePoint) const {
        const auto v = session.lastValueOf(limits_.key);
        return v && (*v < limits_.min || *v > limits_.max);
    }

    std::string AbortThreshold::reason() const {
        return "Abort threshold reached on " + limits_.key.sensor_id;
    }



    PercentOutOfLimits::PercentOutOfLimits(std::uint64_t minSamples, double maxRatio)
        : min_samples_(minSamples), max_ratio_(maxRatio) {}

    Outcome PercentOutOfLimits::evaluate(const TestSession& session) const {
        if (session.samples() < min_samples_)
            return Outcome::Inconclusive;
        const double ratio = static_cast<double>(session.outOfLimits()) / static_cast<double>(session.samples());
        return ratio <= max_ratio_ ? Outcome::Pass : Outcome::Fail;
    }

    Outcome ZeroTolerance::evaluate(const TestSession& session) const {
        if (session.samples() == 0)
            return Outcome::Inconclusive;
        return session.outOfLimits() == 0 ? Outcome::Pass : Outcome::Fail;
    }



    TestSession::TestSession(SessionConfig config, std::vector<SensorKey> sensors, TimePoint start,
                            std::vector<std::unique_ptr<TerminationCriterion>> criteria,
                            std::unique_ptr<OutcomeStrategy> outcome)
        : config_(std::move(config)), sensors_(std::move(sensors)),
        started_at_(start), last_device_packet_(start),
        criteria_(std::move(criteria)), outcome_(std::move(outcome)) {}

    void TestSession::onSample(const Sample<double>& sample, SensorState state) {
        ++packets_;
        ++samples_;
        ++packets_per_sensor_[sample.key];
        last_packet_[sample.key] = sample.reception_time;
        last_value_[sample.key] = sample.value;
        last_device_packet_ = sample.reception_time;
        if (state == SensorState::Critical)
            ++out_of_limits_;
    }

    bool TestSession::check(TimePoint now) {
        if (!stop_reason_.empty())
            return true;
        for (const auto& c : criteria_) {
            if (c->shouldStop(*this, now)) {
                stop_reason_ = c->reason();
                forced_outcome_ = c->forcedOutcome();
                return true;
            }
        }
        return false;
    }

    void TestSession::stopManually(std::string reason) {
        stop_reason_ = std::move(reason);
        forced_outcome_.reset();
    }

    Outcome TestSession::finish() const {
        if (forced_outcome_)
            return *forced_outcome_;
        return outcome_->evaluate(*this);
    }

    std::uint64_t TestSession::packetsOf(const SensorKey& key) const {
        const auto it = packets_per_sensor_.find(key);
        return it != packets_per_sensor_.end() ? it->second : 0;
    }

    TimePoint TestSession::lastPacketOf(const SensorKey& key) const {
        const auto it = last_packet_.find(key);
        return it != last_packet_.end() ? it->second : started_at_;
    }

    std::optional<double> TestSession::lastValueOf(const SensorKey& key) const {
        const auto it = last_value_.find(key);
        if (it == last_value_.end())
            return std::nullopt;
        return it->second;
    }

}