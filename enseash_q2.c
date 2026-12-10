/* enseash - Question 2: read a command, execute it, then prompt again (REPL). */

#include <stdio.h>     /* perror */
#include <stdlib.h>    /* exit */
#include <string.h>    /* strnlen */
#include <sys/wait.h>  /* wait */
#include <unistd.h>    /* read, write, fork, execlp */

#define MAX_MESSAGE_LENGTH 256
#define MAX_COMMAND_LENGTH 128
#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "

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
 * Returns the number of bytes read, 0 meaning end of file.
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

/* Runs a command without arguments in a child process and waits for it. */
static void execute_command(const char *command)
{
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

    if (wait(NULL) == -1) {
        perror("wait");
        exit(EXIT_FAILURE);
    }
}

/* Read-Eval-Print Loop: runs until the end of the standard input. */
static void run_shell(void)
{
    char command[MAX_COMMAND_LENGTH];

    print_message(PROMPT);
    while (read_command(command, sizeof(command)) > 0) {
        if (command[0] != '\0') {
            execute_command(command);
        }
        print_message(PROMPT);
    }
}

int main(void)
{
    print_message(WELCOME_MESSAGE);
    run_shell();

    return EXIT_SUCCESS;
}
