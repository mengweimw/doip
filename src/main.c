#include "doip_client.h"
#include <stdio.h>

int main() {
    doip_client_config_t config = {
        .server_ip = "192.168.1.100",
        .tcp_port = DOIP_TCP_PORT,
        .udp_port = DOIP_UDP_PORT,
        .route_activation = { .logical_addr = 0x0E00, .activation_type = 0x00 }
    };
    doip_client_t client;

    doip_client_init(&client, &config);
    if (doip_client_connect(&client) != 0) {
        printf("TCP connect failed\n");
        return 1;
    }

    if (doip_client_route_activation(&client) != 0) {
        printf("Route activation failed\n");
        doip_client_close(&client);
        return 1;
    }

    // 构造UDS请求
    uint8_t uds_req[] = { 0x22, 0xF1, 0x90 }; // 例：ReadDataByIdentifier
    if (doip_client_send_diag_request(&client, uds_req, sizeof(uds_req)) != 0) {
        printf("Send diag request failed\n");
    }

    uint8_t uds_resp[64];
    size_t resp_len = sizeof(uds_resp);
    if (doip_client_recv_diag_response(&client, uds_resp, &resp_len) == 0) {
        printf("UDS response received, len=%zu\n", resp_len);
    }

    doip_client_close(&client);
    return 0;
}
