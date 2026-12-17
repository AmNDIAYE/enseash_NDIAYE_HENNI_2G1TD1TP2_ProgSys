/* enseash - Question 6: execute commands with arguments. */

#include <stdio.h>     /* perror, snprintf */
#include <stdlib.h>    /* exit */
#include <string.h>    /* strnlen, strncmp */
#include <sys/wait.h>  /* wait, WIFSIGNALED, WTERMSIG, WEXITSTATUS */
#include <time.h>      /* clock_gettime */
#include <unistd.h>    /* read, write, fork, execvp */

#define MAX_MESSAGE_LENGTH 256
#define MAX_COMMAND_LENGTH 128
#define MAX_PROMPT_LENGTH 64
#define MAX_ARGUMENTS 16  /* includes the final NULL expected by execvp */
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

    /* write returns -1 on error: nothing can be displayed, so stop. */
    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

/*
 * Reads one line from the standard input and removes its trailing newline.
 * Returns the number of bytes read, 0 meaning end of file (Ctrl+D).
 */
static ssize_t read_command(char *command, size_t size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, size - 1);

    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }

    /* read does not add the '\0' that ends a C string. */
    command[bytes_read] = '\0';
    /* The Enter key adds a newline, which is not part of the command. */
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';
    }

    return bytes_read;
}

/*
 * Splits a command line into words separated by spaces, in place: each
 * separator is replaced by '\0' and arguments[] points to the start of each
 * word. The array is terminated by NULL, as required by execvp.
 */
static void parse_command(char *command, char *arguments[], size_t max_arguments)
{
    size_t count = 0;
    char *cursor = command;

    /* Stop at the end of the line, or when the array is full (one slot is kept for NULL). */
    while (*cursor != '\0' && count < max_arguments - 1) {
        /* Skip the spaces before a word, and end the previous word. */
        while (*cursor == ' ') {
            *cursor = '\0';
            cursor++;
        }

        /* A word starts here, unless only spaces remained. */
        if (*cursor != '\0') {
            arguments[count] = cursor;
            count++;
            /* Move to the end of the word. */
            while (*cursor != '\0' && *cursor != ' ') {
                cursor++;
            }
        }
    }

    arguments[count] = NULL;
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
 * Runs a command with its arguments in a child process and waits for it.
 * Returns the status filled in by wait.
 */
static int execute_command(char *arguments[])
{
    int status;
    /* From here, two processes run this code: the shell (parent) and its copy (child). */
    pid_t pid = fork();

    /* fork returns -1 in the parent when no child could be created. */
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    /* fork returns 0 in the child: it turns itself into the requested command. */
    if (pid == 0) {
        execvp(arguments[0], arguments);
        /* Only reached if execvp failed, for example when the command does not exist. */
        perror(arguments[0]);
        exit(EXIT_FAILURE);
    }

    /* The parent is blocked until the child ends, then wait fills in its status. */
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

    /* The child was killed by a signal instead of ending normally. */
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
    char *arguments[MAX_ARGUMENTS];
    char prompt[MAX_PROMPT_LENGTH] = DEFAULT_PROMPT;

    /* One iteration per command typed by the user. */
    while (1) {
        print_message(prompt);

        /* Ctrl+D closes the standard input: read returns 0. */
        if (read_command(command, sizeof(command)) == 0) {
            break;
        }

        parse_command(command, arguments, MAX_ARGUMENTS);
        /* Empty line or only spaces: nothing to run, show the prompt again. */
        if (arguments[0] == NULL) {
            continue;
        }
        /* "exit" is handled by the shell itself: a child could not make its parent quit. */
        if (strncmp(arguments[0], EXIT_COMMAND, sizeof(command)) == 0) {
            break;
        }

        /* Time is measured around the whole execution of the command. */
        struct timespec start = get_time();
        int status = execute_command(arguments);
        struct timespec end = get_time();

        update_prompt(prompt, sizeof(prompt), status, elapsed_ms(start, end));
    }

    print_message(GOODBYE_MESSAGE);
}

int main(void)
{
    print_message(WELCOME_MESSAGE);
    run_shell();

    return EXIT_SUCCESS;
}
