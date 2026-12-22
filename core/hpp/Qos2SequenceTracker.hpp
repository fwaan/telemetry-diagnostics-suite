#pragma once
#include"ISequenceTracker.hpp"


/**
 * @author giam3tta
 * 
 * @concept Null Object Pattern
 * @brief Null Object class for Sequence Tracker with QOS 2
 * @details given that Mqtt QOS 2 guarantees all packets to be delivered exactly once no tracking is required
 * @implements ISequenceTracker
 */

class Qos2SequenceTracker: public ISequenceTracker{

public:
    constexpr QOS qos() const override { return QOS::QOS2; }

    inline std::optional<MessageTrackingOutcome> checkMessage(const SensorKey& s_key, const std::uint64_t i_seq) override { return MessageTrackingOutcome::VALID; }
    inline std::optional<std::uint64_t> getNext(const SensorKey& s_key) const override { return std::nullopt; }
    inline bool createSequence(const SensorKey& s_key, const std::uint64_t starts_at = 0) override { return true; }
    inline bool removeSequence(const SensorKey& s_key) override { return true; }
    inline bool resetSequence(const SensorKey& s_key) override { return true; }
};