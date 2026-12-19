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
    QOS0, QOS1, QOS2
};

/**
 * @enum
 * @brief represents the error that can occour whilst checking a message sequence
 */
enum class MessageTrackingError{
    DUPLICATED, ///message is duplicated
    MISSING, ///message is missing after timeout
    LATE ///message arrived not in order
};

/**
 * @enum
 * @brief represents the outcome that a sequence creation operation can have
 */

 enum class SequenceCreationOutcome{
    OK, ///the sequence was created
    ALREADY_EXISTING, ///a sequence for given sensor already existed
    SENSOR_NOT_FOUND ///sensor is not found
};

/**
 * @enum
 * @brief represents the outcome that a sequnce deletion operation can have
 */
enum class SequenceDeletionOutcome{
    OK, ///the sequence was deleted
    SEQUENCE_MISSING, ///the sensor had no sequence associeted to it
    SENSOR_NOT_FOUND ///the sensor was not found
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

    /// @return the minimum quality of service guaranteed by the tracker 
    // consider changing with Strategy
    virtual QOS qos() const = 0;

    /// @brief checks if the message id is valid by comparison with its expected value in the sequence
    /// @param s_key the key of the sensor
    /// @param i_seq the sequential index of the recived message
    /// @return the new value in the sequence or an error if something unexpected occoured @see MessageTrackingError
    virtual std::expected<std::uint64_t, MessageTrackingError> checkMessage(const SensorKey& s_key, std::uint64_t i_seq) = 0;

    /// @brief reads the next value in the sensor's sequence
    /// @details it does not modify the underlying sequence 
    /// @param s_key the key of the sensor
    /// @return the next value in the sequence if there is a sequence associated to the sensor otherwise std::nullopt
    virtual std::optional<std::uint64_t> getNext(const SensorKey& s_key) const = 0;

    /// @brief computes the total number of lost packages in the whole network since last reset @see reset()
    /// @return the number of lost packages
    virtual std::optional<std::uint64_t>  countLost() const = 0;

    /// @brief computes the total number of lost packages for the specified device since last reset @see reset()
    /// @param device_id the id of the device 
    /// @return the number of lost packages if the device is present in the registry otherwise std::nullopt
    virtual  std::optional<std::uint64_t> countLost(const std::string_view device_id) const = 0;

    /// @brief computes the total number of lost packages for the specified sensor since last reset @see reset()
    /// @param s_key the key of the sensor
    /// @return the number of lost packages if the sensor is present in the registry otherwise std::nullopt
    virtual std::optional<std::uint64_t> countLost(const SensorKey& s_key) const = 0;

    /// @brief creates sequence for the specified sensor if it does not have one already
    /// @param s_key the key of the sensor
    /// @param starts_at optional value @default=0 it can be specified to start the sequence at starts_at
    /// @attention only one sequence per sensor is allowed
    /// @return the exit code of the operation @see SequenceCreationOutcome
    virtual SequenceCreationOutcome createSequence(const SensorKey& s_key, std::uint64_t starts_at = 0) = 0;

    /// @brief deletes the specified sequence from the tracker
    /// @param s_key key of the sensor whoose sequence has to be deleted
    /// @return the exit code of the operation @see SequenceDeletionOutcome
    virtual SequenceDeletionOutcome removeSequence(const SensorKey& s_key) = 0;

    //virtual std::string snapshot() const = 0;

    /// @brief resets the sequence for a sensor to account for reboots and disconnections
    /// @param s_key key of the sensor whoose sequence has to be reset
    /// @return true if the sequence has been reset, false if the sensor wasn't found
    virtual bool resetSequence(const SensorKey& s_key) = 0;
};