    # Epoll Chat Server

    ## Project Description

    This project is about building a multi-client TCP chat server.

    I chose this project because I wanted to understand TCP connection states more deeply. I've also always been fascinated by state machines. While designing DFA and NFA during my theoretical computer science studies, the idea of a system transitioning from one state to another based on certain conditions seemed particularly interesting. I wanted to explore similar concepts in a practical system.

    ## Why epoll instead of poll or select?

    While implementing an echo server using `poll()`, I learned about some of its performance limitations. The file descriptor array needs to be transferred from user space to kernel space on each call, and the kernel scans the descriptors to identify those that are ready for I/O.

    This introduces an O(n) scanning cost, which becomes increasingly expensive as the number of monitored file descriptors grows.

    Linux `epoll` addresses this differently by maintaining an interest list and a ready list inside the kernel. Instead of scanning all monitored descriptors on every wait operation, `epoll_wait()` returns the descriptors that are ready for I/O.

    I wanted to explore this mechanism in depth and understand how it works internally.

    The initial objective is to build a server capable of handling at least 100 concurrent client connections.
