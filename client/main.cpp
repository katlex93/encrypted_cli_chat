//
//  main.cpp
//  encrypted_cli_chat
//
//  Created by Katlex on 26.07.26.
//

#include  <unistd.h>
#include <cerrno>
#include <iostream>
#include <cstring>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <csignal>
#include <arpa/inet.h>

#define PORT "3490" //the port used by users to connect
#define MAXDATASIZE 100 //bytes buffer
void *get_in_addr(struct sockaddr *sa) {
    if (sa-> sa_family == AF_INET) {
        return &(reinterpret_cast<struct sockaddr_in *>(sa)-> sin_addr);
    }
    return &(reinterpret_cast<struct sockaddr_in6*>(sa)-> sin6_addr);
}

int main(int argc, const char * argv[]) {
    int sock_fd, numbytes;
    char buf[MAXDATASIZE];
    struct addrinfo hints{}, *servinfo, *p; //servinfo: point to list returned getaddinfo


    char s[INET6_ADDRSTRLEN]; //store address

    if (argc != 2) {
        std::cerr << "Client hostname must be provided";
        return 1;
    }

    hints.ai_family = AF_UNSPEC; //IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; //TCP

    int rv = getaddrinfo(argv[1], PORT, &hints, &servinfo);

    if (rv != 0) {
        std::cerr << "Client:getaddrinfo: " << gai_strerror(rv) << "\n";
        return 1;
    }

    //Connect to the first available socket
    for (p = servinfo; p != nullptr; p = p->ai_next) {
        //Socket
        sock_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock_fd == -1) {
            std::cerr << "Client:socket\n";
            continue;
        }


        //Connect
        if ( connect(sock_fd, p->ai_addr,p->ai_addrlen) == -1) {
            std::cerr << "Client:connect\n" << strerror(errno);
            close(sock_fd);
            continue;
        }
        std::cout << "Connection success\n";
        break;
    }
    if (p == nullptr) {
        std::cerr << "Client:failed to connect\n" << strerror(errno);
        return 1;
    }
    //convert to human readable address
    inet_ntop(p->ai_family, get_in_addr((struct sockaddr *)p->ai_addr),s, sizeof s);
    std::cout << "Client connected to server: " << s <<"\n";

    freeaddrinfo(servinfo);

        numbytes = recv(sock_fd, buf, MAXDATASIZE-1, 0);
        if (numbytes == -1) {
            std::cerr << "Client:failed to connect\n" << strerror(errno);
            return 1;
        }
        buf[numbytes] = '\0'; //string terminator
        std::cout << "Client received: " << buf <<"\n";


    close(sock_fd);
    return 0;


}
