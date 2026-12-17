/* enseash - Question 5: measure the execution time of each command. */

#include <stdio.h>     /* perror, snprintf */
#include <stdlib.h>    /* exit */
#include <string.h>    /* strnlen, strncmp */
#include <sys/wait.h>  /* wait, WIFSIGNALED, WTERMSIG, WEXITSTATUS */
#include <time.h>      /* clock_gettime */
#include <unistd.h>    /* read, write, fork, execlp */

#define MAX_MESSAGE_LENGTH 256
#define MAX_COMMAND_LENGTH 128
#define MAX_PROMPT_LENGTH 64
#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define DEFAULT_PROMPT "enseash % "
#define STATUS_PROMPT_FORMAT "enseash [%s:%d|%ldms] %% "
#define EXIT_LABEL "exit"
#define SIGNAL_LABEL "sign"
#define EXIT_COMMAND "exit"
#define MS_PER_SECOND 1000L
#define NS_PER_MS 1000000L

/* Writes a string on the standard output, exits on failure. */
static void print_message(const char *message)
{
    size_t length = strnlen(message, MAX_MESSAGE_LENGTH);

    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}


static ssize_t read_command(char *command, size_t size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, size - 1);

    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }

    command[bytes_read] = '\0';
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';
    }

    return bytes_read;
}

/* Reads the monotonic clock, which is not affected by changes of the date. */
static struct timespec get_time(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return now;
}

/* Returns the time elapsed between two instants, in milliseconds. */
static long elapsed_ms(struct timespec start, struct timespec end)
{
    return (end.tv_sec - start.tv_sec) * MS_PER_SECOND
         + (end.tv_nsec - start.tv_nsec) / NS_PER_MS;
}

/*
 * Runs a command without arguments in a child process and waits for it.
 * Returns the status filled in by wait.
 */
static int execute_command(const char *command)
{
    int status;
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        execlp(command, command, (char *)NULL);
        /* Only reached if execlp failed. */
        perror(command);
        exit(EXIT_FAILURE);
    }

    if (wait(&status) == -1) {
        perror("wait");
        exit(EXIT_FAILURE);
    }

    return status;
}

/* Builds the prompt describing how the last command ended and how long it took. */
static void update_prompt(char *prompt, size_t size, int status, long duration_ms)
{
    const char *label = EXIT_LABEL;
    int value = WEXITSTATUS(status);

    if (WIFSIGNALED(status)) {
        label = SIGNAL_LABEL;
        value = WTERMSIG(status);
    }

    if (snprintf(prompt, size, STATUS_PROMPT_FORMAT, label, value, duration_ms) < 0) {
        perror("snprintf");
        exit(EXIT_FAILURE);
    }
}

/* Read-Eval-Print Loop: runs until "exit" or the end of the standard input. */
static void run_shell(void)
{
    char command[MAX_COMMAND_LENGTH];
    char prompt[MAX_PROMPT_LENGTH] = DEFAULT_PROMPT;

    while (1) {
        print_message(prompt);

        if (read_command(command, sizeof(command)) == 0
            || strncmp(command, EXIT_COMMAND, sizeof(command)) == 0) {
            break;
        }

        if (command[0] != '\0') {
            struct timespec start = get_time();
            int status = execute_command(command);
            struct timespec end = get_time();

            update_prompt(prompt, sizeof(prompt), status, elapsed_ms(start, end));
        }
    }

    print_message(GOODBYE_MESSAGE);
}

int main(void)
{
    print_message(WELCOME_MESSAGE);
    run_shell();

    return EXIT_SUCCESS;
}
