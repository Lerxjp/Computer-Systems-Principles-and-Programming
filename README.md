# Computer-Systems-Principles-and-Programming
This repository showcases a series of projects developed to master the principles of computer systems, focusing on operating systems (processes, threads, file systems), networking (TCP/IP), and systems programming in C within a UNIX (Linux) environment.

## ⚠️ Important Notice
These projects are hosted purely for **portfolio and professional demonstration purposes**. 
* **For University Students:** These materials are not to be used, copied, or referenced for current university coursework. I encourage all students to adhere to their institution's academic integrity policies.

## Projects completed
### P1-BASEJUMP: A C program that reads arithmetic expressions from standard input or a file, evaluates them, and prints the results in multiple number bases.  
* Systems Programming in C: Developed a program to handle command-line arguments, file input/output, and dynamic memory allocation in a UNIX environment.
* Data Processing: Implemented logic to convert character strings to numbers across bases ranging from 2 to 36 and evaluate complex arithmetic expressions.
* Software Maintainability: Adhered to a strict C programming style guide and utilized the Subversion (SVN) version control system to document progressive development.
* Testing & Debugging: Utilized tools like Valgrind to ensure the program correctly freed all dynamically allocated memory before exiting to prevent memory leaks.

### A3-CSHELL A simplified Unix shell with process management capabilities, communication through pipes, signal handling, and support for executing command pipelines and job files.  
* Process Management: Spawned and managed child processes to execute programs, and implemented non-blocking process reaping to prevent zombie and orphan processes.
* Interprocess Communication (IPC): Created pipelines of multiple processes, connecting the standard output of one stage to the standard input of the next using pipes.
* Signal Handling: Set up custom signal handlers to forward SIGINT to child processes, block SIGCHLD for explicit reaping, and ignore SIGPIPE to maintain shell stability.
* I/O Redirection: Managed file descriptors to support reading standard input from files and redirecting standard output and standard error to files (including overwriting and appending).

### A4-RATS A client-server architecture for a multiplayer team-based card game called "Rats", facilitating online gameplay for multiple concurrent users.  
*Network Programming: Developed a multithreaded server (ratsserver) and a client (ratsclient) that communicate over TCP using a custom text-based communication protocol.  
Multithreading: Engineered the server to handle multiple simultaneous client connections and concurrent games by spawning a new thread for each incoming connection.  
Concurrency Control: Protected shared game state data structures and server statistics from race conditions using mutual exclusion (mutexes or semaphores).  
Advanced Signal Handling: Managed SIGHUP signals to safely output real-time server statistics (such as active connections and games played) without disrupting active threads.  


## Technical Skills Demonstrated
* Languages: C
* Environment & Tools: UNIX (Linux), GCC, Subversion (SVN), Valgrind, GDB.
* Concepts: Creation (fork/exec), Multithreading (pthreads), TCP Sockets, Interprocess Communication (Pipes), File I/O, Signal Handling, and Memory Management.
