#pragma once
#include<variant>
#include"Payload.hpp"
#include"DeviceStatus.hpp"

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
