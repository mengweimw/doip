#include "doip_client.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// 解析用户输入的16进制字符串为字节数组
int parse_hex_string(const char* str, uint8_t* out, size_t* out_len) {
    size_t len = 0;
    const char *p = str;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == 0) break;
        char byte_str[3] = {0};
        if (sscanf(p, "%2s", byte_str) != 1) return -1;
        out[len++] = (uint8_t)strtol(byte_str, NULL, 16);
        p += strlen(byte_str);
        while (*p == ' ' || *p == '\t') p++;
    }
    *out_len = len;
    return 0;
}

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

    printf("请输入UDS指令(如: 22 F1 90)，输入 exit 退出\n");

    char line[256];

    while (1) {
        printf("UDS> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        // 移除结尾换行
        line[strcspn(line, "\r\n")] = 0;
        if (strcmp(line, "exit") == 0) break;
        if (strlen(line) == 0) continue;

        uint8_t uds_req[64];
        size_t req_len = 0;
        if (parse_hex_string(line, uds_req, &req_len) != 0 || req_len == 0) {
            printf("输入有误，请重新输入\n");
            continue;
        }

        if (doip_client_send_diag_request(&client, uds_req, req_len) != 0) {
            printf("Send diag request failed\n");
            continue;
        }

        uint8_t uds_resp[256];
        size_t resp_len = sizeof(uds_resp);
        if (doip_client_recv_diag_response(&client, uds_resp, &resp_len) == 0) {
            printf("Received UDS response (%zu bytes): ", resp_len);
            for (size_t i = 0; i < resp_len; ++i)
                printf("%02X ", uds_resp[i]);
            printf("\n");
        } else {
            printf("Receive UDS response failed.\n");
        }
    }

    doip_client_close(&client);
    printf("已退出\n");
    return 0;
}
