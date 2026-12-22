#pragma once
#include"BaseMapSequenceTracker.hpp"

/**
 * @author giam3tta
 * 
 * @brief Implements a Sequence Tracker with QOS 1
 * @extends BaseMapSequenceTracker
 */

class Qos1SequenceTracker: public virtual BaseMapSequenceTracker{

    MessageTrackingOutcome check_(Sequence& s, const std::uint64_t i_seq);

public:

    virtual inline constexpr QOS qos() const override { return QOS::QOS1; }

    explicit Qos1SequenceTracker(const IDeviceRegistryReader& registry) : BaseMapSequenceTracker(registry) {}

    virtual ~Qos1SequenceTracker() = default;

    /// @brief checks if message is valid against its sequence according to QOS1
    /// @see ISequenceTracker
    /// @override
    virtual std::optional<MessageTrackingOutcome> checkMessage(const SensorKey & s_key, std::uint64_t i_seq) override;

};