#include "doip_server.h"
#include "doip_common.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>
#include <stdlib.h>
#include <pthread.h>

static int send_all(int sock, const uint8_t *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(sock, buf + sent, len - sent, 0);
        if (n < 0) return -1;
        sent += n;
    }
    return 0;
}

static int recv_all(int sock, uint8_t *buf, size_t len) {
    size_t recvd = 0;
    while (recvd < len) {
        ssize_t n = recv(sock, buf + recvd, len - recvd, 0);
        if (n <= 0) return -1;
        recvd += n;
    }
    return 0;
}

static void* handle_client(void* arg) {
    int sock = ((int*)arg)[0];
    doip_server_config_t* config = (doip_server_config_t*)((int*)arg + 1);
    free(arg);
    uint8_t buf[256];

    int route_activated = 0;
    while (1) {
        if (recv_all(sock, buf, 8) != 0) {
            printf("Client closed connection.\n");
            break;
        }
        doip_header_t* hdr = (doip_header_t*)buf;
        uint16_t payload_type = ntohs(hdr->payload_type);
        uint32_t payload_len  = ntohl(hdr->payload_length);

        if (payload_len > sizeof(buf) - 8) {
            printf("Payload too large!\n");
            break;
        }
        if (recv_all(sock, buf + 8, payload_len) != 0) {
            printf("Recv payload failed.\n");
            break;
        }

        if (payload_type == DOIP_PAYLOAD_ROUTING_ACTIVATION_REQ) {
            printf("Received Routing Activation Request.\n");
            uint16_t client_addr = (buf[8] << 8) | buf[9];
            uint8_t resp[16];
            doip_header_t* rh = (doip_header_t*)resp;
            rh->protocol_version = DOIP_PROTOCOL_VERSION;
            rh->inverse_version  = DOIP_INVERSE_VERSION;
            rh->payload_type     = htons(DOIP_PAYLOAD_ROUTING_ACTIVATION_RES);
            rh->payload_length   = htonl(8);
            resp[8]  = (config->logical_addr >> 8) & 0xFF;
            resp[9]  = config->logical_addr & 0xFF;
            resp[10] = (client_addr >> 8) & 0xFF;
            resp[11] = client_addr & 0xFF;
            resp[12] = 0x10; // 0x10=Accepted
            resp[13] = 0x00;
            resp[14] = 0x00;
            resp[15] = 0x00;
            send_all(sock, resp, 16);
            route_activated = 1;
            printf("Route activation response sent. Client: 0x%04X\n", client_addr);
        } else if (payload_type == DOIP_PAYLOAD_DIAG_MSG && route_activated) {
            printf("Received diagnostic request (len=%u)\n", payload_len);
            if (payload_len < 4) continue;
            uint16_t target_addr = (buf[8] << 8) | buf[9];
            uint16_t source_addr = (buf[10] << 8) | buf[11];
            uint8_t* uds_data = buf + 12;
            size_t uds_len = payload_len - 4;
            printf("UDS request from 0x%04X to 0x%04X: ", source_addr, target_addr);
            for (size_t i = 0; i < uds_len; ++i) printf("%02X ", uds_data[i]);
            printf("\n");

            uint8_t uds_resp[16] = {0};
            size_t  uds_resp_len = 0;
            if (uds_len == 3 && uds_data[0] == 0x22 && uds_data[1] == 0xF1 && uds_data[2] == 0x90) {
                uds_resp[0] = 0x62; uds_resp[1] = 0xF1; uds_resp[2] = 0x90;
                uds_resp[3] = 0x12; uds_resp[4] = 0x34; uds_resp[5] = 0x56; uds_resp[6] = 0x78;
                uds_resp_len = 7;
            } else {
                uds_resp[0] = 0x7F;
                uds_resp[1] = uds_data[0];
                uds_resp[2] = 0x11;
                uds_resp_len = 3;
            }

            uint8_t resp[32];
            doip_header_t* rh = (doip_header_t*)resp;
            rh->protocol_version = DOIP_PROTOCOL_VERSION;
            rh->inverse_version  = DOIP_INVERSE_VERSION;
            rh->payload_type     = htons(DOIP_PAYLOAD_DIAG_MSG_POS);
            rh->payload_length   = htonl(4 + uds_resp_len);
            resp[8]  = (source_addr >> 8) & 0xFF;
            resp[9]  = source_addr & 0xFF;
            resp[10] = (target_addr >> 8) & 0xFF;
            resp[11] = target_addr & 0xFF;
            memcpy(resp + 12, uds_resp, uds_resp_len);
            send_all(sock, resp, 12 + uds_resp_len);
            printf("Diagnostic response sent.\n");
        } else {
            printf("Unknown or unexpected message type: 0x%04X\n", payload_type);
        }
    }
    close(sock);
    return NULL;
}

int doip_server_run(const doip_server_config_t* config) {
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock < 0) {
        perror("socket");
        return -1;
    }
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(DOIP_TCP_PORT);
    if (bind(listen_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listen_sock);
        return -2;
    }
    if (listen(listen_sock, 5) < 0) {
        perror("listen");
        close(listen_sock);
        return -3;
    }
    printf("DoIP Server listening on port %d...\n", DOIP_TCP_PORT);

    while (1) {
        struct sockaddr_in cli_addr = {0};
        socklen_t cli_len = sizeof(cli_addr);
        int cli_sock = accept(listen_sock, (struct sockaddr*)&cli_addr, &cli_len);
        if (cli_sock < 0) {
            perror("accept");
            continue;
        }
        printf("Accepted connection from %s:%d\n",
               inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port));
        int* arg = malloc(sizeof(int) + sizeof(doip_server_config_t));
        arg[0] = cli_sock;
        memcpy(arg + 1, config, sizeof(doip_server_config_t));
        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, arg);
        pthread_detach(tid);
    }
    close(listen_sock);
    return 0;
}