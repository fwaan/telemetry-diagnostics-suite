#pragma once
#include"BaseMapSequenceTracker.hpp"
#include<unordered_map>
#include<list>
#include<bitset>
#include<algorithm>
/**
 * @author giam3tta
 * 
 * @brief Implements a Sequence Tracker with QOS 0
 * @extends BaseMapSequenceTracker
 */

class Qos0SequenceTracker: public virtual BaseMapSequenceTracker{

    message_tracking::MessageTrackingOutcome check_(Sequence& s, const std::uint64_t i_seq);

public:
    virtual inline constexpr QOS qos() const override { return QOS::QOS0; }

    explicit Qos0SequenceTracker(const IDeviceRegistryReader& registry) 
        : BaseMapSequenceTracker(registry){}

    virtual ~Qos0SequenceTracker() = default;

    /// @brief checks if message is valid aginst its sequence according to QoS 0
    /// @see ISequenceTracker
    /// @override
    virtual std::optional<message_tracking::MessageTrackingOutcome> checkMessage(const SensorKey& s_key, const std::uint64_t i_seq) override;
};