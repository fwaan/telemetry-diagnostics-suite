#pragma once
#include"UnitOfMesaurementRegistry.hpp"
#include<chrono>

/**
 * @struct
 * @brief It is used to extract the payload from the json response obtained in the mqtt packet
 * each response should look like this
 *
 * parametric over value for value can be a struct of itself (gyroscope)
 * default to be intended: double
 *
 * UnitOfMeasurementId is 16 bit unsigned integer and it's the id of the specified Unit of Mesaurement
 * according to the @see UnitOfMesaurementRegistry
 */
template <typename V = double>
struct Payload{
    std::string device_id;
    std::string sensor_id;
    std::string message_id;
    std::chrono::time_point timestamp;
    V raw_value;
    unit_of_measaurement_id_t unit;
};