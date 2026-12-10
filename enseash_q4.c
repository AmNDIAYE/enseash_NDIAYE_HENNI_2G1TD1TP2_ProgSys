/* enseash - Question 4: show the exit code or signal of the last command. */

#include <stdio.h>     /* perror, snprintf */
#include <stdlib.h>    /* exit */
#include <string.h>    /* strnlen, strncmp */
#include <sys/wait.h>  /* wait, WIFSIGNALED, WTERMSIG, WEXITSTATUS */
#include <unistd.h>    /* read, write, fork, execlp */

#define MAX_MESSAGE_LENGTH 256
#define MAX_COMMAND_LENGTH 128
#define MAX_PROMPT_LENGTH 64
#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define DEFAULT_PROMPT "enseash % "
#define STATUS_PROMPT_FORMAT "enseash [%s:%d] %% "
#define EXIT_LABEL "exit"
#define SIGNAL_LABEL "sign"
#define EXIT_COMMAND "exit"

/* Writes a string on the standard output, exits on failure. */
static void print_message(const char *message)
{
    size_t length = strnlen(message, MAX_MESSAGE_LENGTH);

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

    command[bytes_read] = '\0';
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';
    }

    return bytes_read;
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

/* Builds the prompt describing how the last command ended. */
static void update_prompt(char *prompt, size_t size, int status)
{
    const char *label = EXIT_LABEL;
    int value = WEXITSTATUS(status);

    if (WIFSIGNALED(status)) {
        label = SIGNAL_LABEL;
        value = WTERMSIG(status);
    }

    if (snprintf(prompt, size, STATUS_PROMPT_FORMAT, label, value) < 0) {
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
            int status = execute_command(command);
            update_prompt(prompt, sizeof(prompt), status);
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
