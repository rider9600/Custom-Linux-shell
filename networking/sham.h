#ifndef SHAM_H
#define SHAM_H

#include <stdint.h>
#include <stddef.h>

#define MAX_PAYLOAD 1024
#define MAX_WINDOW_PACKETS 10
#define RTO_USEC 500000  // 500 ms
#define MAX_BUF_SIZE 2048

// S.H.A.M. flags
#define SHAM_SYN 0x1
#define SHAM_ACK 0x2
#define SHAM_FIN 0x4
#define SHAM_DATA 0x8

// Packet header - exactly as specified in requirements
typedef struct {
    uint32_t seq_num;      // Sequence Number
    uint32_t ack_num;      // Acknowledgment Number  
    uint16_t flags;        // Control flags (SYN, ACK, FIN, DATA)
    uint16_t window_size;  // Flow control window size
} sham_header_t;

// Full packet
typedef struct {
    sham_header_t hdr;
    uint8_t data[MAX_PAYLOAD];
    size_t data_len;       // Not part of wire format, used internally
} sham_packet_t;

#endif // SHAM_H