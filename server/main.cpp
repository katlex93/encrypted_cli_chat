/***
 * Server app
 */
#include <stdio.h>
#include <cstdlib>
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
#include <sys/wait.h>


#define PORT "3490" //the port used by users to connect
#define BACKLOG 10  // pending connections queue to hold

void sigchld_handler(int s) {
    (void) s; //unused parameter, required by function
    //save errno as waitpid might overwrite it
    const int saved_errno = errno;
    while (waitpid(-1, nullptr, WNOHANG) >0) {}; // remove finished child processes without blocking
    errno = saved_errno;
}

//get sock address type: IPv4 or IPv6;
void *get_in_addr(struct sockaddr *sa) {
    if (sa-> sa_family == AF_INET) {
        return &(reinterpret_cast<struct sockaddr_in *>(sa)->sin_addr); //sock address for IPv4
    }
    return &(reinterpret_cast<struct sockaddr_in6 *>(sa)->sin6_addr); //sock address for IPv6
}

int main() {
    int sock_fd; //server listening sock file descriptor
    int new_fd; //new connection's descriptor
    struct addrinfo hints{}, *servinfo, *p; //servinfo: point to list returned getaddinfo
    struct sockaddr_storage their_addr{}; //connector's address info

    socklen_t sin_size; //sock internet address size
    struct sigaction sa{};
    int yes=1;
    char s[INET6_ADDRSTRLEN];

    hints.ai_family = AF_INET; //IPv4 or 6
    hints.ai_socktype = SOCK_STREAM; //TCP
    hints.ai_flags = AI_PASSIVE; //use current IP


    int rv = getaddrinfo(nullptr, PORT, &hints, &servinfo);
    //getaddrinfo returns non zero if error happens
    if (rv != 0) {
        std::cerr << "getaddrinfo: " << gai_strerror(rv); //description of error
        return 1;
    }

    //connect socket to the first possible port
    for (p = servinfo; p != nullptr; p = p ->ai_next) {
        sock_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol); //descriptor to newly created socket
        if (sock_fd == -1) {
            std::cerr<<"Server::socket error" << std::strerror(errno) << "\n";
            continue;;
        }
        //set socket properties
       if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int))== -1) {
           std::cerr<<"Server::setsockopt error" << std::strerror(errno) << "\n";
           return 1; //fatal error exit the program
       }
        //connect socket to port
        if (bind(sock_fd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sock_fd);
            std::cerr<<"Server::bind error" << std::strerror(errno) << "\n";
            continue;
        }
        break;
    }

    freeaddrinfo(servinfo);


    if (p == nullptr) {     //dangling pointer
        std::cerr<<"Server: Failed to bind"<< "\n";
        return 1;
    }
    if (listen(sock_fd, BACKLOG == -1)) {
        std::cerr<<"Server::listen error" << std::strerror(errno) << "\n";
        return 1;
    }

    sa.sa_handler = sigchld_handler; //clean up finished child processes
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sa, nullptr) == -1) {
        std::cerr<<"Sigactioin error\n";
        return 1;
    }

    std::cout << "Server waiting for connections..." << std::endl;

    while (true) {
        sin_size= sizeof their_addr;
        new_fd = accept(sock_fd, reinterpret_cast<struct sockaddr *>(&their_addr), &sin_size);
        if (new_fd == -1) {
            std::cerr<<"Accept error\n";
            continue;
        }

        inet_ntop(their_addr.ss_family,
                    get_in_addr((struct sockaddr *)&their_addr),
                    s, sizeof s);

        std::cout << "Server got connection from" << s << std::endl;

        if (!fork()) {
            close(sock_fd);
            if (send(new_fd, "Hello world", 13, 0) == -1) {
                std::cerr<<"send error\n";
            }
            close(new_fd);
            return 0;

        }
        close(new_fd);

    }




    return 0;
}

//todo
////create some sort of visual chart to remember all process of creating of server