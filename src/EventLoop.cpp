#include "EventLoop.h"
#include <unistd.h>
#include <stdexcept>
#include <iostream>
#include <cstring>

static const int kMaxEvents = 64;

EventLoop::EventLoop() : running_(false), activeEvents_(kMaxEvents) {
    epollFd_ = epoll_create1(0);
    if (epollFd_ < 0) {
        throw std::runtime_error("Failed to create epoll fd");
    }
}

EventLoop::~EventLoop() {
    if (epollFd_ >= 0) {
        close(epollFd_);
    }
}

void EventLoop::addFd(int fd, uint32_t events, EventCallback cb) {
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.fd = fd;

    if (epoll_ctl(epollFd_, EPOLL_CTL_ADD, fd, &ev) < 0) {
        // Typically throws or logs error
        std::cerr << "Failed to add fd to epoll: " << strerror(errno) << std::endl;
        return;
    }

    callbacks_[fd] = std::move(cb);
}

void EventLoop::removeFd(int fd) {
    if (epoll_ctl(epollFd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
        std::cerr << "Failed to remove fd from epoll: " << strerror(errno) << std::endl;
    }
    callbacks_.erase(fd);
}

void EventLoop::run() {
    running_ = true;
    while (running_) {
        int nEvents = epoll_wait(epollFd_, activeEvents_.data(), static_cast<int>(activeEvents_.size()), -1);
        if (nEvents < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "epoll_wait error: " << strerror(errno) << std::endl;
            break;
        }

        for (int i = 0; i < nEvents; ++i) {
            int fd = activeEvents_[i].data.fd;
            auto it = callbacks_.find(fd);
            if (it != callbacks_.end()) {
                // Call the callback with the events
                it->second(activeEvents_[i].events);
            }
        }
    }
}

void EventLoop::stop() {
    running_ = false;
}
