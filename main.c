#include "doip_server.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    uint16_t ecu_addr = 0x0E80;
    if (argc > 1) ecu_addr = (uint16_t)strtol(argv[1], NULL, 0);

    doip_server_config_t config = {
        .logical_addr = ecu_addr,
        .client_addr  = 0x0E00 // 可选：用于校验来源
    };
    printf("DoIP Server ECU logical address: 0x%04X\n", config.logical_addr);

    doip_server_run(&config);
    return 0;
}