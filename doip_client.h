#ifndef DOIP_CLIENT_H
#define DOIP_CLIENT_H

#include <stdint.h>
#include <stddef.h>

#define DOIP_TCP_PORT        13400

typedef struct {
    char     server_ip[64];
    uint16_t tcp_port;
    uint16_t logical_addr; // Client logical address
    uint16_t target_addr;  // ECU logical address
} doip_client_config_t;

typedef struct {
    int      tcp_sock;
    doip_client_config_t config;
} doip_client_t;

#ifdef __cplusplus
extern "C" {
#endif

int doip_client_init(doip_client_t* client, const doip_client_config_t* config);
int doip_client_connect(doip_client_t* client);
int doip_client_route_activation(doip_client_t* client);
int doip_client_send_diag_request(doip_client_t* client, const uint8_t* req, size_t req_len);
int doip_client_recv_diag_response(doip_client_t* client, uint8_t* resp, size_t* resp_len);
void doip_client_close(doip_client_t* client);

#ifdef __cplusplus
}
#endif

#endif // DOIP_CLIENT_H