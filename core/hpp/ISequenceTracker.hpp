#pragma once
#include<cstdint>
#include<string>
#include<optional>
#include<expected>
#include"SensorKey.hpp"

/**
 * @enum
 * @brief represents the quality of service granted by the sequence tracker
 */

//TO DO: Turn into a Strategy
enum class QOS{
    QOS0, QOS1, QOS2, ANY
};

/**
 * @enum
 * @brief represents the outcome of checking a message against its sequence
 */
enum class MessageTrackingOutcome{
    VALID, ///message is valid next
    DUPLICATED, ///message is duplicated
    HOLE ///message skips n packets
};

/**
 * @author giam3tta
 * @interface
 * 
 * @brief interface for sequence tracking for each sensor
 * @details tracks sequence for each message and computes wether the message is valid or not
 * it also keeps track of invalid messages for each sensor
 * 
 * @attention every method assumes the validity of the sensor key
 * OVERFLOW: expected and managed
 */
class ISequenceTracker{
public:
    virtual ~ISequenceTracker() = default;

    /// @brief represents the type of qos minimum guaranteed by the implementing class
    /// @returns the qos for the class
    virtual QOS qos() const = 0;

    /// @brief checks if the message id is valid by comparison with its expected value in the sequence
    /// @param s_key the key of the sensor
    /// @param i_seq the sequential index of the recived message
    /// @return the type of packet when checked against its sequence @see MessageTrackingOutcome if the sequence was found otherwise std::nullopt
    virtual std::optional<MessageTrackingOutcome> checkMessage(const SensorKey& s_key, std::uint64_t i_seq) = 0;

    /// @brief reads the next value in the sensor's sequence
    /// @details it does not modify the underlying sequence 
    /// @param s_key the key of the sensor
    /// @return the next value in the sequence if there is a sequence associated to the sensor otherwise std::nullopt
    virtual std::optional<std::uint64_t> getNext(const SensorKey& s_key) const = 0;

    /// @brief creates sequence for the specified sensor if it does not have one already
    /// @param s_key the key of the sensor
    /// @param starts_at optional value @default=0 it can be specified to start the sequence at starts_at
    /// @attention only one sequence per sensor is allowed
    /// @return true if the sequence has been created, false if there already was a sequence for the specified sensor
    virtual bool createSequence(const SensorKey& s_key, const std::uint64_t starts_at = 0) = 0;

    /// @brief deletes the specified sequence from the tracker
    /// @param s_key key of the sensor whoose sequence has to be deleted
    /// @return returns true if the sequence was found and deleted, false if it was not in the system
    virtual bool removeSequence(const SensorKey& s_key) = 0;

    /// @brief resets the sequence for a sensor to account for reboots and disconnections
    /// @param s_key key of the sensor whoose sequence has to be reset
    /// @return true if the sequence has been reset, false if the sensor wasn't found
    virtual bool resetSequence(const SensorKey& s_key) = 0;
};