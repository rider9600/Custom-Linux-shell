#include "sham.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <openssl/evp.h>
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
static struct sockaddr_in peer_addr;
static socklen_t peer_len;
static double loss_rate = 0.0;
static uint16_t recv_window = MAX_WINDOW_PACKETS * MAX_PAYLOAD;
static int chat_mode = 0;

// Logging helper
static void log_event(const char *fmt, ...)
{
    if (!log_file)
        return;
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

// Simulate packet loss
static int drop_packet()
{
    if (loss_rate <= 0.0) return 0;
    return (rand() % 10000) < (int)(loss_rate * 10000);
}

// Send a packet
static ssize_t send_sham(const sham_packet_t *pkt)
{
    if (pkt->hdr.flags & SHAM_SYN) {
        if (pkt->hdr.flags & SHAM_ACK) {
            log_event("SND SYN-ACK SEQ=%u ACK=%u", pkt->hdr.seq_num, pkt->hdr.ack_num);
        } else {
            log_event("SND SYN SEQ=%u", pkt->hdr.seq_num);
        }
    } else if (pkt->hdr.flags & SHAM_FIN) {
        log_event("SND FIN SEQ=%u", pkt->hdr.seq_num);
    } else if (pkt->hdr.flags & SHAM_ACK && pkt->data_len == 0) {
        log_event("SND ACK=%u WIN=%u", pkt->hdr.ack_num, pkt->hdr.window_size);
    } else if (pkt->data_len > 0) {
        log_event("SND DATA SEQ=%u LEN=%zu", pkt->hdr.seq_num, pkt->data_len);
    }

    return sendto(sockfd, pkt, sizeof(sham_header_t) + pkt->data_len, 0,
                  (struct sockaddr *)&peer_addr, peer_len);
}

// Receive a packet
static ssize_t recv_sham(sham_packet_t *pkt)
{
    ssize_t n = recvfrom(sockfd, pkt, sizeof *pkt, 0,
                         (struct sockaddr *)&peer_addr, &peer_len);
    if (n < (ssize_t)sizeof(sham_header_t))
        return -1;
    
    size_t data_len = n - sizeof(sham_header_t);
    pkt->data_len = data_len;
    
    // Simulate packet loss on incoming DATA packets only
    if ((pkt->hdr.flags & SHAM_DATA) && drop_packet())
    {
        log_event("DROP DATA SEQ=%u", pkt->hdr.seq_num);
        return -1; // Simulate packet loss by returning error
    }
    
    if (pkt->hdr.flags & SHAM_SYN) {
        if (pkt->hdr.flags & SHAM_ACK) {
            log_event("RCV SYN-ACK SEQ=%u ACK=%u", pkt->hdr.seq_num, pkt->hdr.ack_num);
        } else {
            log_event("RCV SYN SEQ=%u", pkt->hdr.seq_num);
        }
    } else if (pkt->hdr.flags & SHAM_FIN) {
        log_event("RCV FIN SEQ=%u", pkt->hdr.seq_num);
    } else if (pkt->hdr.flags & SHAM_ACK && data_len == 0) {
        log_event("RCV ACK FOR SYN");
    } else if (data_len > 0) {
        log_event("RCV DATA SEQ=%u LEN=%zu", pkt->hdr.seq_num, data_len);
    }

    return n;
}

static void handle_chat_mode(uint32_t server_seq) {
    char input_buffer[MAX_PAYLOAD];
    sham_packet_t pkt, rsp;
    uint32_t expected_seq = 101; // Expected from client after handshake
    uint32_t my_seq = server_seq + 1;
    
    printf("Chat mode started. Type messages or '/quit' to exit.\n");
    
    while (1) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sockfd, &rfds);
        FD_SET(STDIN_FILENO, &rfds);
        
        int max_fd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;
        struct timeval timeout = {1, 0};
        
        int sel = select(max_fd + 1, &rfds, NULL, NULL, &timeout);
        
        if (sel > 0) {
            // Handle network input
            if (FD_ISSET(sockfd, &rfds)) {
                if (recv_sham(&pkt) > 0) {
                    if (pkt.hdr.flags & SHAM_FIN) {
                        // Client wants to close - four-way handshake
                        rsp.hdr.flags = SHAM_ACK;
                        rsp.hdr.seq_num = my_seq;
                        rsp.hdr.ack_num = pkt.hdr.seq_num + 1;
                        rsp.hdr.window_size = recv_window;
                        rsp.data_len = 0;
                        send_sham(&rsp);
                        log_event("SND ACK FOR FIN");
                        
                        // Send our FIN
                        rsp.hdr.flags = SHAM_FIN;
                        rsp.hdr.seq_num = my_seq;
                        rsp.hdr.ack_num = 0;
                        send_sham(&rsp);
                        
                        // Wait for final ACK
                        recv_sham(&pkt);
                        log_event("RCV ACK FOR FIN");
                        break;
                    } else if (pkt.data_len > 0 && pkt.hdr.seq_num == expected_seq) {
                        // Display received message
                        printf("Client: %.*s\n", (int)pkt.data_len, pkt.data);
                        expected_seq += pkt.data_len;
                        
                        // Send ACK
                        rsp.hdr.flags = SHAM_ACK;
                        rsp.hdr.seq_num = my_seq;
                        rsp.hdr.ack_num = expected_seq;
                        rsp.hdr.window_size = recv_window;
                        rsp.data_len = 0;
                        send_sham(&rsp);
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
                        rsp.hdr.flags = SHAM_FIN;
                        rsp.hdr.seq_num = my_seq;
                        rsp.hdr.ack_num = 0;
                        rsp.hdr.window_size = recv_window;
                        rsp.data_len = 0;
                        send_sham(&rsp);
                        
                        // Wait for ACK
                        recv_sham(&pkt);
                        log_event("RCV ACK FOR FIN");
                        
                        // Wait for client's FIN
                        recv_sham(&pkt);
                        
                        // Send final ACK
                        rsp.hdr.flags = SHAM_ACK;
                        rsp.hdr.ack_num = pkt.hdr.seq_num + 1;
                        send_sham(&rsp);
                        log_event("SND ACK FOR FIN");
                        break;
                    }
                    
                    // Send message
                    if (len > 0) {
                        memset(&rsp, 0, sizeof(rsp));
                        rsp.hdr.seq_num = my_seq;
                        rsp.hdr.flags = SHAM_DATA;
                        rsp.hdr.window_size = recv_window;
                        memcpy(rsp.data, input_buffer, len);
                        rsp.data_len = len;
                        
                        send_sham(&rsp);
                        my_seq += len;
                        
                        // Wait for ACK
                        recv_sham(&pkt);
                    }
                }
            }
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <port> [--chat] [loss_rate]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    
    int port = atoi(argv[1]);
    
    // Parse arguments
    int arg_idx = 2;
    while (arg_idx < argc) {
        if (strcmp(argv[arg_idx], "--chat") == 0) {
            chat_mode = 1;
            arg_idx++;
        } else {
            // Parse loss rate
            loss_rate = atof(argv[arg_idx]);
            arg_idx++;
        }
    }

    srand((unsigned)time(NULL) ^ (unsigned)getpid());

    // Setup socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { 
        perror("socket"); 
        exit(EXIT_FAILURE); 
    }

    memset(&peer_addr, 0, sizeof peer_addr);
    peer_len = sizeof peer_addr;
    struct sockaddr_in serv;
    memset(&serv, 0, sizeof serv);
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = INADDR_ANY;
    serv.sin_port = htons(port);
    
    if (bind(sockfd, (struct sockaddr *)&serv, sizeof serv) < 0) {
        perror("bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Setup logging
    if (getenv("RUDP_LOG"))
        log_file = fopen("server_log.txt", "w");

    // Three-way handshake
    sham_packet_t pkt, rsp;
    memset(&pkt, 0, sizeof pkt);
    memset(&rsp, 0, sizeof rsp);

    // Step 1: Receive SYN
    if (recv_sham(&pkt) < 0) {
        fprintf(stderr, "Failed to receive SYN\n");
        if (log_file) fclose(log_file);
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Extract output filename from SYN packet data (for file transfer mode)
    char output_filename[MAX_PAYLOAD];
    if (!chat_mode && pkt.data_len > 0 && pkt.data_len < MAX_PAYLOAD) {
        memcpy(output_filename, pkt.data, pkt.data_len);
        output_filename[pkt.data_len] = '\0';
        printf("Server will write to file: %s\n", output_filename);
    } else if (!chat_mode) {
        strcpy(output_filename, "received_file");
        printf("Using default filename: %s\n", output_filename);
    }

    // Step 2: Send SYN-ACK
    rsp.hdr.seq_num = (uint32_t)(rand() % 10000 + 5000);
    rsp.hdr.ack_num = pkt.hdr.seq_num + 1;
    rsp.hdr.flags = SHAM_SYN | SHAM_ACK;
    rsp.hdr.window_size = recv_window;
    rsp.data_len = 0;
    send_sham(&rsp);

    // Step 3: Receive ACK
    if (recv_sham(&pkt) < 0) {
        fprintf(stderr, "Failed to receive ACK for SYN\n");
        if (log_file) fclose(log_file);
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    uint32_t server_seq = rsp.hdr.seq_num;
    
    if (chat_mode) {
        handle_chat_mode(server_seq);
    } else {
        // File transfer mode
        int fd = open(output_filename, O_CREAT | O_WRONLY | O_TRUNC, 0666);
        if (fd < 0) {
            perror("open");
            if (log_file) fclose(log_file);
            close(sockfd);
            exit(EXIT_FAILURE);
        }
        
        uint32_t expected = pkt.hdr.seq_num;  // Expect next data at this seq_num
        sham_packet_t buffer[MAX_WINDOW_PACKETS];
        memset(buffer, 0, sizeof buffer);
        int buf_count = 0;

        while (1)
        {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(sockfd, &rfds);
            struct timeval timeout = {RTO_USEC / 1000000, RTO_USEC % 1000000};
            int sel = select(sockfd + 1, &rfds, NULL, NULL, &timeout);
            
            if (sel > 0 && FD_ISSET(sockfd, &rfds))
            {
                if (recv_sham(&pkt) < 0) continue;
                
                if (pkt.hdr.flags & SHAM_FIN)
                {
                    // Four-way handshake: ACK the client's FIN
                    rsp.hdr.flags = SHAM_ACK;
                    rsp.hdr.ack_num = pkt.hdr.seq_num + 1;
                    rsp.hdr.seq_num = server_seq + 1;
                    rsp.hdr.window_size = recv_window;
                    rsp.data_len = 0;
                    send_sham(&rsp);
                    log_event("SND ACK FOR FIN");
                    
                    // Send our FIN
                    rsp.hdr.flags = SHAM_FIN;
                    rsp.hdr.seq_num = server_seq + 1;
                    rsp.hdr.ack_num = 0;
                    send_sham(&rsp);
                    
                    // Wait for ACK to our FIN
                    recv_sham(&pkt);
                    log_event("RCV ACK FOR FIN");
                    break;
                }
                
                if (pkt.hdr.seq_num == expected && (pkt.hdr.flags & SHAM_DATA))
                {
                    // Write in-order packet
                    if (pkt.data_len > 0 && pkt.data_len <= MAX_PAYLOAD) {
                        ssize_t written = write(fd, pkt.data, pkt.data_len);
                        if (written < 0) {
                            perror("write");
                        } else if ((size_t)written < pkt.data_len) {
                            fprintf(stderr, "Short write: expected %zu, wrote %zd\n",
                                    pkt.data_len, written);
                        }
                    }
                    expected += pkt.data_len;
                    
                    // Deliver buffered packets
                    int delivered;
                    do {
                        delivered = 0;
                        for (int i = 0; i < buf_count; ++i)
                        {
                            if (buffer[i].hdr.seq_num == expected)
                            {
                                if (buffer[i].data_len > 0 && buffer[i].data_len <= MAX_PAYLOAD) {
                                    ssize_t bw = write(fd, buffer[i].data, buffer[i].data_len);
                                    if (bw < 0) {
                                        perror("write");
                                    } else if ((size_t)bw < buffer[i].data_len) {
                                        fprintf(stderr, "Short write: expected %zu, wrote %zd\n",
                                                buffer[i].data_len, bw);
                                    }
                                }
                                expected += buffer[i].data_len;
                                
                                // Remove from buffer
                                if (i < buf_count - 1)
                                    memmove(&buffer[i], &buffer[i + 1], 
                                           sizeof(sham_packet_t) * (buf_count - i - 1));
                                buf_count--;
                                delivered = 1;
                                break;
                            }
                        }
                    } while (delivered);
                }
                else if (pkt.hdr.seq_num > expected && buf_count < MAX_WINDOW_PACKETS && (pkt.hdr.flags & SHAM_DATA))
                {
                    // Buffer out-of-order packet
                    buffer[buf_count++] = pkt;
                }
                
                // Send cumulative ACK
                rsp.hdr.seq_num = server_seq + 1;
                rsp.hdr.flags = SHAM_ACK;
                rsp.hdr.ack_num = expected;
                rsp.hdr.window_size = recv_window - buf_count * MAX_PAYLOAD;
                rsp.data_len = 0;
                send_sham(&rsp);
            }
        }

        close(fd);

        // Compute MD5 using EVP
        unsigned char md[EVP_MAX_MD_SIZE];
        unsigned int md_len = 0;
        int in = open(output_filename, O_RDONLY);
        if (in < 0) {
            perror("open for MD5");
            if (log_file) fclose(log_file);
            close(sockfd);
            exit(EXIT_FAILURE);
        }

        EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
        if (mdctx == NULL) {
            fprintf(stderr, "EVP_MD_CTX_new failed\n");
            close(in);
            if (log_file) fclose(log_file);
            close(sockfd);
            exit(EXIT_FAILURE);
        }

        if (EVP_DigestInit_ex(mdctx, EVP_md5(), NULL) != 1) {
            fprintf(stderr, "EVP_DigestInit_ex failed\n");
            EVP_MD_CTX_free(mdctx);
            close(in);
            if (log_file) fclose(log_file);
            close(sockfd);
            exit(EXIT_FAILURE);
        }

        uint8_t readbuf[4096];
        ssize_t r;
        while ((r = read(in, readbuf, sizeof readbuf)) > 0) {
            if (EVP_DigestUpdate(mdctx, readbuf, (size_t)r) != 1) {
                fprintf(stderr, "EVP_DigestUpdate failed\n");
                EVP_MD_CTX_free(mdctx);
                close(in);
                if (log_file) fclose(log_file);
                close(sockfd);
                exit(EXIT_FAILURE);
            }
        }

        if (EVP_DigestFinal_ex(mdctx, md, &md_len) != 1) {
            fprintf(stderr, "EVP_DigestFinal_ex failed\n");
            EVP_MD_CTX_free(mdctx);
            close(in);
            if (log_file) fclose(log_file);
            close(sockfd);
            exit(EXIT_FAILURE);
        }

        EVP_MD_CTX_free(mdctx);
        close(in);

        // Print MD5 in required format
        printf("MD5: ");
        for (unsigned int i = 0; i < md_len; ++i)
            printf("%02x", md[i]);
        printf("\n");
    }

    if (log_file)
        fclose(log_file);
    close(sockfd);
    return 0;
}