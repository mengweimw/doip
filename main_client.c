#include "doip_client.h"
#include <stdio.h>

int main(int argc, char* argv[]) {
    const char* server_ip = "127.0.0.1";
    uint16_t    tcp_port = DOIP_TCP_PORT;
    uint16_t    client_addr = 0x0E00;
    uint16_t    ecu_addr = 0x0E80;

    if (argc > 1) server_ip = argv[1];
    if (argc > 2) ecu_addr = (uint16_t)strtol(argv[2], NULL, 0);

    doip_client_config_t config = {
        .tcp_port = tcp_port,
        .logical_addr = client_addr,
        .target_addr = ecu_addr
    };
    snprintf(config.server_ip, sizeof(config.server_ip), "%s", server_ip);

    doip_client_t client;
    doip_client_init(&client, &config);

    printf("Connecting to DoIP server %s:%u...\n", config.server_ip, config.tcp_port);
    if (doip_client_connect(&client) != 0) {
        printf("TCP connect failed\n");
        return 1;
    }

    printf("Sending route activation...\n");
    if (doip_client_route_activation(&client) != 0) {
        printf("Route activation failed\n");
        doip_client_close(&client);
        return 1;
    }

    uint8_t uds_req[] = { 0x22, 0xF1, 0x90 };
    printf("Sending diagnostic request: 22 F1 90...\n");
    if (doip_client_send_diag_request(&client, uds_req, sizeof(uds_req)) != 0) {
        printf("Send diag request failed\n");
        doip_client_close(&client);
        return 1;
    }

    uint8_t uds_resp[128];
    size_t resp_len = sizeof(uds_resp);
    printf("Waiting for diagnostic response...\n");
    if (doip_client_recv_diag_response(&client, uds_resp, &resp_len) == 0) {
        printf("Received UDS response (%zu bytes): ", resp_len);
        for (size_t i = 0; i < resp_len; ++i)
            printf("%02X ", uds_resp[i]);
        printf("\n");
    } else {
        printf("Receive UDS response failed.\n");
    }

    doip_client_close(&client);
    return 0;
}