#pragma once
#include<variant>
#include"Sample.hpp"
#include"DeviceStatus.hpp"

/**
 * @author giam3tta
 * 
 * @brief variant type for samples and statuses to be sent in the bridge buffer
 * 
 * @tparam data type for sample
 * @see Sample
 * @see DeviceStatus
 * 
 * @details allows to visit the variable and treat differently the message wether it is a status update or a data value
 * 
 */

template <typename T>
using SampleVariant = std::variant<Sample<T>, DeviceStatus>;