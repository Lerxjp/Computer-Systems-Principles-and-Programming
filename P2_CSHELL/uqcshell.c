#include <stdio.h>
#include <stdlib.h>
// #include <required library.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>

// struct to hold processes
typedef struct Process {
    pid_t pid;
    char** args;
    int stdinPipeFd;
    int stdoutPipeFd;
    int stderrPipeFd;
    struct Process* next;
} Process;

// sigint flag
bool sigintFlag = false;

/* sigint_handler()
 * ----------------
 *  Flips the sigintFlag variable to true
 *
 *  int signum: The signal number if it was caught.
 *
 *  Returns: N/A
 *
 *  REF: The following code was inspired by the code at
 *  REF: https://www.codequoi.com/en/sending-and-intercepting-a-signal-in-c
 */
void sigint_handler(int signum)
{
    if (signum == SIGINT) {
        sigintFlag = true;
    }
}

/* free_process()
 * --------------
 *  Helper to free memory of the linked list that tracks processes.
 *
 * Process* process: Struct that tracks processes
 *
 *  Returns: N/A
 */
void free_process(Process* process)
{
    if (!process) {
        return;
    }

    free(process);
}

/* read_and_print()
 * ----------------
 *  Helper function prints out the currently available data about a given
 *  processes stdout and stderr.
 *
 *  int fd: The file descriptor to read from, in this case about a given process
 *
 *  Returns: N/A
 */
void read_and_print(int fd, char* outMessage)
{
    char buffer[4096];
    ssize_t bytesRead;
    bool readFlag = false;

    while ((bytesRead = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        if (!readFlag) {
            fprintf(stdout, "%s\n", outMessage);
            readFlag = true;
        }
        buffer[bytesRead] = '\0';
        fprintf(stdout, "%s", buffer);
    }
}

/* check_and_reap()
 * ----------------
 * After reading from stdin makes a non-blockeing check to determine if a child
 * process is terminated and then reaps them, before processing the user's
 * command.
 *
 * Process** listHead: A pointer to the head of the linked list that tracks
 * processes.
 *
 * Returns: N/A
 *
 * REF: The following code was inspired by the code at:
 * REF: https://www.codequoi.com/en/sending-and-intercepting-a-signal-in-c
 */
void check_and_reap(Process** listHead)
{
    Process* curr = *listHead;
    Process* prev = NULL;

    while (curr != NULL) {
        int status;
        pid_t result = waitpid(curr->pid, &status, WNOHANG);
        if (result == curr->pid) {
            if (WIFEXITED(status)) {
                fprintf(stdout,
                        "Process (PID %d) has terminated with exit code %d\n",
                        curr->pid, WEXITSTATUS(status));
            } else if (WIFSIGNALED(status)) {
                fprintf(stdout,
                        "Process (PID %d) has terminated by signal %d\n",
                        curr->pid, status);
            }
            read_and_print(curr->stdoutPipeFd, "Final stdout:");
            read_and_print(curr->stderrPipeFd, "Final stderr:");
            // should make this part a helper
            Process* remove = curr;
            if (prev == NULL) {
                *listHead = curr->next;
            } else {
                prev->next = curr->next;
            }
            curr = curr->next;
            free_process(remove);
        } else {
            prev = curr;
            curr = curr->next;
        }
    }
}

/* sigint_initializer()
 * --------------------
 * Intercepts signals to change it's default action. WHen Ctrl-C does is sent it
 * won't immediatly terminate the uqshell instead setting the sigintFlag to true
 * using sigint_handler.
 *
 * Returns: N/A
 *
 * REF: The following code inspired by the code at
 * REF: https://www.codequoi.com/en/sending-and-intercepting-a-signal-in-c
 */
void sigint_initializer(void)
{
    // intercept sigint
    struct sigaction act;
    act.sa_handler = sigint_handler;
    act.sa_flags = SA_RESTART;
    sigaction(SIGINT, &act, NULL);
    
    // intercepts SIGPIPE and ignores if pipe has been closed
    struct sigaction saPipe;
    saPipe.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &saPipe, NULL);

    // blocks child interception of signal
    sigset_t block;
    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    sigprocmask(SIG_BLOCK, &block, NULL);
}

/* handle_sig_forwarding()
 * -----------------------
 * Checks if the sigint flag was set and resets it if it has been set then
 * forwards the SIGINT signal to the most recently spawned child.
 *
 * Process* listHead: A pointer to the head of the linked list that tracks
 * processes
 *
 * Returns: N/A
 *
 * Errors: Prints error message if there are no active processes. Prints message
 * if the signal could not be delivered to the specified process.
 */
void handle_sig_forwarding(Process* listHead)
{
    if (!sigintFlag) {
        return;
    }
    sigintFlag = false;

    Process* newest = listHead;
    if (newest == NULL) {
        fprintf(stderr, "There are no active processes\n");
        return;
    }
    // should make moving to next node in list a helper
    while (newest->next != NULL) {
        newest = newest->next;
    }
    if (kill(newest->pid, SIGINT) == 0) {
        fprintf(stdout, "Signal %d successfully sent to PID %d\n", SIGINT,
                newest->pid);
    } else {
        fprintf(stderr, "Could not deliver signal %d to PID %d\n", SIGINT,
                newest->pid);
    }
}

/* add_to_list()
 * -------------
 * Adds the given process to the linked list that tracks processes
 *
 * Process* newProcess: A new process to be tracked
 * Process** listHead: A pointer to the head of the linked list that tracks
 * processes
 *
 * Returns: N/A
 *
 * REF: The following code inspidered by the code at:
 * REF: https://www.learn-c.org/en/Linked_lists
 */
void add_to_list(Process* newProcess, Process** listHead)
{
    newProcess->next = NULL;
    if (*listHead == NULL) {
        *listHead = newProcess;
        return;
    }
    Process* curr = *listHead;
    while (curr->next != NULL) {
        curr = curr->next;
    }
    curr->next = newProcess;
}

/* Find_process()
 * ---------------
 * Finds a process in the process list for the process with the given PID
 *
 * Process* listHead: A pointer to the head of the linked list that tracks
 * processes
 * pid_t pid: Process ID
 *
 * Returns: A pointer to the matching process with the given PID, NULL otherwise
 *
 * REF: The following code inspired by code at:
 * REF: https://www.learn-c.org/en/Linked_lists
 */
Process* find_process(Process* listHead, pid_t pid)
{
    Process* curr = listHead;
    while (curr != NULL) {
        if (curr->pid == pid) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

/* handle_run()
 * ------------
 *  Creates a new child process, setting up three pipes for stdin, stdout, and
 *  stderr, then adds the new process to the linked list to track it.
 *
 *  char** tokens: An array of strings that contain the user's commands and
 *  arguments
 *  int numTokens: The number of strings in the tokens array.
 *  Process** listHead: A pointer to the head of the linked list that tracks
 *  processes
 *
 *  Returns: N/A
 *  Errors: Prints a usage error message if there are not enough arguments for
 *  the provided command.
 */
// handle run
void handle_run(char** tokens, int numTokens, Process** listHead)
{
    if (numTokens < 2) {
        fprintf(stderr, "Usage: run <program> [args and redirections]\n");
        return;
    }
    int inPipe[2], outPipe[2], errPipe[2];
    pipe(inPipe);
    pipe(outPipe);
    pipe(errPipe);
    pid_t pid = fork();
    if (pid < 0) {
        return;
    } else if (pid == 0) {
        close(inPipe[1]); // don't need to write
        close(outPipe[0]); // don't need to read
        close(errPipe[0]); // don't need to read
        dup2(inPipe[0], STDIN_FILENO);
        dup2(outPipe[1], STDOUT_FILENO);
        dup2(errPipe[1], STDERR_FILENO);
        close(inPipe[0]);
        close(outPipe[1]);
        close(errPipe[1]);
        setpgid(0, 0);
        execvp(tokens[1], &tokens[1]);
        fprintf(stderr, "Failed to execute program \"%s\"\n", tokens[1]);
        exit(79);
    } else {
        close(inPipe[0]); // don't need to read
        close(outPipe[1]); // don't need to write
        close(errPipe[1]); // don't need to write
        fcntl(inPipe[1], F_SETFL, O_NONBLOCK);
        fcntl(outPipe[0], F_SETFL, O_NONBLOCK);
        fcntl(errPipe[0], F_SETFL, O_NONBLOCK);
        Process* newProcess = malloc(sizeof(Process));
        newProcess->pid = pid;
        newProcess->stdinPipeFd = inPipe[1];
        newProcess->stdoutPipeFd = outPipe[0];
        newProcess->stderrPipeFd = errPipe[0];
        int argCount = numTokens - 1;
        newProcess->args = malloc(sizeof(char*) * (argCount + 1));
        for (int i = 0; i < argCount; i++) {
            newProcess->args[i] = strdup(tokens[i + 1]);
        }
        newProcess->args[argCount] = NULL;
        add_to_list(newProcess, listHead);
        fprintf(stdout, "Started process \"%s\" with PID %d\n", tokens[1], pid);
    }
}

/* handle_list()
 * -------------
 * Prints a list of all the currently running processes in order of creation.
 *
 * Process* listHead: A pointer to the head of the process linked list.
 *
 * Returns: N/A
 * Errors: Prints "There are no active processes" if there are not active
 * processes
 */
void handle_list(Process* listHead)
{
    if (listHead == NULL) {
        fprintf(stderr, "There are no active processes\n");
        return;
    }
    fprintf(stdout, "Running processes (name, PID, arguments):\n");

    Process* curr = listHead;
    // constructs the stdout message
    while (curr != NULL) {
        fprintf(stdout, "%s, %d, \"", curr->args[0], curr->pid);
        for (int i = 1; curr->args[i] != NULL; i++) {
            fprintf(stdout, "%s", curr->args[i]);
            if (curr->args[i + 1] != NULL) {
                fprintf(stdout, ", ");
            }
        }
        fprintf(stdout, "\"\n");
        curr = curr->next;
    }
}

/* handle_reset()
 * --------------
 * Terminates all processes and if they don't terminate kills them.
 *
 * Process** listhead: A pointer to the head of the linked list that tracks
 * processes
 *
 * Returns: N/A
 *
 * REF: The following code is inspired by the code at:
 * REFL:
 * https://stackoverflow.com/questions/64405112/another-signal-with-sigtimedwait
 */
void handle_reset(Process** listHead)
{
    // Sigterm all processes
    for (Process* proc = *listHead; proc != NULL; proc = proc->next) {
        kill(proc->pid, SIGTERM);
    }

    // reap child processes, iterating through the list
    while (*listHead != NULL) {
        sigset_t set;
        sigemptyset(&set);
        sigaddset(&set, SIGCHLD);
        struct timespec timeout;
        timeout.tv_sec = 1;
        timeout.tv_nsec = 0;

        int timeOut = sigtimedwait(&set, NULL, &timeout);
        if (timeOut > 0) {
            check_and_reap(listHead);
        } else {
            break;
        }
    }
    // if any children are still alive kill them and then reap them
    if (*listHead != NULL) {
        for (Process* proc = *listHead; proc != NULL; proc = proc->next) {
            kill(proc->pid, SIGINT);
        }
    }
    while (*listHead != NULL) {
        check_and_reap(listHead);
    }
}

/* get_pid()
 * ---------
 *  Parses the given token to check if it is a valid pid and returns it if it is
 *
 *  char* token: Potential PID for a process
 *
 *  Returns: 0 if the PID is invalid, otherwise it returns the PID converted to
 *  a pid type.
 */
pid_t get_pid(char* token)
{
    char* end;
    long pong = strtol(token, &end, 10);
    if (*end != '\0' || pong <= 0) {
        fprintf(stderr, "Invalid PID: %s\n", token);
        return 0;
    }
    return (pid_t)pong;
}

/* handle_read()
 * -------------
 * Reads available data of a given processes stdout and stderr pipes and prints
 * the data.
 *
 * Process** listHead: A pointer to the head of the linked list that tracks
 * processes
 * char** tokens: An array of strings that contain the user's commands and
 * arguments
 * int numTokens: The number of strings in the tokens array.
 *
 * Returns: N/A
 * Errors: Prints invalid PID if the process PID is invalid. Prints No process
 * found with PID if there is not a process with the specified PID.
 */
void handle_read(Process* listHead, char** tokens, int numTokens)
{
    if (numTokens < 2) {
        fprintf(stderr, "Usage: read <PID>\n");
        return;
    }

    pid_t pid = get_pid(tokens[1]);

    Process* proc = find_process(listHead, pid);
    if (proc == NULL) {
        fprintf(stderr, "No Process found with PID %s\n", tokens[1]);
        return;
    }
    fprintf(stdout, "Output from PID %s:\n", tokens[1]);

    read_and_print(proc->stdoutPipeFd, "stdout:");
    read_and_print(proc->stderrPipeFd, "stderr:");
}

/* handle_send()
 * -------------
 * Creates and sends a message to a specified process.
 *
 * Process* listHead: A pointer to the head of the linked list that tracks
 * processes
 * char** tokens: An array of strings that contain the user's commands and
 * arguments
 * int numTokens: The number of strings in the tokens array.
 *
 * Returns: N/A
 * errors: same as read
 */
void handle_send(Process* listHead, char** tokens, int numTokens)
{
    if (numTokens < 3) {
        fprintf(stderr, "Usage: send <PID> <message>\n");
        return;
    }

    pid_t pid = get_pid(tokens[1]);
    if (pid == 0) {
        return;
    }

    Process* proc = find_process(listHead, pid);
    if (proc == NULL) {
        fprintf(stderr, "No process found with PID %s\n", tokens[1]);
        return;
    }
    
    //constructs the message from stdin
    char* message = (char*)calloc(1024, sizeof(char*));
    for (int i = 2; i < numTokens; i++) {
        strcat(message, tokens[i]);
        if (i < numTokens - 1) {
            strcat(message, " ");
        }
    }
    strcat(message, "\n");
    
    // writes the message to the process
    ssize_t bytesWritten = write(proc->stdinPipeFd, message, strlen(message));
    if (bytesWritten > 0) {
        fprintf(stdout, "Sent message to PID %d\n", proc->pid);
    } else {
        fprintf(stderr, "Write to PID %d failed\n", proc->pid);
    }
    free(message);
}

/* handle_help()
 * -------------
 *  Prints a list of the avaiable commands and the usage information of them.
 *
 *  Returns: N/A
 */
// handle help
void handle_help(void)
{
    fprintf(stdout, "Available command list:\n");
    fprintf(stdout, "help - Show this help message\n");
    fprintf(stdout, "exit - Exit the shell\n");
    fprintf(stdout,
            "run <program> [args and redirections] - Start a process\n");
    fprintf(stdout, "list - List currently running processes\n");
    fprintf(stdout, "send <PID> <message> - Send a message to a process\n");
    fprintf(stdout, "read <PID> - Read output from a process\n");
    fprintf(stdout, "signal <PID> <signal> - Send a signal to a process\n");
    fprintf(stdout,
            "pipeline \"<program> [args]\" \"<program> [args]\" ... - Create a "
            "pipeline of processes\n");
    fprintf(stdout, "job <filename> - Execute commands from a job file\n");
    fprintf(stdout, "reset - Kill all processes and free memory\n");
    fprintf(stdout, "\n");
    fprintf(stdout, "File redirection (for run command):\n");
    fprintf(stdout, "> file - Redirect stdout to file (overwrite)\n");
    fprintf(stdout, ">> file - Redirect stdout to file (append)\n");
    fprintf(stdout, "< file - Redirect stdin from file\n");
    fprintf(stdout, "2> file - Redirect stderr to file\n");
    fprintf(stdout, "&> file - Redirect both stdout and stderr to file\n");
    fprintf(stdout, "\n");
    fprintf(stdout, "Job file format:\n");
    fprintf(stdout, "One command per line\n");
    fprintf(stdout, "Lines starting with # and empty lines are ignored\n");
    fprintf(stdout, "Supports all shell commands and redirection\n");
}

/* handle_commands()
 * -----------------
 * Runner function that handles the user's input commands.
 *
 * char** tokens: An array of strings that contain the user's commands and
 * arguments
 * int numTokens: The number of strings in the tokens array.
 * Process** A pointer to the head of the linked list that tracks processes
 *
 * Returns: True if the shell should exit and false otherwise.
 * Errors: If the command is unknown prints error message.
 */
// primary loop
bool handle_commands(char** tokens, int numTokens, Process** listHead)
{
    sigint_initializer();
    if (numTokens == 0) {
        return false;
    }
    if (numTokens > 0) {
        if (strcmp(tokens[0], "help") == 0) {
            handle_help();
        } else if (strcmp(tokens[0], "run") == 0) {
            handle_run(tokens, numTokens, listHead);
        } else if (strcmp(tokens[0], "list") == 0) {
            handle_list(*listHead);
        } else if (strcmp(tokens[0], "read") == 0) {
            handle_read(*listHead, tokens, numTokens);
        } else if (strcmp(tokens[0], "send") == 0) {
            handle_send(*listHead, tokens, numTokens);
        } else if (strcmp(tokens[0], "exit") == 0) {
            return true;
        } else if (strcmp(tokens[0], "reset") == 0) {
            handle_reset(listHead);
            fprintf(stdout,
                    "Shell has been reset and all resources were released\n");
        } else if (strcmp(tokens[0], "job") == 0) {
            // to be implemented
        } else if (strcmp(tokens[0], "pipeline") == 0) {
            // to be implemented
        } else {
            fprintf(stderr, "Unknown command: \"%s\"\n", tokens[0]);
            fprintf(stderr, "For available commands, type \"help\"\n");
        }
    }
    return false;
}

/* main */
int main(void)
{
    fprintf(stdout, "Welcome to cshell, written by repository owner\n");
    fprintf(stdout, "For available commands, type \"help\"\n");
    Process* listHead = NULL;
    bool shouldExit = false;
    while (shouldExit == false) {
        fprintf(stdout, "cshell> ");
        fflush(stdout);

        char* line = read_line(stdin);
        if (line == NULL) {
            printf("\n");
            shouldExit = true;
            free(line);
            continue;
        }

        handle_sig_forwarding(listHead);
        check_and_reap(&listHead);

        int numTokens;
        char** tokens = split_space_not_quote(line, &numTokens);
        shouldExit = handle_commands(tokens, numTokens, &listHead);
        free(tokens);
    }
    handle_reset(&listHead);
    fprintf(stdout, "Thanks for using cshell\n");
    return 0;
}
