#pragma once
#include<memory>
#include<chrono>
#include<spdlog/spdlog.h>
#include"IDeviceRegistry.hpp"
#include"Buffer.hpp"
#include"ISequenceTracker.hpp"
#include"SampleVariant.hpp"
#include"StatSnapshot.hpp"
#include"INetworkStat.hpp"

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
 * @see ISensor
 * @tparam type of data for the buffer
 */

 template <typename T>
class Ingress{

    std::shared_ptr<IDeviceRegistryReader> registry;
    std::shared_ptr<Buffer<SampleVariant<T>>> destination;
    std::unique_ptr<ISequenceTracker> sequence_tracker;
    std::shared_ptr<spdlog::logger> logger;
    std::shared_ptr<INetworkStatWriter> network_stat;

public:
    Ingress(std::shared_ptr<IDeviceRegistryReader> registry, std::shared_ptr<Buffer<SampleVariant<T>>> destination, std::unique_ptr<ISequenceTracker> sequence_tracker, std::shared_ptr<spdlog::logger> logger, std::shared_ptr<INetworkStatWriter> network_stat)
        : registry(std::move(registry)), destination(std::move(destination)), sequence_tracker(std::move(sequence_tracker)), logger(std::move(logger)), network_stat(std::move(network_stat))
        {}
    
    void onMessage(const std::string& topic, const std::string& text, const bool retained, const std::chrono::system_clock::time_point& sent_at);
    void onBrokerEvent(const bool connection, const std::chrono::system_clock::time_point& timestamp);
};