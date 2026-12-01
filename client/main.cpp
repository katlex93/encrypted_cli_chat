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
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <poll.h>
#include <array>
#include <sys/types.h>
#include <fstream>
#include <string>


#define PORT "3490" //the port used by users to connect
#define MAXDATASIZE 100 //bytes buffer
void *get_in_addr(struct sockaddr *sa) {
    if (sa-> sa_family == AF_INET) {
        return &(reinterpret_cast<struct sockaddr_in *>(sa)-> sin_addr);
    }
    return &(reinterpret_cast<struct sockaddr_in6*>(sa)-> sin6_addr);
}

int sendall(int s, char *buf, int *len)
{
    int total = 0;        // how many bytes we've sent
    int bytesleft = *len; // how many we have left to send
    int n{0};

    while(total < *len) {
        n = static_cast<int>(send(s, buf+total, bytesleft, 0));
        if (n <= 0) { break; }
        total += n;
        bytesleft -= n;
    }
    int status = (total == *len ) ? 0 : -1;
    *len = total; // return number actually sent here

    return status; // return -1 on failure, 0 on success
}

int main(int argc, const char * argv[] ) {

    //READ client
    // Create a text string, which is used to output the text file
    std::string privateKey;

    // Read from the text file
    std::ifstream keyFile(argv[2]);

    // Use a while loop together with the getline() function to read the file line by line
    while (std::getline (keyFile, privateKey)) {
        // Output the text from the file
        std::cout << privateKey;
    }

    // Close the file
    keyFile.close();


    std::cout << privateKey << "\n";
    int sock_fd = -1;
    int numbytes;
    char buf[MAXDATASIZE];
    struct addrinfo hints{}, *servinfo, *p; //servinfo: point to list returned getaddinfo


    char s[INET6_ADDRSTRLEN]; //store address

    if (argc != 3) {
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

    //POLL
    std::array<pollfd, 2> pfds{}; // Monitor user input and server socket
    pfds[0].fd = STDIN_FILENO;
    pfds[0].events = POLLIN;

    pfds[1].fd = sock_fd ;
    pfds[1].events = POLLIN;

    while (true) {
        int poll_count = poll(pfds.data(), pfds.size(), -1);

        if (poll_count == -1) {
            perror("poll");
            break;
        }

        //use bitwise as revents can contain multiple events
        if (pfds[0].revents & POLLIN) {
            ssize_t nbytes = read(STDIN_FILENO, buf, sizeof buf);

            if (nbytes <= 0) {
                break;
            }
            int len = static_cast<int>(nbytes);
            int sendStatus = sendall(sock_fd, buf, &len);
            if (sendStatus == -1) {
                perror("send");
                break;
            }
        }
        if (pfds[1].revents & POLLIN) {
            //receive incoming data from the server,
    

            int nbytes = recv(pfds[1].fd, buf, sizeof buf-1, 0);
            //display it in the terminal,

            //handle the situation where the server disconnects.
            if (nbytes <= 0) { // Got error or connection closed by client
                if (nbytes == 0) {
                    // Connection closed
                    printf("Lost connecion");
                } else {
                    perror("Lost connecion");
                }
                break;
        }else {
            buf[nbytes] = '\0';
            std::cout << buf;
        }

        }


    }


        // numbytes = recv(sock_fd, buf, MAXDATASIZE-1, 0);
        // if (numbytes == -1) {
        //     std::cerr << "Client:failed to connect\n" << strerror(errno);
        //     return 1;
        // }
        // buf[numbytes] = '\0'; //string terminator
        // std::cout << "Client received: " << buf <<"\n";


    close(sock_fd);
    return 0;


}
