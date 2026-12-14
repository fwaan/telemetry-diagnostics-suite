#pragma once
#include"UnitOfMeasaurementRegistry.hpp"
#include<chrono>

/**
 * @author giam3tta
 * 
 * @struct
 * @brief It is used to extract the payload from the json response obtained in the mqtt packet
 * each response should look like this
 *
 * @tparam
 * parametric over value for value can be a struct of itself (gyroscope)
 * default to be intended: double
 *
 * UnitOfMeasurementId is 16 bit unsigned integer and it's the id of the specified Unit of Mesaurement
 * according to the @see UnitOfMesaurementRegistry
 */
template <typename V = double>
struct Payload{
    std::string device_id; ///Id of the device
    std::string sensor_id; ///Id of the sensor
    std::uint64_t message_id; ///sequence count of the message in the sequence, used to detect double messages in QoS 1 and missed packages in QoS 0. Overflow is allowed.
    std::chrono::system_clock::time_point timestamp; ///timestamp from the sensor pov
    V raw_value; ///the data sent by the sensor
    unit_of_measaurement_id_t unit; ///The unit of mesaure
};