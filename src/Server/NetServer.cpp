//
// Created by User on 27/11/2026.
//

#include "NetServer.h"

#include <iostream>
#include <ostream>

NetServer::~NetServer() {
    exposer.reset();

    if (server) {
        enet_host_destroy(server);
        server = nullptr;
    }
    enet_deinitialize();
}

bool NetServer::initialize(enet_uint16 server_port, size_t max_peers, size_t channel_limit,
    enet_uint16 prometheus_port) {
    if (!init_enet(server_port, max_peers, channel_limit))
        return false;

    init_prometheus(prometheus_port);

    std::cout << "Server listening on UDP port " << server_port
              << " | Metrics on http://" << prometheus_port << "/metrics\n";
    return true;
}



bool NetServer::init_enet(enet_uint16 server_port, size_t max_peers, size_t channel_limit) {
    if (enet_initialize() != 0) {
        std::cerr << "Failed to initialize ENet\n";
        return false;
    }

    address.host = ENET_HOST_ANY;
    address.port = server_port;


    server = enet_host_create(&address, max_peers, channel_limit, 0, 0);
    if (server == nullptr) {
        std::cerr << "Failed to bind port " << server_port << "\n";
        return false;
    }

    return true;
}

void NetServer::init_prometheus(enet_uint16 prometheus_port) {
    registry = std::make_shared<prometheus::Registry>();

    connected_peers = &prometheus::BuildGauge()
        .Name("hidefromalon_connected_peers")
        .Help("Current number of connected ENet clients")
        .Register(*registry)
        .Add({});

    auto& packet_family = prometheus::BuildCounter()
        .Name("hidefromalon_packets_received_total")
        .Help("Total ENet packets received")
        .Register(*registry);
    packets_received = &packet_family.Add({});

    auto& bytes_family = prometheus::BuildCounter()
        .Name("hidefromalon_bytes_received_total")
        .Help("Total ENet payload bytes received")
        .Register(*registry);
    bytes_received = &bytes_family.Add({});

    std::string metric_address = std::to_string(address.host) + ":" + std::to_string(prometheus_port);
    exposer = std::make_unique<prometheus::Exposer>(metric_address);
    exposer->RegisterCollectable(registry);

}




void NetServer::run() {
    running = true;
    ENetEvent event{};

    while (running)
    {
        while (enet_host_service(server, &event, 33) > 0)
        {
            switch (event.type) {

                case ENET_EVENT_TYPE_CONNECT: {
                    handle_connection(event);
                    break;
                }
                case ENET_EVENT_TYPE_RECEIVE:
                    handle_receive_event(event);
                    enet_packet_destroy(event.packet);
                    break;

                case ENET_EVENT_TYPE_DISCONNECT: {
                    handle_disconnection(event);
                    break;
                }
                default:
                    break;

            }
        }
    }
}

void NetServer::handle_connection(const ENetEvent &event) {
    char ip[64]{};
    enet_address_get_host_ip(&event.peer->address, ip, sizeof(ip));
    std::cout << "Client connected from " << ip << ":" << event.peer->address.port << std::endl;

    connected_peers->Increment();
}


void NetServer::handle_receive_event(const ENetEvent &event) {
    std::string msg(reinterpret_cast<char*>(event.packet->data), event.packet->dataLength);
    char ip[64]{};
    enet_address_get_host_ip(&event.peer->address, ip, sizeof(ip));
    std::cout << "Received: " << msg << " from " << ip << ":" << event.peer->address.port << "\n";

    packets_received->Increment();
    bytes_received->Increment(static_cast<double>(event.packet->dataLength));

}

void NetServer::handle_disconnection(const ENetEvent &event) {
    char ip[64]{};
    enet_address_get_host_ip(&event.peer->address, ip, sizeof(ip));
    std::cout << "client %x:%u disconnected \n" << ip << ":" << event.peer->address.port << std::endl;

    connected_peers->Decrement();
}

