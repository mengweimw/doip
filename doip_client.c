#include "doip_client.h"
#include "doip_common.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>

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

int doip_client_init(doip_client_t* client, const doip_client_config_t* config) {
    memset(client, 0, sizeof(*client));
    memcpy(&client->config, config, sizeof(*config));
    client->tcp_sock = -1;
    return 0;
}

int doip_client_connect(doip_client_t* client) {
    struct sockaddr_in serv_addr;
    client->tcp_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client->tcp_sock < 0) {
        perror("socket");
        return -1;
    }
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(client->config.tcp_port);
    if (inet_pton(AF_INET, client->config.server_ip, &serv_addr.sin_addr) != 1) {
        perror("inet_pton");
        close(client->tcp_sock);
        return -2;
    }
    if (connect(client->tcp_sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("connect");
        close(client->tcp_sock);
        return -3;
    }
    return 0;
}

int doip_client_route_activation(doip_client_t* client) {
    uint8_t buf[32];
    doip_header_t *hdr = (doip_header_t*)buf;
    hdr->protocol_version = DOIP_PROTOCOL_VERSION;
    hdr->inverse_version  = DOIP_INVERSE_VERSION;
    hdr->payload_type     = htons(DOIP_PAYLOAD_ROUTING_ACTIVATION_REQ);
    hdr->payload_length   = htonl(8);

    uint16_t source_addr = htons(client->config.logical_addr);
    buf[8]  = (source_addr >> 8) & 0xFF;
    buf[9]  = source_addr & 0xFF;
    buf[10] = 0x00; // activation_type: 0x00 = default
    buf[11] = 0x00; // reserved
    buf[12] = 0x00; buf[13] = 0x00; buf[14] = 0x00; buf[15] = 0x00; // oem_data

    if (send_all(client->tcp_sock, buf, 16) != 0) {
        perror("send routing activation");
        return -1;
    }

    uint8_t resp[32];
    if (recv_all(client->tcp_sock, resp, 16) != 0) {
        perror("recv routing activation");
        return -2;
    }
    doip_header_t *rh = (doip_header_t*)resp;
    uint16_t payload_type = ntohs(rh->payload_type);
    if (payload_type != DOIP_PAYLOAD_ROUTING_ACTIVATION_RES) {
        printf("Unexpected payload_type 0x%04X\n", payload_type);
        return -3;
    }
    printf("Route activation success.\n");
    return 0;
}

int doip_client_send_diag_request(doip_client_t* client, const uint8_t* req, size_t req_len) {
    uint8_t buf[128];
    doip_header_t *hdr = (doip_header_t*)buf;
    hdr->protocol_version = DOIP_PROTOCOL_VERSION;
    hdr->inverse_version  = DOIP_INVERSE_VERSION;
    hdr->payload_type     = htons(DOIP_PAYLOAD_DIAG_MSG);
    hdr->payload_length   = htonl(4 + req_len);

    uint16_t ta = htons(client->config.target_addr);
    uint16_t sa = htons(client->config.logical_addr);
    buf[8]  = (ta >> 8) & 0xFF;
    buf[9]  = ta & 0xFF;
    buf[10] = (sa >> 8) & 0xFF;
    buf[11] = sa & 0xFF;
    memcpy(buf + 12, req, req_len);

    if (send_all(client->tcp_sock, buf, 12 + req_len) != 0) {
        perror("send diag request");
        return -1;
    }
    return 0;
}

int doip_client_recv_diag_response(doip_client_t* client, uint8_t* resp, size_t* resp_len) {
    uint8_t hdr_buf[8];
    if (recv_all(client->tcp_sock, hdr_buf, 8) != 0) {
        perror("recv diag header");
        return -1;
    }
    doip_header_t *hdr = (doip_header_t*)hdr_buf;
    uint16_t payload_type = ntohs(hdr->payload_type);
    uint32_t payload_length = ntohl(hdr->payload_length);

    if (payload_type != DOIP_PAYLOAD_DIAG_MSG_POS && payload_type != DOIP_PAYLOAD_DIAG_MSG) {
        printf("Unexpected diag resp type: 0x%04X\n", payload_type);
        return -2;
    }
    if (payload_length > *resp_len) {
        printf("Response buffer too small.\n");
        return -3;
    }
    if (recv_all(client->tcp_sock, resp, payload_length) != 0) {
        perror("recv diag payload");
        return -4;
    }
    *resp_len = payload_length;
    return 0;
}

void doip_client_close(doip_client_t* client) {
    if (client->tcp_sock >= 0) close(client->tcp_sock);
    client->tcp_sock = -1;
}