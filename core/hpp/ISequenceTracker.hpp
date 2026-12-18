#pragma once
#include<cstdint>
#include<string>
#include<optional>
#include"SensorKey.hpp"

/**
 * @enum
 * @brief represents the quality of service granted by the sequence tracker
 */
enum class QOS{
    QOS0, QOS1, QOS2
};

/**
 * @author giam3tta
 * @interface
 * 
 * @brief interface for sequence tracking for each sensor
 * @details tracks sequence for each message and computes wether the message is valid or not
 * it also keeps track of invalid messages for each sensor
 * 
 * OVERFLOW: expected and managed
 */
class ISequenceTracker{
public:
    virtual ~ISequenceTracker() = default;
    virtual QOS qos() const = 0;
    virtual std::optional<std::uint64_t> checkMessage(const SensorKey& s_key, std::uint64_t i_seq) = 0;
    virtual std::uint64_t getNext(const SensorKey& s_key) const = 0;
    virtual std::uint64_t countLost() const = 0;
    virtual std::uint64_t countLost(const std::string_view) const = 0;
    virtual std::uint64_t countLost(const SensorKey& s_key) const = 0;
    virtual bool createSequence(const SensorKey& s_key, std::uint64_t starts_at = 0) = 0;
    virtual bool removeSequence(const SensorKey& s_key) = 0;

    virtual void reset() = 0;
    //virtual std::string snapshot() const = 0;
};