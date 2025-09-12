#include "sham.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static FILE *log_file = NULL;
static int sockfd;
static struct sockaddr_in serv_addr;
static socklen_t serv_len;
static uint16_t send_window = MAX_WINDOW_PACKETS * MAX_PAYLOAD;
static int chat_mode = 0;

// Logging helper
static void log_event(const char *fmt, ...) {
    if (!log_file) return;
    struct timeval tv; 
    gettimeofday(&tv, NULL);
    char tbuf[64]; 
    time_t sec = tv.tv_sec;
    strftime(tbuf, sizeof tbuf, "%Y-%m-%d %H:%M:%S", localtime(&sec));
    fprintf(log_file, "[%s.%06ld] [LOG] ", tbuf, tv.tv_usec);
    va_list ap; 
    va_start(ap, fmt);
    vfprintf(log_file, fmt, ap); 
    va_end(ap);
    fprintf(log_file, "\n"); 
    fflush(log_file);
}

// Send and receive wrappers
static ssize_t send_sham(const sham_packet_t *pkt) {
    const char *pkt_type = "DATA";
    if (pkt->hdr.flags & SHAM_SYN) {
        if (pkt->hdr.flags & SHAM_ACK) {
            pkt_type = "SYN-ACK";
        } else {
            pkt_type = "SYN";
        }
    } else if (pkt->hdr.flags & SHAM_FIN) {
        pkt_type = "FIN";
    } else if (pkt->hdr.flags & SHAM_ACK) {
        pkt_type = "ACK";
    }

    if (pkt->hdr.flags & SHAM_SYN) {
        log_event("SND %s SEQ=%u", pkt_type, pkt->hdr.seq_num);
    } else if (pkt->hdr.flags & SHAM_FIN) {
        log_event("SND %s SEQ=%u", pkt_type, pkt->hdr.seq_num);
    } else if (pkt->hdr.flags & SHAM_ACK && !(pkt->hdr.flags & SHAM_DATA)) {
        log_event("SND ACK=%u WIN=%u", pkt->hdr.ack_num, pkt->hdr.window_size);
    } else if (pkt->hdr.flags & SHAM_DATA) {
        log_event("SND DATA SEQ=%u LEN=%zu", pkt->hdr.seq_num, pkt->data_len);
    }

    return sendto(sockfd, pkt, sizeof(sham_header_t) + pkt->data_len, 0,
                  (struct sockaddr *)&serv_addr, serv_len);
}
static ssize_t recv_sham(sham_packet_t *pkt) {
    ssize_t n = recvfrom(sockfd, pkt, sizeof *pkt, 0,
                         (struct sockaddr *)&serv_addr, &serv_len);
    if (n < (ssize_t)sizeof(sham_header_t)) return -1;
    pkt->data_len = n - sizeof(sham_header_t);
    
    const char *pkt_type = "DATA";
    if (pkt->hdr.flags & SHAM_SYN) {
        if (pkt->hdr.flags & SHAM_ACK) {
            pkt_type = "SYN-ACK";
        } else {
            pkt_type = "SYN";
        }
    } else if (pkt->hdr.flags & SHAM_FIN) {
        pkt_type = "FIN";
    } else if (pkt->hdr.flags & SHAM_ACK) {
        pkt_type = "ACK";
    }

    if (pkt->hdr.flags & SHAM_SYN) {
        if (pkt->hdr.flags & SHAM_ACK) {
            log_event("RCV SYN-ACK SEQ=%u ACK=%u", pkt->hdr.seq_num, pkt->hdr.ack_num);
        } else {
            log_event("RCV SYN SEQ=%u", pkt->hdr.seq_num);
        }
    } else if (pkt->hdr.flags & SHAM_FIN) {
        log_event("RCV FIN SEQ=%u", pkt->hdr.seq_num);
    } else if (pkt->hdr.flags & SHAM_ACK && pkt->data_len == 0) {
        log_event("RCV ACK=%u", pkt->hdr.ack_num);
    } else if (pkt->data_len > 0) {
        log_event("RCV DATA SEQ=%u LEN=%zu", pkt->hdr.seq_num, pkt->data_len);
    }

    // ✅ Silence unused-variable warning
    (void)pkt_type;

    return n;
}

static void handle_chat_mode(uint32_t *next_seq, uint32_t server_seq) {
    (void)server_seq;
    fd_set rfds;
    char input_buffer[MAX_PAYLOAD];
    sham_packet_t pkt, rsp;
    
    printf("Chat mode started. Type messages or '/quit' to exit.\n");
    
    while (1) {
        FD_ZERO(&rfds);
        FD_SET(sockfd, &rfds);
        FD_SET(STDIN_FILENO, &rfds);
        
        int max_fd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;
        struct timeval timeout = {1, 0};
        
        int sel = select(max_fd + 1, &rfds, NULL, NULL, &timeout);
        
        if (sel > 0) {
            // Handle network input
            if (FD_ISSET(sockfd, &rfds)) {
                if (recv_sham(&rsp) > 0) {
                    if (rsp.hdr.flags & SHAM_FIN) {
                        // Server wants to close
                        pkt.hdr.flags = SHAM_ACK;
                        pkt.hdr.seq_num = *next_seq;
                        pkt.hdr.ack_num = rsp.hdr.seq_num + 1;
                        pkt.hdr.window_size = send_window;
                        pkt.data_len = 0;
                        send_sham(&pkt);
                        
                        // Send our FIN
                        pkt.hdr.flags = SHAM_FIN;
                        pkt.hdr.seq_num = *next_seq;
                        pkt.hdr.ack_num = 0;
                        send_sham(&pkt);
                        
                        // Wait for ACK
                        recv_sham(&rsp);
                        log_event("RCV ACK FOR FIN");
                        break;
                    } else if (rsp.data_len > 0) {
                        // Display received message
                        printf("Server: %.*s\n", (int)rsp.data_len, rsp.data);
                        
                        // Send ACK
                        pkt.hdr.flags = SHAM_ACK;
                        pkt.hdr.seq_num = *next_seq;
                        pkt.hdr.ack_num = rsp.hdr.seq_num + rsp.data_len;
                        pkt.hdr.window_size = send_window;
                        pkt.data_len = 0;
                        send_sham(&pkt);
                    }
                }
            }
            
            // Handle keyboard input
            if (FD_ISSET(STDIN_FILENO, &rfds)) {
                if (fgets(input_buffer, sizeof(input_buffer), stdin)) {
                    // Remove newline
                    size_t len = strlen(input_buffer);
                    if (len > 0 && input_buffer[len-1] == '\n') {
                        input_buffer[len-1] = '\0';
                        len--;
                    }
                    
                    // Check for quit command
                    if (strcmp(input_buffer, "/quit") == 0) {
                        // Initiate FIN handshake
                        pkt.hdr.flags = SHAM_FIN;
                        pkt.hdr.seq_num = *next_seq;
                        pkt.hdr.ack_num = 0;
                        pkt.hdr.window_size = send_window;
                        pkt.data_len = 0;
                        send_sham(&pkt);
                        
                        // Wait for ACK
                        recv_sham(&rsp);
                        log_event("RCV ACK FOR FIN");
                        
                        // Wait for server's FIN
                        recv_sham(&rsp);
                        
                        // Send final ACK
                        pkt.hdr.flags = SHAM_ACK;
                        pkt.hdr.ack_num = rsp.hdr.seq_num + 1;
                        send_sham(&pkt);
                        break;
                    }
                    
                    // Send message
                    if (len > 0) {
                        memset(&pkt, 0, sizeof(pkt));
                        pkt.hdr.seq_num = *next_seq;
                        pkt.hdr.flags = SHAM_DATA;
                        pkt.hdr.window_size = send_window;
                        memcpy(pkt.data, input_buffer, len);
                        pkt.data_len = len;
                        
                        send_sham(&pkt);
                        *next_seq += len;
                        
                        // Wait for ACK
                        recv_sham(&rsp);
                    }
                }
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <server_ip> <server_port> [<infile> <outfile>] [--chat] [loss_rate]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    const char *srv_ip = argv[1];
    int port = atoi(argv[2]);
    const char *infile = NULL;
    const char *outfile = NULL;
    
    // Parse arguments
    int arg_idx = 3;
    while (arg_idx < argc) {
        if (strcmp(argv[arg_idx], "--chat") == 0) {
            chat_mode = 1;
            arg_idx++;
        } else if (!chat_mode && arg_idx + 1 < argc) {
            // File transfer mode arguments
            infile = argv[arg_idx];
            outfile = argv[arg_idx + 1];
            arg_idx += 2;
        } else {
            // Skip loss_rate parameter (not used by client)
            arg_idx++;
        }
    }
    
    if (!chat_mode && (!infile || !outfile)) {
        fprintf(stderr, "File transfer mode requires <infile> and <outfile>\n");
        exit(EXIT_FAILURE);
    }

    // Setup socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    
    serv_len = sizeof serv_addr;
    memset(&serv_addr, 0, serv_len);
    serv_addr.sin_family = AF_INET;
    inet_pton(AF_INET, srv_ip, &serv_addr.sin_addr);
    serv_addr.sin_port = htons(port);

    // Logging
    if (getenv("RUDP_LOG")) {
        log_file = fopen("client_log.txt", "w");
    }

    // Three-way handshake
    sham_packet_t pkt, rsp;
    memset(&pkt, 0, sizeof(pkt));
    memset(&rsp, 0, sizeof(rsp));
    
    // Step 1: Send SYN
    pkt.hdr.seq_num = 100;  // Initial sequence number
    pkt.hdr.ack_num = 0;
    pkt.hdr.flags = SHAM_SYN;
    pkt.hdr.window_size = send_window;
    
    if (!chat_mode) {
        // Send output filename in SYN packet data for file transfer
        size_t filename_len = strlen(outfile) + 1;
        if (filename_len > MAX_PAYLOAD) {
            fprintf(stderr, "Output filename too long (max %d chars)\n", MAX_PAYLOAD - 1);
            exit(EXIT_FAILURE);
        }
        memcpy(pkt.data, outfile, filename_len);
        pkt.data_len = filename_len;
    } else {
        pkt.data_len = 0;
    }
    
    send_sham(&pkt);
    
    // Step 2: Receive SYN-ACK
    if (recv_sham(&rsp) < 0) {
        fprintf(stderr, "Failed to receive SYN-ACK\n");
        exit(EXIT_FAILURE);
    }
    
    // Step 3: Send ACK
    pkt.hdr.seq_num++;
    pkt.hdr.ack_num = rsp.hdr.seq_num + 1;
    pkt.hdr.flags = SHAM_ACK;
    pkt.data_len = 0;
    send_sham(&pkt);
    log_event("SND ACK FOR SYN");

    uint32_t next_seq = pkt.hdr.seq_num;
    
    if (chat_mode) {
        handle_chat_mode(&next_seq, rsp.hdr.seq_num);
    } else {
        // File transfer mode
        int fd = open(infile, O_RDONLY);
        if (fd < 0) {
            perror("open input file");
            exit(EXIT_FAILURE);
        }
        
        sham_packet_t window[MAX_WINDOW_PACKETS];
        struct timeval timers[MAX_WINDOW_PACKETS] = {{0}};
        int win_count = 0;
        int file_done = 0;

        // Fill initial window
        for (; win_count < MAX_WINDOW_PACKETS; ++win_count) {
            ssize_t r = read(fd, window[win_count].data, MAX_PAYLOAD);
            if (r <= 0) { 
                file_done = 1;
                break; 
            }
            window[win_count].hdr.seq_num = next_seq;
            window[win_count].hdr.ack_num = 0;
            window[win_count].hdr.flags = SHAM_DATA;
            window[win_count].hdr.window_size = send_window;
            window[win_count].data_len = r;
            next_seq += r;
            send_sham(&window[win_count]);
            gettimeofday(&timers[win_count], NULL);
        }

        // ACK handling and retransmission
        fd_set rfds;
        while (1) {
            FD_ZERO(&rfds);
            FD_SET(sockfd, &rfds);
            struct timeval timeout = {0, 100000};
            select(sockfd+1, &rfds, NULL, NULL, &timeout);

            // Receive ACK
            if (FD_ISSET(sockfd, &rfds)) {
                if (recv_sham(&rsp) > 0) {
                    if (rsp.hdr.flags & SHAM_FIN) {
                        // Server initiated FIN - reply ACK and send FIN
                        pkt.hdr.flags = SHAM_ACK;
                        pkt.hdr.seq_num = next_seq;
                        pkt.hdr.ack_num = rsp.hdr.seq_num + 1;
                        pkt.data_len = 0;
                        send_sham(&pkt);
                        log_event("SND ACK FOR FIN");
                        
                        pkt.hdr.flags = SHAM_FIN;
                        pkt.hdr.seq_num = next_seq;
                        pkt.hdr.ack_num = 0;
                        send_sham(&pkt);
                        
                        recv_sham(&rsp); // ACK for FIN
                        log_event("RCV ACK FOR FIN");
                        break;
                    }
                    
                    // Slide window based on cumulative ACK
                    uint32_t ack = rsp.hdr.ack_num;
                    int shift = 0;
                    while (shift < win_count &&
                           window[shift].hdr.seq_num + window[shift].data_len <= ack) {
                        shift++;
                    }
                    if (shift > 0) {
                        memmove(window, &window[shift], sizeof *window * (win_count - shift));
                        memmove(timers, &timers[shift], sizeof *timers * (win_count - shift));
                        win_count -= shift;
                    }
                    
                    // Fill new packets
                    while (win_count < MAX_WINDOW_PACKETS && !file_done) {
                        ssize_t r = read(fd, window[win_count].data, MAX_PAYLOAD);
                        if (r <= 0) {
                            file_done = 1;
                            break;
                        }
                        window[win_count].hdr.seq_num = next_seq;
                        window[win_count].hdr.ack_num = 0;
                        window[win_count].data_len = r;
                        window[win_count].hdr.flags = SHAM_DATA;
                        window[win_count].hdr.window_size = send_window;
                        next_seq += r;
                        send_sham(&window[win_count]);
                        gettimeofday(&timers[win_count], NULL);
                        win_count++;
                    }
                    
                    // Check if transfer is complete
                    if (file_done && win_count == 0) {
                        // All data sent and acknowledged, initiate FIN
                        pkt.hdr.flags = SHAM_FIN;
                        pkt.hdr.seq_num = next_seq;
                        pkt.hdr.ack_num = 0;
                        pkt.hdr.window_size = send_window;
                        pkt.data_len = 0;
                        send_sham(&pkt);
                        
                        recv_sham(&rsp); // ACK for FIN
                        log_event("RCV ACK FOR FIN");
                        
                        // Send final ACK
                        pkt.hdr.flags = SHAM_ACK;
                        pkt.hdr.ack_num = rsp.hdr.seq_num + 1;
                        send_sham(&pkt);
                        log_event("SND ACK FOR FIN");
                        break;
                    }
                }
            }
            
            // Retransmission timeout check
            struct timeval now; 
            gettimeofday(&now, NULL);
            for (int i = 0; i < win_count; ++i) {
                long elapsed = (now.tv_sec - timers[i].tv_sec) * 1000000L +
                               (now.tv_usec - timers[i].tv_usec);
                if (elapsed > RTO_USEC) {
                    log_event("TIMEOUT SEQ=%u", window[i].hdr.seq_num);
                    send_sham(&window[i]);
                    gettimeofday(&timers[i], NULL);
                    log_event("RETX DATA SEQ=%u LEN=%zu",
                              window[i].hdr.seq_num, window[i].data_len);
                }
            }
        }

        close(fd);
    }

    if (log_file) fclose(log_file);
    close(sockfd);
    return 0;
}