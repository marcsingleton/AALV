#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/errno.h>
#include <unistd.h>

#include <curses.h>
#include <term.h> // Must follow curses

#include "action.h"
#include "argparse.h"
#include "array.h"
#include "cmd.h"
#include "config.h"
#include "display.h"
#include "error.h"
#include "input.h"
#include "io.h"
#include "macros.h"
#include "schemes.h"
#include "sequences.h"
#include "state.h"
#include "str.h"
#include "terminal.h"

const char *INVOCATION_NAME;

State state;

Array read_buffer;
Array write_buffer;

struct termios restore_termios;

volatile sig_atomic_t winch_flag;
volatile sig_atomic_t tstp_flag;
volatile sig_atomic_t cont_flag;

void cleanup(void);

void handle_sigwinch(int signum);
void handle_sigtstp(int signum);
void handle_sigcont(int signum);
int register_sigwinch_handler(void);
int register_sigtstp_handler(void);
int register_sigcont_handler(void);

int init_terminal(int terminal_fd, bool *terminal_raw, struct termios *restore_termios);
int deinit_terminal(int terminal_fd, bool *terminal_raw, struct termios *restore_termios);

void process_signal_flags(State *state, struct termios *restore_termios);

int execute_user_config(State *state);
int execute_normal_mode(State *state, Array *read_buffer);
int execute_command_mode(State *state);

// Main
int main(int argc, char *argv[])
{
    int retcode = 0; // Generic return code for various functions
    atexit(&cleanup);

    // Get invocation name
    if (argv[0])
    {
        char *s = strrchr(argv[0], '/');
        if (!s)
            INVOCATION_NAME = argv[0];
        else
            INVOCATION_NAME = s + 1; // Exclude /
    }
    else
        INVOCATION_NAME = "?";

    // Register handlers
    if (register_sigwinch_handler() == -1)
    {
        error_printf("%s: Failed to register WINCH signal handler\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    }
    if (register_sigtstp_handler() == -1)
    {
        error_printf("%s: Failed to register TSTP signal handler\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    }
    if (register_sigcont_handler() == -1)
    {
        error_printf("%s: Failed to register CONT signal handler\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    }

    // Set input descriptors
    if (!isatty(STDIN_FILENO)) // If STDIN is pipe, set input to TTY manually
    {
        state.terminal_fd = open("/dev/tty", O_RDONLY);
        if (state.terminal_fd == -1)
        {
            error_printf("%s: Failed to open /dev/tty for reading commands\n", INVOCATION_NAME);
            return EXIT_FAILURE;
        }
    }
    else
        state.terminal_fd = STDIN_FILENO;

    // Initialize modules
    if (sequences_init_base_alphabets() != 0)
    {
        error_printf("%s: Failed to initialize alphabets\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    };
    if (schemes_init_base() != 0)
    {
        error_printf("%s: Failed to initialize base color schemes\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    }
    if (cmd_init_command_map() != 0)
    {
        error_printf("%s: Failed to initialize command map\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    }

    // Initialize buffers
    if (array_init(&read_buffer, sizeof(char)) != 0)
    {
        error_printf("%s: Failed to initialize read buffer\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    };
    if (array_init(&write_buffer, sizeof(char)) != 0)
    {
        error_printf("%s: Failed to initialize write buffer\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    };

    // Initialize state
    if (state_init(&state) != 0)
    {
        error_printf("%s: Failed to initialize state\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    };
    execute_user_config(&state);

    // Get terminal color support
    state.ncolors = 1;
    int errret;
    if (setupterm(NULL, STDOUT_FILENO, &errret) == OK) // Need to set a return code address; otherwise error will cause exit
    {
        int ncolors = tigetnum("colors");
        if (ncolors > 0)
            state.ncolors = ncolors;
    }

    // Set color schemes
    state.active_color_schemes = active_color_schemes;
    state.n_active_color_schemes = n_active_color_schemes;
    if (state.ncolors >= 256)
    {
        state_set_active_color_scheme(&state, &schemes_default_nucleic_8_bit);
        state_set_active_color_scheme(&state, &schemes_default_protein_8_bit);
    }
    else if (state.ncolors >= 16)
    {
        state_set_active_color_scheme(&state, &schemes_default_nucleic_4_bit);
        state_set_active_color_scheme(&state, &schemes_default_protein_4_bit);
    }

    // Prepare options
    struct option long_options[noptions + 1]; // Extra struct of 0s to mark end
    long_options[noptions] = (struct option){0};
    char *short_options = NULL;
    retcode = cli_prepare_options(noptions, options, &short_options, long_options);
    if (retcode != 0)
    {
        error_printf("%s: Failed to prepare options\n", INVOCATION_NAME);
        return retcode;
    }

    // Parse options
    unsigned int n_format_args = 0;
    char **format_args = NULL;
    unsigned int n_seq_type_args = 0;
    char **seq_type_args = NULL;
    retcode = argparse_options(argc, argv,
                               noptions, options,
                               n_format_options, format_options,
                               n_seq_type_options, seq_type_options,
                               short_options, long_options,
                               &n_format_args, &format_args,
                               &n_seq_type_args, &seq_type_args,
                               PROGRAM_NAME, INVOCATION_NAME,
                               positional_usage, synopsis);
    free(short_options);
    if (retcode != 0) // "Expected" exit == -1 and "unexpected" exit < -1
        return (retcode == -1) ? EXIT_SUCCESS : EXIT_FAILURE;
    unsigned int n_positional_args = argc - optind;
    char **positional_args = argv + optind;

    // Initialize file states
    unsigned int nfiles = n_positional_args;
    if (!isatty(STDIN_FILENO) && n_positional_args == 0)
        nfiles++; // If not a tty and no args, treat stdin as an implicit first file

    if (isatty(STDIN_FILENO) && nfiles == 0)
    {
        if (state_new_file(&state) != 0)
        {
            error_printf("%s: Failed to allocate memory to load file\n", INVOCATION_NAME);
            return EXIT_FAILURE;
        }

        if (state_set_file_path(&state, "") != 0)
        {
            error_printf("%s: Failed to allocate memory to store file path\n", INVOCATION_NAME);
            return EXIT_FAILURE;
        }
    }
    else
    {
        for (unsigned int file_index = 0; file_index < nfiles; file_index++)
        {
            // Make file
            state_new_file(&state);
            if (state.nfiles != file_index + 1)
            {
                error_printf("%s: Failed to allocate memory to load file\n", INVOCATION_NAME);
                return EXIT_FAILURE;
            }
            FileState *file = state.files + file_index;

            // Set file path
            char *path;
            if (!isatty(STDIN_FILENO) && n_positional_args == 0)
                path = "-";
            else
                path = positional_args[file_index];
            if (state_set_file_path(&state, path) != 0)
            {
                error_printf("%s: Failed to allocate memory to store file path\n", INVOCATION_NAME);
                return EXIT_FAILURE;
            }

            // Get CLI args
            const char *format_arg = "";
            if (file_index < n_format_args)
                format_arg = format_args[file_index];

            const char *seq_type_arg = "";
            if (file_index < n_seq_type_args)
                seq_type_arg = seq_type_args[file_index];

            // Get reader
            if (format_arg[0] == '\0') // From format argument
            {
                format_arg = io_get_path_extension(path);
                if (!format_arg)
                {
                    error_printf("%s: %s: No format argument or extension\n", INVOCATION_NAME, file->data.path);
                    return EXIT_FAILURE;
                }
            }
            FileReader reader = io_get_reader(format_arg, n_format_options, format_options);
            if (!reader)
            {
                error_printf("%s: %s: Unknown extension\n", INVOCATION_NAME, file->data.path);
                return EXIT_FAILURE;
            }

            // Open file
            FILE *fp;
            if (strcmp(file->data.path, "-") == 0)
                fp = stdin;
            else if (!(fp = fopen(file->data.path, "r")))
            {
                error_printf("%s: %s: %s\n", INVOCATION_NAME, file->data.path, strerror(errno));
                return EXIT_FAILURE;
            }

            // Load seqs
            retcode = io_load_seqs(file, fp, reader);
            if (retcode != 0)
            {
                error_printf("%s: Failed to load sequences in %s\n", INVOCATION_NAME, file->data.path);
                return EXIT_FAILURE;
            }

            // Close file
            retcode = fclose(fp);
            if (retcode != 0)
            {
                error_printf("%s: %s: %s\n", INVOCATION_NAME, file->data.path, strerror(errno));
                return EXIT_FAILURE;
            }

            // Set seq types
            retcode = io_set_seq_types(file, seq_type_arg, state.config.nucleic_tiebreak_len);
            if (retcode != 0)
            {
                error_printf("%s: Failed to set sequence types in %s\n", INVOCATION_NAME, file->data.path);
                return EXIT_FAILURE;
            }

            // Set indices
            retcode = io_set_gapless_indices(file);
            if (retcode != 0)
            {
                error_printf("%s: Failed to allocate gapless indices in %s\n", INVOCATION_NAME, file->data.path);
                return EXIT_FAILURE;
            }
        }
    }
    state_set_active_file_index(&state, 0);

    if (n_format_args > 0)
        str_free_split(format_args, n_format_args);
    if (n_seq_type_args > 0)
        str_free_split(seq_type_args, n_seq_type_args);

    // Set screen and terminal options
    retcode = init_terminal(state.terminal_fd, &state.terminal_raw, &restore_termios);
    switch (retcode)
    {
    case 0:
        break;
    case -1:
        error_printf("%s: Failed to set raw mode\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    case -2:
        error_printf("%s: Failed to set blocking read\n", INVOCATION_NAME);
        return EXIT_FAILURE;
    default:
        error_printf("%s: Unknown error code during terminal initialization: %d\n", INVOCATION_NAME, retcode);
        return EXIT_FAILURE;
    }

    // Special case for splash screen
    if (isatty(STDIN_FILENO) && nfiles == 0)
    {
        display_refresh(&state, &write_buffer);
        input_write_buffer_flush(&write_buffer, state.terminal_fd);
        display_splash_screen(&state, &write_buffer);
    }

    // Main loop
    while (state.nfiles > 0)
    {
        display_refresh(&state, &write_buffer);
        input_write_buffer_flush(&write_buffer, state.terminal_fd);

        switch (state.mode)
        {
        case NORMAL:
        {
            execute_normal_mode(&state, &read_buffer);
            break;
        }
        case COMMAND:
        {
            execute_command_mode(&state);
            break;
        }
        }

        process_signal_flags(&state, &restore_termios);
    }
}

void cleanup(void)
{
    // Deinit modules
    sequences_deinit_base_alphabets();
    schemes_deinit_base();
    cmd_deinit_command_map();

    // Deinit buffers
    array_deinit(&read_buffer);
    array_deinit(&write_buffer);

    // Deinit state
    state_deinit(&state);

    // Deinit terminal
    deinit_terminal(state.terminal_fd, &state.terminal_raw, &restore_termios);

    // Close TTY if opened
    if (state.terminal_fd != STDIN_FILENO)
        close(state.terminal_fd);

    // Print error
    if (error_message[0] != '\0')
        fputs(error_message, stderr);
}

void handle_sigwinch(int signum)
{
    (void)signum; // Suppress unused parameter warning
    winch_flag = 1;
}

void handle_sigtstp(int signum)
{
    (void)signum; // Suppress unused parameter warning
    tstp_flag = 1;
}

void handle_sigcont(int signum)
{
    (void)signum; // Suppress unused parameter warning
    cont_flag = 1;
}

int register_sigwinch_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = handle_sigwinch;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGWINCH, &sa, NULL);
}

int register_sigtstp_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGCONT);
    sa.sa_handler = handle_sigtstp;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGTSTP, &sa, NULL);
}

int register_sigcont_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGTSTP);
    sa.sa_handler = handle_sigcont;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGCONT, &sa, NULL);
}

int init_terminal(int fd, bool *terminal_raw, struct termios *restore_termios)
{
    if (terminal_enable_raw_mode(fd, restore_termios) != 0)
        return -1;
    *terminal_raw = true;

    if (terminal_set_blocking_read(fd) != 0)
        return -2;

    terminal_use_alternate_buffer(fd);

    return 0;
}

int deinit_terminal(int fd, bool *terminal_raw, struct termios *restore_termios)
{
    if (!*terminal_raw)
        return 0;

    terminal_use_normal_buffer(fd);

    if (terminal_disable_raw_mode(fd, restore_termios) != 0)
        return -1;
    *terminal_raw = false;

    return 0;
}

void process_signal_flags(State *state, struct termios *restore_termios)
{
    if (winch_flag)
    {
        state->refresh_window = true;
        winch_flag = 0;
    }
    if (tstp_flag)
    {
        deinit_terminal(state->terminal_fd, &state->terminal_raw, restore_termios);

        // Reset SIGTSTP to default
        struct sigaction sa;
        sa.sa_handler = SIG_DFL;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_RESTART;
        sigaction(SIGTSTP, &sa, NULL);

        raise(SIGTSTP); // Re-raise to stop process
        tstp_flag = 0;
    }
    if (cont_flag)
    {
        // Re-register the SIGTSTP handler on resume
        register_sigtstp_handler();

        init_terminal(state->terminal_fd, &state->terminal_raw, restore_termios);
        state->refresh_window = true;
        cont_flag = 0;
    }
}

int execute_user_config(State *state)
{
    char *home_dir = NULL;
    char *config_path = NULL;
    FILE *config_fp = NULL;

    home_dir = getenv("HOME");
    if (!home_dir)
        return -1;

    char *prefixes[] = {".config/", "."};
    unsigned int nprefixes = sizeof(prefixes) / sizeof(char *);
    for (unsigned int i = 0; i < nprefixes; i++)
    {
        int len = snprintf(NULL, 0, "%s/%s%src", home_dir, prefixes[i], PROGRAM_NAME) + 1;
        config_path = malloc(len * sizeof(char));
        if (!config_path)
            continue;
        snprintf(config_path, len, "%s/%s%src", home_dir, prefixes[i], PROGRAM_NAME);

        config_fp = fopen(config_path, "r");
        free(config_path);
        config_path = NULL;
        if (!config_fp)
            continue;

        break;
    }
    if (!config_fp)
        return -1;

    char *cmd_line = NULL;
    size_t capacity = 0;
    while ((getline(&cmd_line, &capacity, config_fp)) > 0)
        cmd_parse_execute_command_line(state, cmd_line);
    free(cmd_line);
    fclose(config_fp);

    return 0;
}

int execute_normal_mode(State *state, Array *read_buffer)
{
    if (input_read_key(read_buffer, state->terminal_fd) < 0)
        return -1;

    Action action;
    int count;
    int is_null;
    int retcode = input_parse_buffer(read_buffer, &action, &count, &is_null);
    switch (retcode)
    {
    case PARSE_SUCCESS:
        input_execute_action(state, &action, count, is_null);
        input_read_buffer_flush(read_buffer, state->terminal_fd);
        break;
    case PARSE_INCOMPLETE:
        break;
    case PARSE_FAIL:
        input_read_buffer_flush(read_buffer, state->terminal_fd);
        break;
    }

    return 0;
}

int execute_command_mode(State *state)
{
    state->mode = NORMAL;
    state->refresh_command_pane = true;
    char *cmd_line = cmd_read_command_line(state->terminal_fd, ":");
    int retcode = cmd_parse_execute_command_line(state, cmd_line);
    state->cmd_errno = retcode;
    free(cmd_line);

    return 0;
}
