#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

// macros
#define EXIT_USAGE_ERROR 19
#define EXIT_PORT_ERROR 11

/* validate_args()
 * ---------------
 *  Validates the commandline arguments
 *
 *  argc: The count of the commandline arguments
 *  argv[]: list of the command line arguments including the program name
 *
 *  Returns: N/A
 *  Errors: Exits with status 19 if the commandline is not valid
 */
void validate_args(int argc, char* argv[])
{
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: /ratsserver clientlimit message [port]\n");
        fflush(stderr);
        exit(EXIT_USAGE_ERROR);
    }
    if (strcmp(argv[1], "") == 0 || strcmp(argv[2], "") == 0) {
        fprintf(stderr, "Usage: /ratsserver clientlimit message [port]\n");
        fflush(stderr);
        exit(EXIT_USAGE_ERROR);
    }
}

/* setup_listeners()
 * -----------------
 *  Listens to a given port and returns the listening port
 *
 *  listenPort: port that the server should try to listen to.
 *  errorPort: Port that teh server sends the error on failure
 *
 *  Returns: The listening socket
 *  Errors: Exits with status 11 when unable to listen to port
 */
int setup_listeners(char* listenPort, char* errorPort)
{
    struct addrinfo* ai = 0;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // listen on all IP addresses
    int err;
    if ((err = getaddrinfo(NULL, listenPort, &hints, &ai))) {
        fprintf(stderr, "ratsserver: unable to listen on given port \"%s\"\n",
                errorPort);
        fflush(stderr);
        exit(EXIT_PORT_ERROR);
    }
    int listenFd = socket(AF_INET, SOCK_STREAM, 0); // 0=default protocol (TCP)
    if (listenFd < 0) {
        freeaddrinfo(ai);
        fprintf(stderr, "ratsserver: unable to listen on given port \"%s\"\n",
                errorPort);
        fflush(stderr);
        exit(EXIT_PORT_ERROR);
    }
    int optVal = 1;
    if (setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &optVal, sizeof(int))
            < 0) {
        freeaddrinfo(ai);
        fprintf(stderr, "ratsserver: unable to listen on given port \"%s\"\n",
                errorPort);
        fflush(stderr);
        exit(EXIT_PORT_ERROR);
    }
    if (bind(listenFd, ai->ai_addr, sizeof(struct sockaddr)) < 0) {
        freeaddrinfo(ai);
        fprintf(stderr, "ratsserver: unable to listen on given port \"%s\"\n",
                errorPort);
        fflush(stderr);
        exit(EXIT_PORT_ERROR);
    }
    if (listen(listenFd, 10) < 0) {
        freeaddrinfo(ai);
        fprintf(stderr, "ratsserver: unable to listen on given port \"%s\"\n",
                errorPort);
        fflush(stderr);
        close(listenFd);
        exit(EXIT_PORT_ERROR);
    }
    return listenFd;
}

/* main */
int main(int argc, char* argv[])
{
    validate_args(argc, argv);
    char* message = argv[2];
    // validate client limit
    char* endptr;
    long clientLimit = strtol(argv[1], &endptr, 10);
    if (*endptr != '\0') {
        fprintf(stderr, "Usage: /ratsserver clientlimit message [port]\n");
        fflush(stderr);
        exit(EXIT_USAGE_ERROR);
    }
    char* listenPort = "0";
    char* errorPort = "0";
    if (argc == 4) {
        listenPort = argv[3];
        errorPort = argv[3];
    }

    int listenFd = setup_listeners(listenPort, errorPort);
    fprintf(stdout, "Server listening. Client limit=%ld, Message=%s\n",
            clientLimit, message);
    close(listenFd);
    return 0;
}
