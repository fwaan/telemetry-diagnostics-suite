#pragma once
#include <variant>
#include "Payload.hpp"
#include "DeviceStatus.hpp"

/**
 * @author giam3tta
 *
 * @brief variant type fro payloads and statuses
 *
 * @tparam data type for payload
 * @see Payload
 * @see DeviceStatus
 *
 * @details allows to visit independently, used for decoding @see parsing::decode()
 */

template <typename T>
using DecodedMessage = std::variant<Payload<T>, DeviceStatus>;

/**
 * @brief checks if the decoded message is a payload
 * @tparam value read by the sensor in payload
 * @param variant the object to be checked
 * @returns true if is a payload, otherwise false
 * @see DecodedMessage
 */
template <typename T>
inline constexpr bool isPayload(const DecodedMessage<T> &variant){
    return std::holds_alternative<Payload<T>>(variant);
}

/**
 * @brief checks if the decoded message is a device status
 * @tparam value read by the sensor in payload
 * @param variant the object to be checked
 * @returns true if is a device status, otherwise false
 * @see DecodedMessage
 */
template <typename T>
inline constexpr bool isDeviceStatus(const DecodedMessage<T> &variant){
    return std::holds_alternative<DeviceStatus>(variant);
}