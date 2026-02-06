#include "EventLoop.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <vector>
#include <cstring>
#include <arpa/inet.h>

void setNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        perror("socket");
        return 1;
    }

    setNonBlocking(serverFd);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(serverFd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return 1;
    }

    if (listen(serverFd, 128) < 0) {
        perror("listen");
        return 1;
    }

    std::cout << "Server listening on port 8080..." << std::endl;

    EventLoop loop;

    // Capture loop by reference to register new clients
    loop.addFd(serverFd, EPOLLIN, [&loop, serverFd](uint32_t events) {
        if (events & EPOLLIN) {
            struct sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            int clientFd = accept(serverFd, (struct sockaddr*)&clientAddr, &clientLen);
            if (clientFd >= 0) {
                std::cout << "New connection from " << inet_ntoa(clientAddr.sin_addr) << ":" << ntohs(clientAddr.sin_port) << std::endl;
                setNonBlocking(clientFd);

                // Register client handler
                loop.addFd(clientFd, EPOLLIN | EPOLLET, [&loop, clientFd](uint32_t clientEvents) {
                    if (clientEvents & EPOLLIN) {
                        char buf[1024];
                        ssize_t n = read(clientFd, buf, sizeof(buf));
                        if (n > 0) {
                            write(clientFd, buf, n); // Simple echo
                        } else if (n == 0) {
                            std::cout << "Client disconnected: " << clientFd << std::endl;
                            loop.removeFd(clientFd);
                            close(clientFd);
                        } else {
                            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                                perror("read");
                                loop.removeFd(clientFd);
                                close(clientFd);
                            }
                        }
                    }
                });
            }
        }
    });

    loop.run();

    return 0;
}
