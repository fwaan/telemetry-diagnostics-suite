#pragma once
#include"Qos0SequenceTracker.hpp"
#include"Qos1SequenceTracker.hpp"

/**
 * @author giam3tta
 * @brief implements a dynamic QOS seq tracker: all levels of qos are validated
 * @extends Qos0SequenceTracker
 * @extends Qos1SequenceTracker
 */
//For the reader, I know I could have used a strategy, but I had a misconception on QOS 0 that led me this way
//It's too late to go back, so here we go with diamond architecture
//(technical debt), bye
class SequenceTracker: public Qos0SequenceTracker, public Qos1SequenceTracker{

public:

    inline constexpr QOS qos() const override { return QOS::ANY; }

    explicit SequenceTracker(const IDeviceRegistryReader& registry) : BaseMapSequenceTracker(registry), Qos0SequenceTracker(registry), Qos1SequenceTracker(registry) {}

    /// @brief checks if message is valid against its sequence according to all QOSs
    /// @see ISequenceTracker
    /// @override
    std::optional<message_tracking::MessageTrackingOutcome> checkMessage(const SensorKey & s_key, std::uint64_t i_seq) override final;
};