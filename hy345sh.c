//Stylianos athanasiou CSD4581 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_INPUT_SIZE 1024
#define MAX_TOKENS 100

// Function prototypes
void prompt();
void execute_command(char *command, char *tokens[], char *input_file, char *output_file);
void execute_piped_commands(char *commands);

int main() {
    while (1) {
        prompt();
    }
    return 0;
}

void prompt() {
    size_t size = 1024;
    char input[MAX_INPUT_SIZE];
    char *buffer = (char *)malloc(size);

    if (buffer == NULL) {
        perror("malloc");
        exit(1);
    }

    if (getcwd(buffer, size) == NULL) {
        perror("getcwd");
        free(buffer);
        exit(1);
    }

    printf("<4581>-hy345sh@sfyrixtras:%s $ ", buffer);
    fgets(input, MAX_INPUT_SIZE, stdin);
    input[strlen(input) - 1] = '\0';

    if (strcmp(input, "quit") == 0) {
        free(buffer);
        exit(0);
    }

    // Check if the input starts with "chdir"
    if (strncmp(input, "chdir", 5) == 0) {
        char *path = input + 6;  // Skip "chdir " to get the path
        if (chdir(path) == -1) {
            perror("chdir");
        }
        free(buffer);
        return;
    }

    char *savesemi;
    char *saveptr;
    char *command = strtok_r(input, ";", &savesemi);

    while (command != NULL) {
        if (strchr(command, '|') != NULL) {
            execute_piped_commands(command);
        } else {
            char *tokens[MAX_TOKENS];
            int token_count = 0;

            char *input_file = NULL;
            char *output_file = NULL;

            char *input_redirect = strstr(command, "<");
            char *output_redirect = strstr(command, ">");

            if (input_redirect) {
                *input_redirect = '\0';
                input_file = strtok_r(input_redirect + 1, " ", &saveptr);
            }

            if (output_redirect) {
                *output_redirect = '\0';
                output_file = strtok_r(output_redirect + 1, " ", &saveptr);
            }

            token_count = 0;
            char *token = strtok_r(command, " ", &saveptr);
            while (token != NULL) {
                tokens[token_count++] = token;
                token = strtok_r(NULL, " ", &saveptr);
            }
            tokens[token_count] = NULL;

            execute_command(tokens[0], tokens, input_file, output_file);
        }

        command = strtok_r(NULL, ";", &savesemi);
    }

    free(buffer);
}



void execute_command(char *command, char *tokens[], char *input_file, char *output_file) {
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork"); // Error message if forking a child process fails
    } else if (pid == 0) {
        // Child process

        // Input redirection
        if (input_file) {
            int input_fd = open(input_file, O_RDONLY);
            if (input_fd == -1) {
                perror("open input file"); // Error message if opening the input file fails
                exit(1);
            }
            dup2(input_fd, STDIN_FILENO); // Redirect stdin to the input file
            close(input_fd);
        }

        // Output redirection
        if (output_file) {
            int output_fd = open(output_file, O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (output_fd == -1) {
                perror("open output file"); // Error message if opening the output file fails
                exit(1);
            }
            dup2(output_fd, STDOUT_FILENO); // Redirect stdout to the output file
            close(output_fd);
        }

        if (execvp(command, tokens) == -1) {
            perror("execvp"); // Error message if command execution fails
            exit(1);
        }
    } else {
        // Parent process
        int status;
        waitpid(pid, &status, 0); // Wait for the child process to finish
    }
}

void execute_piped_commands(char *commands) {
    char *command1 = strtok(commands, "|");
    char *command2 = strtok(NULL, "|");

    if (command1 == NULL || command2 == NULL) {
        // Invalid pipe format
        printf("Invalid pipe format.\n");
        return;
    }

    char *tokens1[MAX_TOKENS];
    char *tokens2[MAX_TOKENS];
    int token_count1 = 0;
    int token_count2 = 0;

    // Tokenize the first command
    char *token = strtok(command1, " ");
    while (token != NULL) {
        tokens1[token_count1++] = token;
        token = strtok(NULL, " ");
    }
    tokens1[token_count1] = NULL;

    // Tokenize the second command
    token = strtok(command2, " ");
    while (token != NULL) {
        tokens2[token_count2++] = token;
        token = strtok(NULL, " ");
    }
    tokens2[token_count2] = NULL;

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe"); // Error message if creating a pipe fails
        return;
    }

    pid_t pid1 = fork();
    if (pid1 < 0) {
        perror("fork"); // Error message if forking the first child process fails
    } else if (pid1 == 0) {
        // Child process for the first command
        close(pipefd[0]); // Close the reading end of the pipe
        dup2(pipefd[1], STDOUT_FILENO); // Redirect stdout to the writing end of the pipe
        close(pipefd[1]); // Close the duplicated file descriptor

        execute_command(tokens1[0], tokens1, NULL, NULL); // Execute the first command
        exit(0);
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        perror("fork"); // Error message if forking the second child process fails
    } else if (pid2 == 0) {
        // Child process for the second command
        close(pipefd[1]); // Close the writing end of the pipe
        dup2(pipefd[0], STDIN_FILENO); // Redirect stdin to the reading end of the pipe
        close(pipefd[0]); // Close the duplicated file descriptor

        execute_command(tokens2[0], tokens2, NULL, NULL); // Execute the second command
        exit(0);
    }

    close(pipefd[0]);
    close(pipefd[1]);
    waitpid(pid1, NULL, 0); // Wait for the first child process to finish
    waitpid(pid2, NULL, 0); // Wait for the second child process to finish
}
