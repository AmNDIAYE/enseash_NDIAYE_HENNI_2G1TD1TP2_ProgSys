/* enseash - Question 7: redirections of the standard input and output ('<' and '>'). */

#include <fcntl.h>     /* open, O_RDONLY, O_WRONLY, O_CREAT, O_TRUNC */
#include <stdio.h>     /* perror, snprintf */
#include <stdlib.h>    /* exit */
#include <string.h>    /* strnlen, strncmp */
#include <sys/stat.h>  /* S_IRUSR, S_IWUSR, S_IRGRP, S_IROTH */
#include <sys/wait.h>  /* wait, WIFSIGNALED, WTERMSIG, WEXITSTATUS */
#include <time.h>      /* clock_gettime */
#include <unistd.h>    /* read, write, fork, execvp, dup2, close */

#define MAX_MESSAGE_LENGTH 256
#define MAX_COMMAND_LENGTH 128
#define MAX_PROMPT_LENGTH 64
#define MAX_ARGUMENTS 16  /* includes the final NULL expected by execvp */
#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define SYNTAX_ERROR_MESSAGE "enseash: syntax error, a file name is expected after '<' or '>'\n"
#define INPUT_REDIRECTION "<"
#define OUTPUT_REDIRECTION ">"
/* Rights of a file created by '>': read and write for the owner, read for the others. */
#define OUTPUT_FILE_MODE (S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH)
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

/*
 * Looks for "<" and ">" in the words of a command. The file name that follows
 * each of them is stored in input_file / output_file (NULL when absent), and
 * these words are removed from arguments[], so that only the command and its
 * real arguments remain.
 * Returns 0 on success, -1 if a file name is missing after '<' or '>'.
 */
static int extract_redirections(char *arguments[], char **input_file, char **output_file)
{
    size_t read_index = 0;
    size_t write_index = 0;

    *input_file = NULL;
    *output_file = NULL;

    /* Go through every word; write_index only advances for the words we keep. */
    while (arguments[read_index] != NULL) {
        /* Points to input_file or output_file when the current word is '<' or '>'. */
        char **target = NULL;

        if (strncmp(arguments[read_index], INPUT_REDIRECTION, MAX_COMMAND_LENGTH) == 0) {
            target = input_file;
        } else if (strncmp(arguments[read_index], OUTPUT_REDIRECTION, MAX_COMMAND_LENGTH) == 0) {
            target = output_file;
        }

        if (target != NULL) {
            /* The word after the symbol is the file name: it must exist. */
            if (arguments[read_index + 1] == NULL) {
                return -1;
            }
            *target = arguments[read_index + 1];
            read_index += 2;
        } else {
            /* Ordinary word: keep it, shifted to the left over removed words. */
            arguments[write_index] = arguments[read_index];
            write_index++;
            read_index++;
        }
    }

    arguments[write_index] = NULL;
    return 0;
}

/*
 * Opens a file and makes it replace a standard stream (target_fd) of the
 * current process. Only called in the child, so the shell is not affected.
 */
static void redirect_to_file(const char *path, int flags, int target_fd)
{
    /* The rights are only used when the file is created, and ignored otherwise. */
    int fd = open(path, flags, OUTPUT_FILE_MODE);

    /* The file cannot be opened (missing, no permission...): the command is not run. */
    if (fd == -1) {
        perror(path);
        exit(EXIT_FAILURE);
    }

    /* From now on, anything read from or written to target_fd uses the file. */
    if (dup2(fd, target_fd) == -1) {
        perror("dup2");
        exit(EXIT_FAILURE);
    }

    /* The original descriptor is no longer needed: target_fd is a copy of it. */
    if (close(fd) == -1) {
        perror("close");
        exit(EXIT_FAILURE);
    }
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
 * The standard input / output of the child are redirected to input_file /
 * output_file when they are not NULL.
 * Returns the status filled in by wait.
 */
static int execute_command(char *arguments[], const char *input_file, const char *output_file)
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
        /* The redirections are done before execvp: the command keeps them. */
        if (input_file != NULL) {
            redirect_to_file(input_file, O_RDONLY, STDIN_FILENO);
        }
        if (output_file != NULL) {
            redirect_to_file(output_file, O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO);
        }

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
    char *input_file;
    char *output_file;
    char prompt[MAX_PROMPT_LENGTH] = DEFAULT_PROMPT;

    /* One iteration per command typed by the user. */
    while (1) {
        print_message(prompt);

        /* Ctrl+D closes the standard input: read returns 0. */
        if (read_command(command, sizeof(command)) == 0) {
            break;
        }

        parse_command(command, arguments, MAX_ARGUMENTS);
        /* A '<' or '>' without file name: report it and show the prompt again. */
        if (extract_redirections(arguments, &input_file, &output_file) == -1) {
            print_message(SYNTAX_ERROR_MESSAGE);
            continue;
        }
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
        int status = execute_command(arguments, input_file, output_file);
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
