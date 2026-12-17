#pragma once


/**
 * @author giam3tta
 * 
 * @brief represents the point of ingress for a package after reception
 * @details Moves a message received as text from an Mqtt (or any communication) client, parses it
 * ships it, manages invalid messages and its log
 * 
 * DEPENDENCY: register a device registry to check for sender validity @see DeviceRegister
 * DEPENDENCY: destination a communication data strutcure to route the message @see Buffer
 * DEPENDENCY: sequence_tracker a sequence tracker to account for lost or repeated packages, incapusaltes the QoS @see SequenceTracker
 * DEPENDENCY: logger for logging lost packages
 * DEPENDENCY: network_stats a data class for mantaining snapshots of the lost packages @see NetworkStats
 * 
 * @tparam the value red by the sensor pool in data packages @see DecodedMessage
 */
template <typename T>
class Ingress{

    
};