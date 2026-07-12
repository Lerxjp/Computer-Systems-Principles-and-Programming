#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
// #include ".h"

// macros
#define EXIT_USAGE_ERROR 3
#define EXIT_BAD_ARGS 18
#define EXIT_CONNECTION_FAIL 4
#define EXIT_SERVER_PROTOCOL_ERROR 9
#define EXIT_EOF 1
#define GAME_OVER 0
#define HAND_SIZE 27
#define LEAD_RECIEVED_SIZE 1
#define PLAY_RECIEVED_SIZE 2

// Client hand & info tracking
typedef struct {
    char spades[14];
    char clubs[14];
    char diamonds[14];
    char hearts[14];
} Hand;

typedef struct {
    pthread_mutex_t lock;
    int serverFd;
    int waitServer;
    int lead;
    char lastPlayed[3];
    int gameOver;
    int recievedHand;
    Hand hand;
} Clientinfo;

/* connect_to_server_port()
 * ------------------------
 *  Connects the server listening on a given port.
 *  port: Character representing the portnumber the client is trying to
 * connect to.
 *
 * port: port that the client should be listening and connecting to.
 *
 *  Returns: A server file discriptor.
 *  Error: Exit with status 4 if connection fails.
 */
int connect_to_server_port(const char* port)
{
    struct addrinfo* ai = NULL;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    int status;

    if ((status = getaddrinfo("localhost", port, &hints, &ai))) {
        fprintf(stderr, "ratsclient: unable to connect to the server\n");
        fflush(stderr);
        freeaddrinfo(ai);
        exit(EXIT_CONNECTION_FAIL);
    }

    int sockFd = socket(AF_INET, SOCK_STREAM, 0);
    if ((sockFd < 0) || (connect(sockFd, ai->ai_addr, ai->ai_addrlen) < 0)) {
        freeaddrinfo(ai);
        fprintf(stderr, "ratsclient: unable to connect to the server\n");
        fflush(stderr);
        exit(EXIT_CONNECTION_FAIL);
    }

    freeaddrinfo(ai);
    return sockFd;
}

/* validtate_args()
 * ----------------
 * Validates provided commandline arguments.
 * argc: Number of arguments provided on the commandline
 * argv: Array containing arguments provided on the commandline.
 *
 * Returns: N/A
 * Errors: missing mandatory arguments exit with status 3, and empty strings
 * exits with status 18.
 */
void validate_args(int argc, char* argv[])
{
    if (argc != 4) {
        fprintf(stderr, "Usage: ./ratsclient yourname gamename portnumber\n");
        fflush(stderr);
        exit(EXIT_USAGE_ERROR);
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "") == 0) {
            fprintf(stderr, "ratsclient: bad arguments\n");
            fflush(stderr);
            exit(EXIT_BAD_ARGS);
        }
    }
}

/* rank_value()
 * ------------
 *  Converts letter cards into their numeric values for sorting
 *
 *  rank: The letter rank of a card
 *
 *  Returns: the numeric value of the cards rank
 */
static int rank_value(char rank)
{
    if (rank == 'A') {
        return 14;
    } else if (rank == 'K') {
        return 13;
    } else if (rank == 'Q') {
        return 12;
    } else if (rank == 'J') {
        return 11;
    } else if (rank == 'T') {
        return 10;
    } else {
        return rank - '0';
    }
    return 0;
}

/* comp()
 * ------
 *  Helper function that compares the rank of the first card to the rank of the
 *  second card
 *
 *  cardOne: rank of card 1
 *  cardTwo: rank of card 2
 *
 * returns: the comparison of the two cards
 */
static int comp(const void* cardOne, const void* cardTwo)
{
    char rankOne = *(const char*)cardOne;
    char rankTwo = *(const char*)cardTwo;

    return rank_value(rankTwo) - rank_value(rankOne);
}

/* store_hand()
 * ------------
 *  Helper function to store the given cards for a given hand.
 *
 *  hand: hand struct to hold a given hand
 *  handString: string containing the hand data
 *
 *  Returns: N/A
 */
void store_hand(Hand* hand, const char* handString)
{
    memset(hand, 0, sizeof(Hand));

    int spadeIndex = 0, clubIndex = 0, diamondIndex = 0, heartIndex = 0;
    for (int i = 0; i < 26; i += 2) {
        char rank = handString[i];
        char suit = handString[i + 1];
        if (suit == 'S') {
            hand->spades[spadeIndex++] = rank;
        }
        if (suit == 'C') {
            hand->clubs[clubIndex++] = rank;
        }
        if (suit == 'D') {
            hand->diamonds[diamondIndex++] = rank;
        }
        if (suit == 'H') {
            hand->hearts[heartIndex++] = rank;
        }
    }

    qsort(hand->spades, spadeIndex, sizeof(char), comp);
    qsort(hand->clubs, clubIndex, sizeof(char), comp);
    qsort(hand->diamonds, diamondIndex, sizeof(char), comp);
    qsort(hand->hearts, heartIndex, sizeof(char), comp);
}

/* display_hand()
 * --------------
 *  Helper to display the clients hand
 *
 *  hand: hand struct to hold a given hand
 *
 * Returns: N/A
 */
void display_hand(Hand* hand)
{
    fprintf(stdout, "S:");
    int numSpades = strlen(hand->spades);
    for (int i = 0; i < numSpades; i++) {
        fprintf(stdout, " %c", hand->spades[i]);
    }
    fprintf(stdout, "\n");

    fprintf(stdout, "C:");
    int numClubs = strlen(hand->clubs);
    for (int i = 0; i < numClubs; i++) {
        fprintf(stdout, " %c", hand->clubs[i]);
    }
    fprintf(stdout, "\n");

    fprintf(stdout, "D:");
    int numDiamonds = strlen(hand->diamonds);
    for (int i = 0; i < numDiamonds; i++) {
        fprintf(stdout, " %c", hand->diamonds[i]);
    }
    fprintf(stdout, "\n");

    fprintf(stdout, "H:");
    int numHearts = strlen(hand->hearts);
    for (int i = 0; i < numHearts; i++) {
        fprintf(stdout, " %c", hand->hearts[i]);
    }
    fprintf(stdout, "\n");
    fflush(stdout);
}

/* remove_helper()
 * ---------------
 * Looks for the specified card and removes it from the specified suit array
 *
 * suit: array holding cards of a specific suit
 * rank: rank of the card that needs to be removed
 *
 * Returns: N/A
 * ref: Function inspired by code at:
 * https://www.geeksforgeeks.org/c/c-program-to-delete-an-element-in-an-array/
 */
void remove_helper(char* suit, char rank)
{
    int cardIndex = 0;
    int suitSize = strlen(suit);
    for (int i = 0; i < suitSize; i++) {
        if (suit[i] == rank) {
            cardIndex = i;
            break;
        }
    }

    for (int j = cardIndex; j <= suitSize; j++) {
        suit[j] = suit[j + 1];
    }
}

/* remove_card()
 * -------------
 *  Remove the last played card from the clients hand
 *
 *  hand: current hand of the client
 *  lastPlayed: last card played by the client
 *
 *  Returns: N/A
 */
void remove_card(Hand* hand, const char* lastPlayed)
{
    char rank = lastPlayed[0];
    char suit = lastPlayed[1];

    if (suit == 'S') {
        // remove spade of rank
        remove_helper(hand->spades, rank);
    }

    if (suit == 'C') {
        // remove club of rank
        remove_helper(hand->clubs, rank);
    }

    if (suit == 'D') {
        // remove diamond of rank
        remove_helper(hand->diamonds, rank);
    }

    if (suit == 'H') {
        // remove heart of rank
        remove_helper(hand->hearts, rank);
    }
}

/* process_server_response()
 * -------------------------
 *  Helper that evaluate and processes the response aquired from the server
 *
 * info: Struct that stores the clients information.
 * response: The response from the server
 *
 * Returns: N/A
 * Errors: if the hand was recieve already and the server sends another hand or,
 * if the P response does not contain the leading hand, exits with status 9. If
 * server sends O exit with status 0 game over.
 * REF: Function inspired by code at:
 * https://www.geeksforgeeks.org/linux-unix/mutex-lock-for-linux-thread-synchronization
 */
void process_server_response(Clientinfo* info, char* response)
{
    if (response[0] == 'M') {
        fprintf(stdout, "Info: %s\n", &response[1]);
        fflush(stdout);
    } else if (response[0] == 'H') {
        pthread_mutex_lock(&info->lock);
        if (info->recievedHand == 1) {
            fprintf(stderr, "ratsclient: a protocol error occurred\n");
            fflush(stderr);
            exit(EXIT_SERVER_PROTOCOL_ERROR);
        }
        store_hand(&info->hand, &response[1]);
        info->recievedHand = 1;
        display_hand(&info->hand);
        pthread_mutex_unlock(&info->lock);
    } else if (response[0] == 'L') {
        pthread_mutex_lock(&info->lock);
        display_hand(&info->hand);
        fprintf(stdout, "Lead> ");
        fflush(stdout);
        info->waitServer = 1;
        info->lead = 0;
        pthread_mutex_unlock(&info->lock);
    } else if (response[0] == 'P') {
        if (strlen(response) != PLAY_RECIEVED_SIZE) {
            fprintf(stderr, "ratsclient: a protocol error occurred\n");
            fflush(stderr);
            exit(EXIT_SERVER_PROTOCOL_ERROR);
        }
        pthread_mutex_lock(&info->lock);
        display_hand(&info->hand);
        fprintf(stdout, "[%c] play> ", response[1]);
        fflush(stdout);
        info->waitServer = 1;
        info->lead = response[1];
        pthread_mutex_unlock(&info->lock);
    } else if (response[0] == 'A') {
        pthread_mutex_lock(&info->lock);
        remove_card(&info->hand, info->lastPlayed);
        pthread_mutex_unlock(&info->lock);
    } else if (response[0] == 'O') {
        pthread_mutex_lock(&info->lock);
        info->gameOver = 1;
        pthread_mutex_unlock(&info->lock);
        exit(GAME_OVER);
    } else {
        return;
    }
}

/* handle_response()
 * -----------------
 * Handler that reads the stream of data from given from the server to aquire
 * the servers response.
 * fd: The file Discriptor for the server stream
 *
 * Returns: N/A
 * Errors: if process_server_response returns premeturily exit with status 9.
 */
void* handle_response(void* fd)
{
    Clientinfo* info = (Clientinfo*)fd;
    FILE* file = fdopen(info->serverFd, "r");

    char* response;
    while ((response = read_line_stream(file)) != NULL) {
        process_server_response(info, response);
    }
    pthread_mutex_lock(&info->lock);
    info->gameOver = 0;
    pthread_mutex_unlock(&info->lock);

    fprintf(stderr, "ratsclient: a protocol error occurred\n");
    fflush(stderr);
    exit(EXIT_SERVER_PROTOCOL_ERROR);
}

/* check_suit_in_hand()
 * --------------------
 *  Checks if the client hand has any card of specified suit
 *
 *  hand: The clients current hand containing each of the cards they could send
 *  suit: The suit being checked
 *
 *  returns: 1 if client hand has specified suit, 0 if otherwise
 */
char* check_suit_in_hand(Hand* hand, char suit)
{
    // Check if client hand has any card of specified suit
    if (suit == 'S') {
        return hand->spades;
    }
    if (suit == 'C') {
        return hand->clubs;
    }
    if (suit == 'D') {
        return hand->diamonds;
    }
    if (suit == 'H') {
        return hand->hearts;
    }
    return NULL;
}

/* check_card_in_hand()
 * --------------------
 *  Checks if a card chosen by client of specified rank and suit is in the
 *  clients hand
 *
 *  hand: The clients current hand containing each of the cards they could send
 *  card: The card the lient is trying to send
 *
 *  Returns: 1 if the card is in client hand, 0 otherwise
 */
int check_card_in_hand(Hand* hand, const char* card)
{
    // check if card of specific rank and suit is in clients hand
    char rank = card[0];
    char suit = card[1];
    char* foundSuit = NULL;

    if ((foundSuit = check_suit_in_hand(hand, suit)) != NULL) {
        if (strchr(foundSuit, rank) != NULL) {
            return 1;
        }
    }
    return 0;
}

/* validate_card()
 * ---------------
 *  Validates whether the clients chosen card is a valid card to send
 *
 *  hand: The clients current hand containing each of the cards they could send
 *  card: the card the client is trying to send
 *  lead: the current leading suit
 *
 *  Returns: 1 if the sending card is valid, 0 otherwise.
 */
int validate_card(Hand* hand, const char* card, char lead)
{
    if (strlen(card) != 2) {
        return 0;
    }

    if (check_card_in_hand(hand, card) == 0) {
        return 0;
    }

    if (lead == 0) {
        return 1;
    }

    if (card[1] == lead) {
        return 1;
    } else {
        if (strlen(check_suit_in_hand(hand, lead)) > 0) {
            return 0;
        } else {
            return 1;
        }
    }
    return 1;
}

/* handle_client_send()
 * --------------------
 *  Handles the sending of client card information to server after validating
 *  card choice
 *
 *  fd: Client discrtiptor that is sending a card.
 *
 *  Returns: N/A
 *  Errors: If client disconnected with EOF, exit with status 1
 */
void* handle_client_send(void* fd)
{
    Clientinfo* info = (Clientinfo*)fd;
    char* line;
    while ((line = read_line_stream(stdin)) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        pthread_mutex_lock(&info->lock);

        if (info->gameOver) {
            pthread_mutex_unlock(&info->lock);
            free(line);
            break;
        }

        if (!info->waitServer) {
            pthread_mutex_unlock(&info->lock);
            free(line);
            continue;
        }
        pthread_mutex_unlock(&info->lock);
        if (validate_card(&info->hand, line, info->lead) == 0) {
            display_hand(&info->hand);
            if (info->lead == 0) {
                fprintf(stdout, "Lead> ");
            } else {
                fprintf(stdout, "[%c] play> ", info->lead);
            }
            free(line);
            continue;
        } else {
            dprintf(info->serverFd, "%s\n", line);
            pthread_mutex_lock(&info->lock);
            strncpy(info->lastPlayed, line, 2);
            info->lastPlayed[2] = '\0';
            info->waitServer = 0;
            pthread_mutex_unlock(&info->lock);
            free(line);
            continue;
        }
    }
    // handle eof
    if (info->gameOver == 0) {
        fprintf(stderr, "ratsclient: user quit\n");
        fflush(stderr);
        exit(EXIT_EOF);
    }
    return NULL;
}

/* main */
int main(int argc, char* argv[])
{
    validate_args(argc, argv);

    const char* name = argv[1];
    const char* game = argv[2];
    const char* port = argv[3];

    int server = connect_to_server_port(port);

    // send username and game name to server
    dprintf(server, "%s\n", name);
    dprintf(server, "%s\n", game);
    // client running handles
    Clientinfo* info = malloc(sizeof(Clientinfo));
    memset(info, 0, sizeof(Clientinfo));
    info->serverFd = server;
    pthread_mutex_init(&info->lock, NULL);
    pthread_t serverTID, clientTID;
    pthread_create(&serverTID, 0, handle_response, info);
    pthread_create(&clientTID, 0, handle_client_send, info);
    pthread_join(serverTID, NULL);
    pthread_join(clientTID, NULL);

    return 0;
}
