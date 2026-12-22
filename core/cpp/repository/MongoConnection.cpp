#include "MongoConnection.hpp"
#include <stdexcept>

MongoConnection::MongoConnection( const std::string& uri, std::string database ) : database_(std::move(database)) {
    mongoc_init();
    
    bson_error_t error;
    uri_ = mongoc_uri_new_with_error(uri.c_str(), &error);
    if (!uri_) {
        mongoc_cleanup();
        throw std::runtime_error(std::string("Invalid MongoDB uri: ") + error.message);
    }

    pool_ = mongoc_client_pool_new(uri_);
    mongoc_client_pool_set_error_api(pool_, MONGOC_ERROR_API_VERSION_2);
    mongoc_client_pool_set_appname(pool_, "AeroMonitor");
}

MongoConnection::~MongoConnection() {
    if (pool_) mongoc_client_pool_destroy(pool_);
    if (uri_) mongoc_uri_destroy(uri_);
    mongoc_cleanup();
}

bool MongoConnection::ping() {
    Client client = acquire();
    bson_t* command = BCON_NEW("ping", BCON_INT32(1));
    bson_t reply;
    bson_error_t error;
    const bool ok = mongoc_client_command_simple(client.get(), "admin", command, nullptr, &reply, &error);
    bson_destroy(&reply);
    bson_destroy(command);
    return ok;
}

MongoConnection::Client::Client(mongoc_client_pool_t* pool) : pool_(pool), client_(mongoc_client_pool_pop(pool)) {}
MongoConnection::Client::~Client() {
    if (client_) mongoc_client_pool_push(pool_, client_);
}