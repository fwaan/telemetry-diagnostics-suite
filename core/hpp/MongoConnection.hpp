#pragma once
#include <string>
#include <mongoc/mongoc.h>

/**
 * @class MongoConnection
 * @brief owns the connection to MongoDB, init the driver and keeps a pool of clients
 * 
 * @details create only one instance for the whole program (eg in the main), the repositories 
 * take a client from the pool where they need it and return it after
 */

class MongoConnection {
    public:
    MongoConnection(const std::string& uri, std::string database);
    ~MongoConnection();
    MongoConnection(const MongoConnection&) = delete;
    MongoConnection& operator=(const MongoConnection&) = delete;

    // returns true if the server answers a ping
    bool ping();

    const std::string& database() const { return database_; }

    /**
     * @class Client
     * @brief Client borrowed from a pool, returned automatically when it goes out of scope
     */

    class Client {
        public:
        explicit Client(mongoc_client_pool_t* pool);
        ~Client();
        Client(const Client&) = delete;
        Client& operator=(const Client&) = delete;

        mongoc_client_t* get() const { return client_; }

        private:
        mongoc_client_pool_t* pool_;
        mongoc_client_t* client_;
    };

    Client acquire() { return Client(pool_); }

    private:
    mongoc_uri_t* uri_ = nullptr;
    mongoc_client_pool_t* pool_ = nullptr;
    std::string database_;

};