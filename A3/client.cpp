#include <iostream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#define SERVER_PORT 12345
#define CLIENT_PORT 54321
#define IP_HDRLEN 20
#define TCP_HDRLEN 20

// Calculate checksum for IP and TCP headers
unsigned short checksum(unsigned short *ptr, int nbytes) {
    long sum = 0;
    unsigned short oddbyte;
    while (nbytes > 1) {
        sum += *ptr++;
        nbytes -= 2;
    }
    if (nbytes == 1) {
        oddbyte = 0;
        *((unsigned char *)&oddbyte) = *(unsigned char *)ptr;
        sum += oddbyte;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    return (unsigned short)(~sum);
}

// Pseudo header for TCP checksum calculation
struct pseudo_header {
    uint32_t src;
    uint32_t dst;
    uint8_t zero;
    uint8_t protocol;
    uint16_t length;
};

// Helper to print important TCP flags and sequence info
void print_tcp_flags(struct tcphdr *tcp) {
    std::cout << "[+] TCP Flags:"
              << " SYN: " << (int)tcp->syn
              << " ACK: " << (int)tcp->ack
              << " FIN: " << (int)tcp->fin
              << " RST: " << (int)tcp->rst
              << " PSH: " << (int)tcp->psh
              << " SEQ: " << ntohl(tcp->seq)
              << std::endl;
}

// Performs the TCP 3-way handshake manually
void perform_tcp_handshake(const char *server_ip, int timeout_secs) {
    // Create raw socket
    int sock = socket(AF_INET, SOCK_RAW, IPPROTO_TCP);
    if (sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Tell kernel we’ll build IP headers manually
    int one = 1;
    if (setsockopt(sock, IPPROTO_IP, IP_HDRINCL, &one, sizeof(one)) < 0) {
        perror("setsockopt() failed");
        exit(EXIT_FAILURE);
    }

    // Set socket receive timeout
    struct timeval timeout;
    timeout.tv_sec = timeout_secs;
    timeout.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    // Packet buffer and initialization
    char packet[IP_HDRLEN + TCP_HDRLEN];
    memset(packet, 0, sizeof(packet));

    // Fill IP header
    struct iphdr *ip = (struct iphdr *)packet;
    ip->ihl = 5;
    ip->version = 4;
    ip->tos = 0;
    ip->tot_len = htons(IP_HDRLEN + TCP_HDRLEN);
    ip->id = htons(54321);
    ip->frag_off = 0;
    ip->ttl = 64;
    ip->protocol = IPPROTO_TCP;
    ip->saddr = inet_addr("127.0.0.1");
    ip->daddr = inet_addr(server_ip);
    ip->check = checksum((unsigned short *)ip, IP_HDRLEN);

    // Fill TCP header for SYN packet
    struct tcphdr *tcp = (struct tcphdr *)(packet + IP_HDRLEN);
    tcp->source = htons(CLIENT_PORT);
    tcp->dest = htons(SERVER_PORT);
    tcp->seq = htonl(200); // Initial sequence number
    tcp->ack_seq = 0;
    tcp->doff = 5;
    tcp->syn = 1;
    tcp->window = htons(8192);
    tcp->check = 0;

    // Prepare pseudo-header and calculate TCP checksum
    char pseudo_packet[sizeof(pseudo_header) + TCP_HDRLEN];
    pseudo_header psh;
    psh.src = ip->saddr;
    psh.dst = ip->daddr;
    psh.zero = 0;
    psh.protocol = IPPROTO_TCP;
    psh.length = htons(TCP_HDRLEN);

    memcpy(pseudo_packet, &psh, sizeof(psh));
    memcpy(pseudo_packet + sizeof(psh), tcp, TCP_HDRLEN);
    tcp->check = checksum((unsigned short *)pseudo_packet, sizeof(pseudo_packet));

    // Destination address
    struct sockaddr_in dest;
    dest.sin_family = AF_INET;
    dest.sin_port = tcp->dest;
    dest.sin_addr.s_addr = ip->daddr;

    // Send SYN
    if (sendto(sock, packet, sizeof(packet), 0, (struct sockaddr *)&dest, sizeof(dest)) < 0) {
        perror("sendto() failed");
        exit(EXIT_FAILURE);
    }

    std::cout << "[+] Sent SYN to " << server_ip << std::endl;

    // Receive buffer for SYN-ACK
    char buffer[65536];
    struct sockaddr_in recv_addr;
    socklen_t addr_len = sizeof(recv_addr);

    // Wait for SYN-ACK
    while (true) {
        int bytes = recvfrom(sock, buffer, sizeof(buffer), 0, (struct sockaddr *)&recv_addr, &addr_len);
        if (bytes < 0) {
            perror("recvfrom() failed or timed out");
            exit(EXIT_FAILURE);
        }

        struct iphdr *ip_recv = (struct iphdr *)buffer;
        struct tcphdr *tcp_recv = (struct tcphdr *)(buffer + ip_recv->ihl * 4);

        if (tcp_recv->rst) continue; // Ignore RST packets

        // Print flag info for debugging
        if ((tcp_recv->syn && !tcp_recv->ack) || (tcp_recv->syn && tcp_recv->ack)) {
            print_tcp_flags(tcp_recv);
        }

        // If SYN-ACK received with expected ACK number
        if (ntohs(tcp_recv->source) == SERVER_PORT &&
            ntohs(tcp_recv->dest) == CLIENT_PORT &&
            tcp_recv->syn == 1 && tcp_recv->ack == 1 &&
            ntohl(tcp_recv->ack_seq) == 201) {

            std::cout << "[+] Received SYN-ACK from " << inet_ntoa(recv_addr.sin_addr) << std::endl;

            // Construct ACK packet
            memset(packet, 0, sizeof(packet));
            ip = (struct iphdr *)packet;
            tcp = (struct tcphdr *)(packet + IP_HDRLEN);

            ip->ihl = 5;
            ip->version = 4;
            ip->tos = 0;
            ip->tot_len = htons(IP_HDRLEN + TCP_HDRLEN);
            ip->id = htons(54322);
            ip->frag_off = 0;
            ip->ttl = 64;
            ip->protocol = IPPROTO_TCP;
            ip->saddr = inet_addr("127.0.0.1");
            ip->daddr = inet_addr(server_ip);
            ip->check = checksum((unsigned short *)ip, IP_HDRLEN);

            tcp->source = htons(CLIENT_PORT);
            tcp->dest = htons(SERVER_PORT);
            tcp->seq = htonl(600);
            tcp->ack_seq = htonl(ntohl(tcp_recv->seq) + 1); // ACK for server’s SYN
            tcp->doff = 5;
            tcp->ack = 1;
            tcp->window = htons(8192);
            tcp->check = 0;

            memcpy(pseudo_packet, &psh, sizeof(psh));
            memcpy(pseudo_packet + sizeof(psh), tcp, TCP_HDRLEN);
            tcp->check = checksum((unsigned short *)pseudo_packet, sizeof(pseudo_packet));

            // Send final ACK
            if (sendto(sock, packet, sizeof(packet), 0, (struct sockaddr *)&dest, sizeof(dest)) < 0) {
                perror("sendto() ACK failed");
                exit(EXIT_FAILURE);
            }

            std::cout << "[+] Sent ACK, handshake complete!" << std::endl;
            break;
        }
    }

    close(sock);
}

int main() {
    perform_tcp_handshake("127.0.0.1", 3);
    return 0;
}
