//
// Created by User on 27/11/2026.
//

#ifndef HIDEFROMALON_NETSERVER_H
#define HIDEFROMALON_NETSERVER_H

#include <enet/enet.h>
#include <prometheus/counter.h>
#include <prometheus/exposer.h>
#include <prometheus/gauge.h>
#include <prometheus/registry.h>
#include <memory>

class NetServer {
public:
    NetServer() = default;
    ~NetServer();

    bool initialize(enet_uint16 server_port, size_t max_peers, size_t channel_limit, enet_uint16 prometheus_port);
    void run();

private:
    ENetAddress address{};
    ENetHost* server = nullptr;
    bool running = false;

    std::unique_ptr<prometheus::Exposer> exposer;
    std::shared_ptr<prometheus::Registry> registry;
    prometheus::Gauge* connected_peers = nullptr;
    prometheus::Counter* packets_received = nullptr;
    prometheus::Counter* bytes_received = nullptr;



    void init_prometheus(enet_uint16 prometheus_port);
    bool init_enet(enet_uint16 server_port, size_t max_peers, size_t channel_limit);

    void handle_connection(const ENetEvent &event);
    void handle_receive_event(const ENetEvent &event);
    void handle_disconnection(const ENetEvent &event);


};


#endif //HIDEFROMALON_NETSERVER_H