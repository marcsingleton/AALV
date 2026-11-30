#ifndef CMD_H
#define CMD_H

/*
 * Parsing command mode input
 */

#include "state.h"

#define CMD_ARG_MAX 32
#define CMD_ALPHABET "abcdefghijklmnopqrstuvwxyz"

typedef enum
{
    CMD_ENOERR = 0,
    CMD_EARGMAX,   // Exceeded maximum number of arguments
    CMD_EARGNUM,   // Incorrect number of arguments
    CMD_EARGINV,   // Invalid argument(s)
    CMD_EINTPARSE, // Argument not valid integer
    CMD_ERANGE,    // Value out of range
    CMD_ENOMEM,    // Memory allocation failed
    CMD_EUNKCMD,   // Unknown command
    CMD_EUNKARG,   // Unknown option or subcommand
    CMD_ESEQTYPE,  // Unknown sequence type
    CMD_EUNKSCHM,  // Unknown color scheme
    CMD_ENEWSCHM,  // Failed to create color scheme
    CMD_ERMSCHM,   // Failed to remove color scheme
    CMD_ECONFIG,   // Failed to set configuration
    CMD_ENOPATH,   // No file path available
    CMD_EUNKFMT,   // Unknown file format
    CMD_EOPEN,     // Failed to open file
    CMD_EWRITE,    // Failed to write file
    CMD_EINTFOP,   // Failure in internal file operation
    CMD_EINTIOOP,  // Failure in internal io operation
    CMD_EMISC,     // Failure in miscellaneous operation
} CmdError;

typedef struct
{
    int (*fn_ptr)(State *, int, char **);
    char *name;
} Command;

char *cmd_read_command_line(int input_fd, char *prompt);
int cmd_parse_command_line(const char *line, int *argc, char *argv[CMD_ARG_MAX]);
int cmd_execute_command(State *state, int argc, char *argv[CMD_ARG_MAX]);
int cmd_parse_execute_command_line(State *state, const char *line);
char *cmd_strerror(int errnum);

int cmd_init_command_map(void);
void cmd_deinit_command_map(void);

int cmd_quit(State *state, int argc, char **argv);
int cmd_quitall(State *state, int argc, char **argv);
int cmd_next_file(State *state, int argc, char **argv);
int cmd_previous_file(State *state, int argc, char **argv);
int cmd_set(State *state, int argc, char **argv);
int cmd_type(State *state, int argc, char **argv);
int cmd_scheme(State *state, int argc, char **argv);
int cmd_config(State *state, int argc, char **argv);
int cmd_edit(State *state, int argc, char **argv);
int cmd_write(State *state, int argc, char **argv);

#endif // CMD_H
