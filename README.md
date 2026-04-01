# IPK 1. Project code documentation
## Author: Branislav Kotúč (xkotuc02)

## Contents
1. [Theory](#theory)
2. [About the program](#about-the-program)
3. [Libraries used](#libraries-used)
4. [Functions](#functions)
5. [Macros](#macros)
6. [Global variables](#global-variables)
7. [Interesting main code sections](#interesting-main-code-sections)
8. [Usage](#usage)
9. [Tests](#tests)
10. [References](#references)
## Theory
### TCP
Transmission control protocol (TCP) is one of the main protocols in TCP/IP (transmission control protocol/Internet protocol), the suite of communications protocols that is used to connect hosts on the Internet and on most other computer networks as well.

A protocol is a mutually agreed-upon format for doing something. With regard to computers, it is most commonly used to refer to a set of rules (i.e., a standard) that enables computers to connect and transmit data to one another. This is also referred to as a communications protocol.

TCP is a connection-oriented protocol, which means that it establishes and maintains a virtual connection between hosts until such time as the message or messages to be exchanged by the application programs running on them have been exchanged. It divides any message to be transmitted into packets, numbers them, and then forwards them individually to the IP program layer. Although each packet has the same destination IP address, it may get routed differently through the network.

TCP uses error correction and data stream control techniques to ensure that packets to arrive at their intended destinations uncorrupted and in the correct sequence, thereby making the point-to-point connection virtually error-free. Packets are the most fundamental unit of data transmission on TCP/IP networks.

TCP operates at the transport layer, i.e., the middle layer in the OSI (open systems interconnection) seven layer model. This layer is responsible for maintaining reliable end-to-end communications across the network. IP, in contrast, is a network layer protocol, which is the layer just below the transport layer. Also operating at the transport layer are UDP (user datagram protocol), RTP (real-time transport protocol) and SCTP (stream control transmission protocol).

TCP is used by most of application protocols that require reliable transmission of all data, such as HTTP (hypertext transfer protocol), FTP (file transfer protocol), SMTP (simple mail transfer protocol) and IMAP (Internet message access protocol). 
### UDP
In computer networking, the User Datagram Protocol (UDP) is one of the core communication protocols of the Internet protocol suite used to send messages (transported as datagrams in packets) to other hosts on an Internet Protocol (IP) network. Within an IP network, UDP does not require prior communication to set up communication channels or data paths.

UDP uses a simple connectionless communication model with a minimum of protocol mechanisms. UDP provides checksums for data integrity, and port numbers for addressing different functions at the source and destination of the datagram. It has no handshaking dialogues, and thus exposes the user's program to any unreliability of the underlying network; there is no guarantee of delivery, ordering, or duplicate protection. If error-correction facilities are needed at the network interface level, an application may instead use Transmission Control Protocol (TCP) or Stream Control Transmission Protocol (SCTP) which are designed for this purpose.

UDP is suitable for purposes where error checking and correction are either not necessary or are performed in the application; UDP avoids the overhead of such processing in the protocol stack. Time-sensitive applications often use UDP because dropping packets is preferable to waiting for packets delayed due to retransmission, which may not be an option in a real-time system.


## About the program
This code is a client program that connects to a remote calculator server using either TCP or UDP protocols. The program takes three arguments: server hostname, port number, and mode (either "tcp" or "udp"). It reads input from the user, sends it to the server, and receives a response.

## Libraries used
```c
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
```
## Functions
- `void handle_ctrl_c_TCP(int sig)`

    This function handles the CTRL+C interrupt signal when using the TCP protocol. It sets the ctrl_c_trigered flag to true, sends a "BYE" message to the server, receives a response, and then closes the socket and exits the program.

- `void handle_ctrl_c_UDP(int sig)`

    This function handles the CTRL+C interrupt signal when using the UDP protocol. It sets the ctrl_c_trigered flag to true, closes the socket, and exits the program.

- `int main(int argc, const char *argv[])`

    The main function is the entry point of the program. It parses the command-line arguments and checks that they are valid. Then, it initializes the client socket and connects to the server. It then enters a loop where it reads input from the user, sends it to the server, and receives a response. If the user enters a manual intrrupt CTRL+C an appropriate handler function is called depending on the protocol being used. The while loop in both protocols is also terminated upon reading EOF. TCP while loop is also terminated after receiving a response 'BYE' to our sent message 'BYE'.

## Macros
- `TCP_BUFSIZE`: The maximum buffer size for TCP messages.
- `UDP_BUFSIZE`: The maximum buffer size for UDP messages.

## Global variables
- `int client_socket, bytestx, bytesrx;`

    An integer variable that stores the client's socket number, the number of bytes sent, and the number of bytes received.
## Interesting main code sections
This part of the code gets the corresponding IP address of the server hostname and stores it in the variable `server`. If the conversion of the hostname to the IP address is unsuccessful the program exits with a failure.
```c
if((server = gethostbyname(server_hostname)) == NULL)
{
    fprintf(stderr, "ERROR: no such host as %s\n", server_hostname);
    exit(EXIT_FAILURE);
}
```
Here the program initializes the structure `server_address` with the correct size and fills it with "zero" bytes `\0`. Then it initializes the sin_family of `server_address` to `AF_INET` (IPv4) and lastly initializes the `sin_port` to the server's port number.
```c
bzero((char *)&server_address, sizeof(server_address));
server_address.sin_family = AF_INET;
bcopy((char *)server->h_addr, (char *)&server_address.sin_addr.s_addr, server->h_length);
server_address.sin_port = htons(port_number);
```
### TCP protocol
The signal handler is initialized to handle the CTRL+C interruption.
```c
signal(SIGINT, handle_ctrl_c_TCP);
```
The global variable `client_socket` is initialized by calling `socket()` and a socket is opened with the appropriate type `SOCK_STREAM` used for the TCP protocol. If the opening of the socket fails the program exits with a failure.
```c
if((client_socket = socket(AF_INET, SOCK_STREAM, 0)) <= 0)
{
    fprintf(stderr,"ERROR: socket");
    exit(EXIT_FAILURE);
}
```
The socket is connected to the server using `connect()` and the structure `server_address` which holds the IP address and port number of the server. If the connection fails, the program exits with a failure.
```c
if(connect(client_socket, (const struct sockaddr *)&server_address, sizeof(server_address)) != 0)
{
    fprintf(stderr, "ERROR: connect");
    shutdown(client_socket, SHUT_RDWR);
    close(client_socket);
    exit(EXIT_FAILURE);
}
```
This code is responsible for sending the message stored in the buffer `buf` to the server through the created socket connection. The function `send()` returns the number of bytes sent, this information is then used in an if statement to check if the sending of the message was successful. If the sending of the message was unsuccessful the program shuts down the `client_socket` for further transmission and reception with `shutdown()` and closes the socket using `close()`.
```c
bytestx = send(client_socket, buf, strlen(buf), 0);
if(bytestx < 0)
{
    fprintf(stderr, "ERROR in send");
    shutdown(client_socket, SHUT_RDWR);
    close(client_socket);
    exit(EXIT_FAILURE);
}
```

The response from the server is received and printed with this code. If the reception of the message is unsuccessful the program shuts down the socket for transmission and reception, closes the socket and exits the a failure. If the received message from the server is `BYE` the infinite while loop which is reading and sending the messages is broken and the socket is shut down for further transmission and reception and closed.
```c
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
```
### UDP protocol
The socket is created in the same way as in the TCP protocol with one exception being the type: `SOCK_DGRAM` which indicates the UDP protocol is being used.
```c
if((client_socket = socket(AF_INET, SOCK_DGRAM, 0)) <= 0)
{
    fprintf(stderr,"ERROR: socket");
    exit(EXIT_FAILURE);
}
```
After reading a message the same way as the TCP protocol, the message must be in a format specified by the assignment.
```
0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 +---------------+---------------+-------------------------------+
 |     Opcode    |Payload Length |          Payload Data         |
 |      (8)      |      (8)      |                               |
 +---------------+---------------+ - - - - - - - - - - - - - - - +
 :                     Payload Data continued ...                :
 + - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - +
 |                     Payload Data continued ...                |
 +---------------------------------------------------------------+
 ```
To acomplish this I am shifting the whole message by 2 spaces and inserting the `opcode` and `payload length` before the actual data with this code.
```c
int buflen = strlen(buf) - 1;
char opcodeSent = (char)0x00;
char payloadlen = (char)buflen;

buf[buflen] = '\0';
for(int i = buflen; i >= 0; i--)
{
    buf[i + 2] = buf[i];
}

buf[0] = opcodeSent;
buf[1] = payloadlen;
```
The reading of the response from the server is the same as in the TCP protocol, but the printing of the message is done a little differently because of the encoding of the incoming message.
```
0                   1                   2                   3
  0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 +---------------+---------------+---------------+---------------+
 |     Opcode    |  Status Code  |Payload Length | Payload Data  |
 |      (8)      |      (8)      |      (8)      |               |
 +---------------+---------------+---------------+ - - - - - - - +
 :                     Payload Data continued ...                :
 + - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - +
 |                     Payload Data continued ...                |
 +---------------------------------------------------------------+
```
To print out the message I am using an if statement to determine the `status code` (0 for OK, 1 for ERROR), and a for loop to print out each character of the payload.
```c
if(status == 0)
{
    printf("OK:");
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
```

The infinite loop of sending and receiving messages is broken by the user using the manual interrupt `CTRL+C`, `CTRL+D` or an `EOF`. In which case the socket is closed, but not shutdown, using `close()`.

## Usage
The program takes three command line arguments:

    -h <host>: the hostname or IP address of the server
    -p <port>: the port number on which the server is listening
    -m <mode>: the mode of operation, which can be either "tcp" or "udp"

Once the program is running, the user can enter arithmetic expressions to be evaluated by the server. Expressions must be entered on separate lines, and can consist of numbers, operators (+, -, *, /), and parentheses. The server will evaluate the expression and send back the result.
## Tests
### Program argument tests
- Good arguments

    Input:
    ```
    ./ipkcpc -h localhost -p 2023 -m tcp
    ```
    Output:
    ```
    Host: localhost
    Port: 2023
    Mode: tcp
    INFO: Server socket: 127.0.0.1:2023 
    ```
- Bad arguments - missing host

    Input:
    ```
    ./ipkcpc -h -p 2023 -m tcp
    ```
    Output:
    ```
    Usage: ./ipkcpc -h <host> -p <port> -m <mode>
    ```
- Bad arguments - any one of parameters -h -p or -m

    Input:
    ```
    ./ipkcpc -h localhost -p 2023
    ```
    Output:
    ```
    Usage: ./ipkcpc -h <host> -p <port> -m <mode>
    ```
### TCP protocol tests
- Good input

    Input:
    ```
    HELLO
    SOLVE (+ 1 2)
    BYE
    ```
    Output:
    ```
    HELLO
    RESULT 3
    BYE

    ```
- Multiple commands

    Input:
    ```
    HELLO
    SOLVE (+ 1 2)
    SOLVE (* 20 30)
    SOLVE (/ 10 5 2 2)
    BYE
    ```
    Output:
    ```
    HELLO
    RESULT 3
    RESULT 600
    RESULT 1/2
    BYE

    ```
- Only HELLO and BYE

    Input:
    ```
    HELLO
    BYE
    ```
    Output:
    ```
    HELLO
    BYE
    
    ```
- Bad input after hello

    Input:
    ```
    HELLO
    chello
    ```
    Output:
    ```
    HELLO
    BYE
    
    ```
- No HELLO on start and bad input

    Input:
    ```
    chello
    ```
    Output:
    ```
    BYE
    
    ```
- No input only enter, newline

    Input:
    ```

    ```
    Output:
    ```
    BYE
    
    ```
- CTRL+C interrupt

    Input:
    ```
    HELLO
    ^C
    ```
    Output:
    ```
    HELLO
    BYE
    
    ```
- CTRL+D interrupt

    Input:
    ```
    HELLO
    ^D
    ```
    Output:
    ```
    HELLO
    BYE
    
    ```
### UDP protocol tests
- Good input

    Input:
    ```
    (+ 1 2)
    ```
    Output:
    ```
    OK:3

    ```
- Multiple inputs

    Input:
    ```
    (+ 1 2)
    (* 12 23)
    (/ 60 10 3 2)
    ```
    Output:
    ```
    OK:3
    OK:276
    OK:1

    ```
- Invalid input

    Input:
    ```
    (+ 1 2)
    (a b)
    (* 34 3)
    ```
    Output:
    ```
    OK:3
    ERR:Could not parse the message
    OK:102

    ```
- Empty input only new line

    Input:
    ```

    ```
    Output:
    ```
    ERR:Could not parse the message

    ```
- CTRL+C interrupt

    Input:
    ```
    (+ 1 2)
    ^C
    ```
    Output:
    ```
    OK:3
    
    ```
- CTRL+D interrupt

    Input:
    ```
    (+ 1 2)
    ^D
    ```
    Output:
    ```
    OK:3
    
    ```

## References
The Linux Information Project. *TCP Definition* [online]. Created 19.10.2005. Accessible from: http://www.linfo.org/tcp.html

Wikipedia. *User Datagram Protocol* [online]. Last revision 16.03.2023. Accessible from: https://en.wikipedia.org/wiki/User_Datagram_Protocol

Vladimir Vesely. NESFIT [online]. Created 30.01.2023. Accessible from: https://git.fit.vutbr.cz/NESFIT/IPK-Projekty/src/branch/master/Stubs/cpp