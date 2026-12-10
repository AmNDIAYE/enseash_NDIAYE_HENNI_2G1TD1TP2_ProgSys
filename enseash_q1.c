#include <stdio.h>   /* perror */
#include <stdlib.h>  /* exit */
#include <string.h>  /* strnlen */
#include <unistd.h>  /* write */

#define MAX_MESSAGE_LENGTH 256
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

int main(void)
{
    print_message(WELCOME_MESSAGE);
    print_message(PROMPT);

    return EXIT_SUCCESS;
}

