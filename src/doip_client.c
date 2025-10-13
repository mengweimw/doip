#include "doip_client.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>

int doip_client_init(doip_client_t* client, const doip_client_config_t* config) {
    memset(client, 0, sizeof(*client));
    memcpy(&client->config, config, sizeof(*config));
    client->tcp_sock = -1;
    client->udp_sock = -1;
    return 0;
}

// UDP 发现（简化版）
int doip_client_udp_discover(doip_client_t* client, char* out_server_ip, size_t ipbuf_len) {
    // 发送 DoIP Discovery Request, 接收 Announcement
    // 留空以简化，可填充UDP广播逻辑
    return -1;
}

// 建立TCP连接
int doip_client_connect(doip_client_t* client) {
    struct sockaddr_in serv_addr;
    client->tcp_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client->tcp_sock < 0) return -1;

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(client->config.tcp_port);
    inet_pton(AF_INET, client->config.server_ip, &serv_addr.sin_addr);

    if (connect(client->tcp_sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        close(client->tcp_sock);
        client->tcp_sock = -1;
        return -2;
    }
    return 0;
}

// 路由激活
int doip_client_route_activation(doip_client_t* client) {
    uint8_t buf[20];
    size_t len = 0;
    // 构造DoIP路由激活消息
    // DoIP通用头+路由激活payload
    // 头部8字节，payload见ISO 13400-2
    // 这里只做简化
    // ... 填充buf ...
    // send()
    return -1;
}

// 发送诊断请求
int doip_client_send_diag_request(doip_client_t* client, const uint8_t* req, size_t req_len) {
    // 构造DoIP诊断消息（DoIP头+UDS诊断数据）
    // 发送
    return -1;
}

// 接收诊断响应
int doip_client_recv_diag_response(doip_client_t* client, uint8_t* resp, size_t* resp_len) {
    // 阻塞接收，解析DoIP头，取出诊断payload
    return -1;
}

// 关闭连接
void doip_client_close(doip_client_t* client) {
    if (client->tcp_sock >= 0) close(client->tcp_sock);
    if (client->udp_sock >= 0) close(client->udp_sock);
    client->tcp_sock = client->udp_sock = -1;
}
