/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Habil Eren Türker
 *
 * File: src/main.c
 * Description: Main entry point for the program.
 */

#include "./handle/handle.h"
#include "./input/input.h"
#include "./command/command.h"
#include "./config/config.h"
#include "./include/ktul.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <getopt.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

static void print_usage(void)
{
    printf("Usage: ktul [OPTIONS] <patch-file>...\n\n"
           "Options:\n"
           "  -a, --annotate         Add --annotate flag to git send-email\n"
           "  -d, --dry-run          Add --dry-run flag to git send-email\n"
           "  -n, --no-cc            Exclude CC recipients (maintainers only)\n"
           "  -c, --confirm          Add --confirm=always to git send-email\n"
           "  -p, --checkpatch       Run checkpatch.pl with strict rules\n"
           "  -r, --get-recipients   Run get_maintainer.pl to fetch recipients\n"
           "  -v, --version          Display the version of ktul\n"
           "  -t, --test             Run virtual testing\n"
           "  -h, --help             Display this help message and exit\n");
}

static char **split_command(const char *cmd, char **cmd_copy_out)
{
    char *copy = strdup(cmd);
    if (!copy)
    {
        return NULL;
    }

    size_t cap = 8;
    size_t count = 0;
    char **args = malloc(cap * sizeof(char *));
    if (!args)
    {
        free(copy);
        return NULL;
    }

    char *token = strtok(copy, " \t\n");
    while (token != NULL)
    {
        if (count + 1 >= cap)
        {
            cap *= 2;
            char **tmp = realloc(args, cap * sizeof(char *));
            if (!tmp)
            {
                free(args);
                free(copy);
                return NULL;
            }
            args = tmp;
        }
        args[count++] = token;
        token = strtok(NULL, " \t\n");
    }
    args[count] = NULL;
    *cmd_copy_out = copy;
    return args;
}

static int run_command_with_pid(const char *cmd, char **output_out)
{
    int pipefd[2];
    if (output_out != NULL)
    {
        *output_out = NULL;
        if (pipe(pipefd) == -1)
        {
            handle_error("Failed to create pipe.");
            return -1;
        }
    }

    char *cmd_copy = NULL;
    char **args = split_command(cmd, &cmd_copy);
    if (!args)
    {
        if (output_out != NULL)
        {
            close(pipefd[0]);
            close(pipefd[1]);
        }
        handle_error("Failed to parse command arguments.");
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0)
    {
        free(args);
        free(cmd_copy);
        if (output_out != NULL)
        {
            close(pipefd[0]);
            close(pipefd[1]);
        }
        handle_error("fork() failed.");
        return -1;
    }

    if (pid == 0)
    {
        if (output_out != NULL)
        {
            close(pipefd[0]);
            if (dup2(pipefd[1], STDOUT_FILENO) == -1)
            {
                _exit(EXIT_FAILURE);
            }
            close(pipefd[1]);
        }
        execvp(args[0], args);
        _exit(EXIT_FAILURE);
    }

    free(args);
    free(cmd_copy);

    if (output_out != NULL)
    {
        close(pipefd[1]);
        size_t cap = 1024;
        size_t len = 0;
        char *buf = malloc(cap);
        if (!buf)
        {
            close(pipefd[0]);
            waitpid(pid, NULL, 0);
            handle_error("Failed to allocate buffer for process output.");
            return -1;
        }

        ssize_t n;
        while ((n = read(pipefd[0], buf + len, cap - len - 1)) > 0)
        {
            len += (size_t)n;
            if (len + 1 >= cap)
            {
                cap *= 2;
                char *tmp = realloc(buf, cap);
                if (!tmp)
                {
                    free(buf);
                    close(pipefd[0]);
                    waitpid(pid, NULL, 0);
                    handle_error("Failed to reallocate buffer for process output.");
                    return -1;
                }
                buf = tmp;
            }
        }
        buf[len] = '\0';
        close(pipefd[0]);
        *output_out = buf;
    }

    int status = 0;
    if (waitpid(pid, &status, 0) == -1)
    {
        handle_error("waitpid() failed.");
        return -1;
    }

    if (WIFEXITED(status))
    {
        return WEXITSTATUS(status);
    }

    return -1;
}

static void append_unique_lines(char **dest, size_t *dest_len, size_t *dest_cap, const char *src)
{
    const char *line_start = src;
    while (*line_start != '\0')
    {
        const char *line_end = strchr(line_start, '\n');
        size_t line_len = line_end ? (size_t)(line_end - line_start) : strlen(line_start);

        if (line_len > 0)
        {
            char *line = strndup(line_start, line_len);
            if (line)
            {
                int exists = 0;
                if (*dest != NULL)
                {
                    const char *p = *dest;
                    while (*p != '\0')
                    {
                        const char *nl = strchr(p, '\n');
                        size_t len = nl ? (size_t)(nl - p) : strlen(p);
                        if (len == line_len && strncmp(p, line, line_len) == 0)
                        {
                            exists = 1;
                            break;
                        }
                        if (!nl)
                            break;
                        p = nl + 1;
                    }
                }

                if (!exists)
                {
                    size_t needed = *dest_len + line_len + 2;
                    if (needed > *dest_cap)
                    {
                        size_t new_cap = (*dest_cap == 0) ? 1024 : *dest_cap * 2;
                        while (new_cap < needed)
                            new_cap *= 2;
                        char *tmp = realloc(*dest, new_cap);
                        if (tmp)
                        {
                            *dest = tmp;
                            *dest_cap = new_cap;
                        }
                    }
                    if (*dest != NULL && *dest_len + line_len + 2 <= *dest_cap)
                    {
                        memcpy(*dest + *dest_len, line, line_len);
                        *dest_len += line_len;
                        (*dest)[(*dest_len)++] = '\n';
                        (*dest)[*dest_len] = '\0';
                    }
                }
                free(line);
            }
        }

        if (!line_end)
            break;
        line_start = line_end + 1;
    }
}

static char *join_patch_files(char **files, int count)
{
    size_t total_len = 1;
    for (int i = 0; i < count; i++)
    {
        total_len += strlen(files[i]) + (i < count - 1 ? 1 : 0);
    }

    char *joined = malloc(total_len);
    if (!joined)
    {
        return NULL;
    }

    joined[0] = '\0';
    for (int i = 0; i < count; i++)
    {
        strcat(joined, files[i]);
        if (i < count - 1)
        {
            strcat(joined, " ");
        }
    }
    return joined;
}

int main(int argc, char *argv[])
{
    uint32_t flags = 0;
    int opt;

    static struct option long_options[] = {
        {"annotate", no_argument, 0, 'a'},
        {"dry-run", no_argument, 0, 'd'},
        {"no-cc", no_argument, 0, 'n'},
        {"confirm", no_argument, 0, 'c'},
        {"checkpatch", no_argument, 0, 'p'},
        {"get-recipients", no_argument, 0, 'r'},
        {"help", no_argument, 0, 'h'},
        {"version", no_argument, 0, 'v'},
        {"test", no_argument, 0, 't'},
        {0, 0, 0, 0}};

    while ((opt = getopt_long(argc, argv, "adncprhvt", long_options, NULL)) != -1)
    {
        switch (opt)
        {
        case 'a':
            flags |= FLAG_ANNOTATE;
            break;
        case 'd':
            flags |= FLAG_DRY_RUN;
            break;
        case 'n':
            flags |= FLAG_NO_CC;
            break;
        case 'c':
            flags |= FLAG_CONFIRM;
            break;
        case 'p':
            flags |= FLAG_CHECKPATCH;
            break;
        case 'r':
            flags |= FLAG_GET_RECIPIENTS;
            break;
        case 'h':
            flags |= FLAG_HELP;
            print_usage();
            return EXIT_SUCCESS;
        case 'v':
            flags |= FLAG_VERSION;
            print_version();
            return EXIT_SUCCESS;
        case 't':
            flags |= FLAG_VIRTUAL_TESTING;
            break;
        default:
            handle_error("Invalid option. Use -h or --help for usage information.");
        }
    }

    if (optind >= argc)
    {
        handle_error("Patch file missing. Use -h or --help for usage information.");
    }

    int patch_count = argc - optind;
    char **patch_files = &argv[optind];

    KtulConfig config;
    char config_path[MAX_PATH_LEN];

    const char *home = getenv("HOME");
    if (home)
    {
        snprintf(config_path, sizeof(config_path), "%s/.ktulconfig", home);
    }
    else
    {
        strcpy(config_path, ".ktulconfig");
    }

    if (load_config(config_path, &config) != 0)
    {
        handle_warning("Config file not found. Using default values.");
        save_config(config_path, &config);
    }

    if (flags == 0)
    {
        handle_warning("No flags specified. Defaulting to --checkpatch and --get-recipients.");
        flags = FLAG_CHECKPATCH | FLAG_GET_RECIPIENTS;
    }

    if (flags & FLAG_CHECKPATCH)
    {
        for (int i = 0; i < patch_count; i++)
        {
            char *check_cmd = check_patch_command(config_path, patch_files[i], flags);
            if (check_cmd != NULL)
            {
                handle_info(patch_files[i]);
                int ret = run_command_with_pid(check_cmd, NULL);
                free(check_cmd);
                if (ret != 0)
                {
                    handle_error("checkpatch reported errors or warnings.");
                }
            }
        }
        handle_success("All patches passed checkpatch.");
    }

    if (flags & FLAG_GET_RECIPIENTS)
    {
        char *merged_recipients = NULL;
        size_t merged_len = 0;
        size_t merged_cap = 0;

        for (int i = 0; i < patch_count; i++)
        {
            char *recipients_cmd = get_recipients_command(config_path, patch_files[i], flags);
            if (recipients_cmd != NULL)
            {
                char *recipients_output = NULL;
                int ret = run_command_with_pid(recipients_cmd, &recipients_output);
                free(recipients_cmd);

                if (ret != 0 || recipients_output == NULL)
                {
                    free(recipients_output);
                    free(merged_recipients);
                    handle_error("Failed to fetch recipients.");
                }

                append_unique_lines(&merged_recipients, &merged_len, &merged_cap, recipients_output);
                free(recipients_output);
            }
        }

        if (merged_recipients != NULL)
        {
            char ***emailing_list = get_emailing_list(merged_recipients);
            free(merged_recipients);

            char *email_list_str = create_email_list(emailing_list, flags);
            free_emailing_list(emailing_list);

            char *all_patches_str = join_patch_files(patch_files, patch_count);
            char *email_command = create_email_send_command(email_list_str, all_patches_str, flags);

            free(email_list_str);
            free(all_patches_str);

            if (email_command != NULL)
            {
                handle_success("Generated git send-email command:");
                printf("\n%s\n", email_command);
                free(email_command);
            }
        }
    }

    if (flags & FLAG_VIRTUAL_TESTING)
    {
        run_virtual_testing_command(config_path, flags);
        handle_success("Virtual testing completed successfully.");
    }

    return EXIT_SUCCESS;
}