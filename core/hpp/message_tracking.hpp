#pragma once
#include<string>
#include<cstdint>

/**
 * @author giam3tta
 * 
 * @namespace
 * @brief encapsulates message tracking structures and functions
 * 
 * @details static factory of message tracking outcome for logging
 */

 namespace message_tracking{


    /**
     * @enum
     * @brief represents the outcome of checking a message against its sequence
     */
    enum class eMessageTrackingValue{
        VALID, ///message is valid next
        DUPLICATED, ///message is duplicated
        HOLE ///message skips n packets
    };

    /**
     * @struct
     * 
     * @brief encapusaltes @see eMessageTrackingValue with debugging message for logging
     * 
     */
    struct MessageTrackingOutcome{
        eMessageTrackingValue value; ///Value code
        std::string message; /// Debugging message
        std::uint64_t id; ///message id
    };

    /**
     * @brief factory method for Valid Message
     * 
     * @param id id of the message
     * @param msg ulterior info @default = ""
     * 
     * @returns MessageTrackingOutcome with code Valid
     */
    MessageTrackingOutcome valid(const std::uint64_t id, std::string_view msg = "");

    /**
     * @brief factory method for Duplicated Message
     *
     * @param id id of the message
     * @param msg ulterior info @default = ""
     * 
     * @returns MessageTrackingOutcome with code Duplicated
    */
    MessageTrackingOutcome duplicated(const std::uint64_t id, std::string_view msg = "");

    /**
     * @brief factory method for Hole Message
     * 
     * @param id id of the message
     * @param size the size of the hole
     * @param msg ulterior info @default = ""
     * 
     * @returns MessageTrackingOutcome with code Hole
    */
    MessageTrackingOutcome hole(const std::uint64_t id, const std::uint64_t size, std::string_view msg = "");

    /**
     * @brief turns eMessageTrackingValue enum to corrispective string
     * 
     * @param code error code to be converted
     * 
     * @returns string representation for eMessageTrackingValue type
     */
    std::string toString(eMessageTrackingValue code);
 };