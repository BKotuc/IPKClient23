// 1. Project IPK client for the remote calculator server
// Author: Branislav Kotúč (xkotuc02)
// Source for tcp and udp body: Stubs [https://git.fit.vutbr.cz/NESFIT/IPK-Projekty/src/branch/master/Stubs/cpp]


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdbool.h>
#include <signal.h>

#define TCP_BUFSIZE 1024
#define UDP_BUFSIZE 255

int client_socket, bytestx, bytesrx;
bool ctrl_c_trigered = false;
void handle_ctrl_c_TCP(int sig) // running this code on windows will most likely run handler 2x
                                // windows will create another thread to process the interrupt signal
{
    ctrl_c_trigered = true;
    char tmp[TCP_BUFSIZE] = "BYE\n";
    bytestx = send(client_socket, tmp, strlen(tmp), 0);
    if(bytestx < 0)
    {
        fprintf(stderr, "ERROR in send");
        shutdown(client_socket, SHUT_RDWR);
        close(client_socket);
        exit(EXIT_FAILURE);
    }

    bzero(tmp, TCP_BUFSIZE);
    bytesrx = recv(client_socket, tmp, TCP_BUFSIZE, 0);
    if(bytesrx < 0)
    {
        fprintf(stderr, "ERROR in recv");
        shutdown(client_socket, SHUT_RDWR);
        close(client_socket);
        exit(EXIT_FAILURE);
    }
    printf("\n%s", tmp);
    shutdown(client_socket, SHUT_RDWR);
    close(client_socket);
    exit(EXIT_SUCCESS);
}

void handle_ctrl_c_UDP(int sig)
{
    ctrl_c_trigered = true;
    close(client_socket);
    exit(EXIT_SUCCESS);
}

int main(int argc, const char *argv[])
{
    socklen_t serverlen;
    const char *server_hostname;
    struct hostent *server;
    struct sockaddr_in server_address;

    const char *mode = NULL;
    int port_number = 0;
    int opt;

    int h_flag = 0, p_flag = 0, m_flag = 0;
    while((opt = getopt(argc, (char **)argv, "h:p:m:")) != -1)
    {
        switch (opt)
        {
        case 'h':
            server_hostname = optarg;
            h_flag = 1;
            break;
        case 'p':
            port_number = atoi(optarg);
            p_flag = 1;
            break;
        case 'm':
            mode = optarg;
            m_flag = 1;
            break;
        default:
            fprintf(stderr, "Usage: %s -h <host> -p <port> -m <mode>\n", argv[0]);
            exit(EXIT_FAILURE);
        }
    }

    if (h_flag == 0 || p_flag == 0 || m_flag == 0) {
        fprintf(stderr, "Usage: %s -h <host> -p <port> -m <mode>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    if((strcmp(mode, "udp") != 0) && (strcmp(mode, "tcp") != 0))
    {
        fprintf(stderr, "The mode can only be udp or tcp!");
        exit(EXIT_FAILURE);
    }

    // getting the address of the server using DNS
    if((server = gethostbyname(server_hostname)) == NULL)
    {
        fprintf(stderr, "ERROR: no such host as %s\n", server_hostname);
        exit(EXIT_FAILURE);
    }

    // finding the IP address of the server and initializing the server_address structure
    bzero((char *)&server_address, sizeof(server_address));
    server_address.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&server_address.sin_addr.s_addr, server->h_length);
    server_address.sin_port = htons(port_number);

    if((strcmp(mode, "tcp")) == 0)
    {
        //handler for the ctrl+c interruption
        signal(SIGINT, handle_ctrl_c_TCP);
        char buf[TCP_BUFSIZE];
        // creating the socket
        if((client_socket = socket(AF_INET, SOCK_STREAM, 0)) <= 0)
        {
            fprintf(stderr,"ERROR: socket");
            exit(EXIT_FAILURE);
        }

        if(connect(client_socket, (const struct sockaddr *)&server_address, sizeof(server_address)) != 0)
        {
            fprintf(stderr, "ERROR: connect");
            shutdown(client_socket, SHUT_RDWR);
            close(client_socket);
            exit(EXIT_FAILURE);
        }

        while(1) 
        {
            bzero(buf, TCP_BUFSIZE);
            if(fgets(buf, TCP_BUFSIZE, stdin) == NULL)
            {
                if(feof(stdin)) // if EOF send BYE, receive BYE, shutdown socket, close socket
                {
                    bzero(buf, TCP_BUFSIZE);
                    strcpy(buf,"BYE\n");
                    bytestx = send(client_socket, buf, strlen(buf), 0);
                    if(bytestx < 0)
                    {
                        fprintf(stderr, "ERROR in send");
                        shutdown(client_socket, SHUT_RDWR);
                        close(client_socket);
                        exit(EXIT_FAILURE);
                    }
                    bzero(buf, TCP_BUFSIZE);
                    bytesrx = recv(client_socket, buf, TCP_BUFSIZE, 0);
                    if(bytesrx < 0)
                    {
                        fprintf(stderr, "ERROR in recv");
                        shutdown(client_socket, SHUT_RDWR);
                        close(client_socket);
                        exit(EXIT_FAILURE);
                    }
                    printf("%s", buf);            
                    break;
                }
                else
                {
                    fprintf(stderr, "ERROR: fgets failed to read a message\n");
                    shutdown(client_socket, SHUT_RDWR);
                    close(client_socket);
                    exit(EXIT_FAILURE);
                }
            }

            // sending the message to the server
            bytestx = send(client_socket, buf, strlen(buf), 0);
            if(bytestx < 0)
            {
                fprintf(stderr, "ERROR in send");
                shutdown(client_socket, SHUT_RDWR);
                close(client_socket);
                exit(EXIT_FAILURE);
            }

            // receiving the message from the server
            bzero(buf, TCP_BUFSIZE);
            bytesrx = recv(client_socket, buf, TCP_BUFSIZE, 0);
            if(bytesrx < 0)
            {
                fprintf(stderr, "ERROR in recv");
                shutdown(client_socket, SHUT_RDWR);
                close(client_socket);
                exit(EXIT_FAILURE);
            }

            printf("%s", buf);
            if(strcmp(buf, "BYE\n") == 0)
            {
                break;
            }
        }

        shutdown(client_socket, SHUT_RDWR);
        close(client_socket);
    }
    else // UDP
    {
        //handler for the ctrl+c interruption
        signal(SIGINT, handle_ctrl_c_UDP);
        char buf[UDP_BUFSIZE];

        // creating the socket
        if((client_socket = socket(AF_INET, SOCK_DGRAM, 0)) <= 0)
        {
            fprintf(stderr,"ERROR: socket");
            exit(EXIT_FAILURE);
        }

        while(!ctrl_c_trigered)
        {
            bzero(buf, UDP_BUFSIZE);
            if(fgets(buf, UDP_BUFSIZE, stdin) == NULL)
            {
                if(feof(stdin))
                {
                    break;
                }
                else
                {
                    fprintf(stderr, "ERROR: fgets failed to read a message\n");
                    close(client_socket);
                    exit(EXIT_FAILURE);
                }
            }
            // ignoring the \n read at the end from enter in the terminal because we rewrite it anyway
            int buflen = strlen(buf) - 1;
            char opcodeSent = (char)0x00;
            char payloadlen = (char)buflen;

            // rewriting the new line character at the end of the string with a null terminator
            buf[buflen] = '\0';
            // shifting payload 2 chars to the right to insert opcode and payload length
            for(int i = buflen; i >= 0; i--)
            {
                buf[i + 2] = buf[i];
            }

            // inserting opcode and the payload length before the payload
            buf[0] = opcodeSent;
            buf[1] = payloadlen;

            // sending the message to the server
            serverlen = sizeof(server_address);
            bytestx = sendto(client_socket, buf, buflen + 2, 0, (struct sockaddr *)&server_address, serverlen);
            if(bytestx < 0)
            {
                fprintf(stderr, "ERROR in sendto");
                close(client_socket);
                exit(EXIT_FAILURE);
            }

            // receiving the message from the server
            bzero(buf, UDP_BUFSIZE);
            bytesrx = recvfrom(client_socket, buf, UDP_BUFSIZE, 0, (struct sockaddr *)&server_address, &serverlen);
            if(bytesrx < 0)
            {
                fprintf(stderr, "ERROR in recvfrom");
                close(client_socket);
                exit(EXIT_FAILURE);
            }

            int receivedPayloadlen = buf[2];
            int status = buf[1];
            if(status == 0)
            {
                printf("OK:");
                // print each character in the payload
                for(int i = 0; i < receivedPayloadlen; i++)
                {
                    printf("%c", buf[3 + i]);
                }
                printf("\n");
            }
            else if(status == 1)
            {
                printf("ERR:");
                for(int i = 0; i < receivedPayloadlen; i++)
                {
                    printf("%c", buf[3 + i]);
                }
                printf("\n");
            }
        }
        close(client_socket);
    }

    return 0;
}