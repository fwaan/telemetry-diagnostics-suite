#pragma once
#include"SensorKey.hpp"

/**
 * @author giam3tta
 * 
 * @struct
 * 
 * @brief Data structure to encapsulate the message sent from the Network Module to the
 * Analysis module
 * 
 * @details All the data used for the computation, it is derived after the validation of @see Payload
 * 
 * assumptions:
 *  typization coherence responsibility of the caller
 *  sensor key matching responsibility of Analysis, repeated value for confirmation
 * 
 * @tparam 
 * parametric over value for value can be a struct of itself (gyroscope)
 * default to be intended: double
 * 
 * @see SensorKey
 */

template <typename V = double>
struct Sample{
    SensorKey key; /// Key of the sensor from where the sample arrives
    std::chrono::system_clock::time_point timestamp; ///Timestamp of departure from the sensor
    std::chrono::system_clock::time_point reception_time; ///Timestamp of arrival to the server
    V value; ///The data sent from the sample
};