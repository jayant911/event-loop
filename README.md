# C++ Event Loop

A lightweight, epoll-based event loop implementation in C++ for Linux.

## Features
- Non-blocking I/O using `epoll`
- Simple callback-based interface
- High performance

## Building

```bash
mkdir build
cd build
cmake ..
make
```

## Usage

See `examples/echo_server.cpp` for a complete example.

```cpp
#include "EventLoop.h"

// ... setup socket ...

EventLoop loop;
loop.addFd(serverFd, EPOLLIN, [&]() {
    // Handle new connection
});

loop.run();
```

## License
MIT
