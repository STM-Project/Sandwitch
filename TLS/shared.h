#pragma once
#include "bearssl.h"
typedef struct {
    uint32_t seq, start;
    unsigned count;
    uint16_t us[151];
} Frame;
typedef union {
    struct {
        volatile Frame frames[6];
        volatile uint16_t echo[1024];
        uint16_t upload[1024];
    } scope;
    struct {
        br_ssl_client_context client;
        // SMTP starts only after verified TLS. Renegotiation is disabled.
        union { br_x509_minimal_context cert; char output[1100]; };
        unsigned char buf[4421];
    } tls;
} Workspace;
extern Workspace workspace;
void scope_suspend(void);
