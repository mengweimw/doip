#ifndef DOIP_COMMON_H
#define DOIP_COMMON_H

#include <stdint.h>

#define DOIP_TCP_PORT        13400

typedef struct {
    uint8_t  protocol_version;
    uint8_t  inverse_version;
    uint16_t payload_type; // BE
    uint32_t payload_length; // BE
} __attribute__((packed)) doip_header_t;

#define DOIP_PROTOCOL_VERSION 0x02
#define DOIP_INVERSE_VERSION  0xFD

#define DOIP_PAYLOAD_ROUTING_ACTIVATION_REQ 0x0005
#define DOIP_PAYLOAD_ROUTING_ACTIVATION_RES 0x0006
#define DOIP_PAYLOAD_DIAG_MSG               0x8001
#define DOIP_PAYLOAD_DIAG_MSG_POS           0x8002

#endif // DOIP_COMMON_H