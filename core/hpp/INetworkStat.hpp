#pragma once
#include<chrono>
#include"SensorKey.hpp"
#include"StatSnapshot.hpp"


/**
 * @author giam3tta
 * 
 * @interface
 * @brief Interface that defines method to read the stats of an object that keeps stats
 * @details meant to be used with @see INetworkStatWriter to implement a stats shared container
 * 
 * @attention implementations must be thread sage
 */
class INetworkStatReader{
public:
    virtual ~INetworkStatReader() = default;
    
    /**
     * @brief builds the snapshot of the whole system
     * @overload
     * @param timestamp optional pointer to get the timestamp of the snapshot
     * @returns a @see StatSnapshot composed of a map that connects each sensor key to its @see SensorStatVector and a map that connects the device id to its @see DeviceStatSnapshot
     */
    virtual StatSnapshot snapshot(std::chrono::system_clock::time_point* timestamp = nullptr) const = 0;
    /**
     * @brief builds the snapshot of the specified sensor if present
     * @overload
     * @param s_key key of the sensor
     * @param timestamp optional pointer to get the timestamp of the snapshot
     * @returns a @see SensorStatVector for the sensor if present otherwise std::nullopt
     */
    virtual std::optional<SensorStatVector> snapshot(const SensorKey& s_key, std::chrono::system_clock::time_point* timestamp = nullptr) const = 0;
    /**
     * @brief builds the snapshot of the specified device if present
     * @overload
     * @param device_id id of the device
     * @param timestamp optional pointer to get the timestamp of the snapshot
     * @returns a @see DeviceStatSnapshot composed of both a reference to each device's counts and a count of its generic loss packages
     */
    virtual std::optional<DeviceStatSnapshot> snapshot(const std::string& device_id, std::chrono::system_clock::time_point* timestamp = nullptr) const = 0;

}; 

/**
 * @author giam3tta
 * 
 * @interface
 * @brief Interface that defines method to write stats on an object that keeps stats
 * @details meant to be used with @see INetworkStatReader to implement a stats shared container
 * 
 * @attention implementations must be thread sage
 */
class INetworkStatWriter{
public:
    virtual ~INetworkStatWriter() = default;

    /**
     * @brief registers count packets of type for the specified sensor
     * @param s_key key of the sensor
     * @param type the type of packet
     * VALUES: {valid, invalid, repeated, missin, late}
     * @see PacketType 
     * @param count number of valid packets @default = 1
     * @returns execution code according to specified rules, @see StatCounterCreationOutcome
     */
    virtual StatCounterCreationOutcome add(const SensorKey& s_key, const PacketType type, const std::uint64_t count = 1) = 0;

    /**
     * @brief regiters count unroutable packets for the device
     * @param device_id id of the device
     * @param count number of unroutable packets @default = 1
     * @overload
     * @returns if the device was found and the packets were registered, false otherwise
     */    
    virtual bool addUnroutable(const std::string& device_id, const std::uint64_t count = 1) = 0;

    /**
     * @brief registers count unroutable packets for the network
     * @param count number of unroutable packets @default = 1
     * @overload
     * @returns the new value of unroutable packets
     */
    virtual std::uint64_t addUnroutable(const std::uint64_t count = 1) = 0;

    /**
     * @brief registers a new track for the specified device
     * @param device_id id of the device
     * @overload
     * @returns true if the creation was correct false if the device already had tracking in place
     */
    virtual bool createTrack(const std::string& device_id) = 0;

    /**
     * @brief register a new track for the specified sensor
     * @param s_key key of the sensor
     * @overload
     * @attention requires the device to be already tracked
     * @returns outcome of operation according to rules, @see StatUpdateOutcome
     */
    virtual StatUpdateOutcome createTrack(const SensorKey& s_key) = 0;
};