#ifndef DOIP_SERVER_H
#define DOIP_SERVER_H

#include <stdint.h>
#include <stddef.h>

#define DOIP_TCP_PORT        13400

typedef struct {
    uint16_t logical_addr; // Server/ECU logical address
    uint16_t client_addr;  // 允许的客户端 logical address（可选，可做校验）
} doip_server_config_t;

#ifdef __cplusplus
extern "C" {
#endif

int doip_server_run(const doip_server_config_t* config);

#ifdef __cplusplus
}
#endif

#endif // DOIP_SERVER_H