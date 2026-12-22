#pragma once
#include"ISequenceTracker.hpp"
#include"IDeviceRegistry.hpp"
#include"Sequence.hpp"
#include<unordered_map>

/**
 * @author
 * @brief interimidate class for implementing a sequence tracker based on unordered map of sequences
 * @details minimum QOS guaranteed QOS1
 * @implements ISequenceTracker
 * @abstract class
 */

class BaseMapSequenceTracker: public ISequenceTracker{

protected:
    std::unordered_map<SensorKey, Sequence> sequences;

    explicit BaseMapSequenceTracker(const IDeviceRegistryReader& registry);

public:

    virtual ~BaseMapSequenceTracker() = default;

    /// @brief reads the next value in the sequence without modifying it
    /// @see ISequenceTracker
    /// @override
    std::optional<std::uint64_t> getNext(const SensorKey& s_key) const override;

    /// @brief creates a new sequence for the specified sensor starting at starts_at, if one doesn't already exist
    /// @see ISequenceTracker
    /// @override
    inline bool createSequence(const SensorKey& s_key, const std::uint64_t starts_at = 0) override { return sequences.try_emplace(s_key, Sequence{starts_at}).second; }

    /// @brief deletes the sequence for the specified sensor if exists
    /// @see ISequenceTracker
    /// @override
    bool removeSequence(const SensorKey& s_key) override;

    /// @brief resets sequence to zero and removes dandling messages for specified sensor, if exists
    /// @see ISequenceTracker
    /// @override
    bool resetSequence(const SensorKey& s_key) override;
};