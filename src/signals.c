#include <signal.h>
#include <stddef.h>

#include "signals.h"

// Private
static volatile sig_atomic_t winch_flag;
static volatile sig_atomic_t tstp_flag;
static volatile sig_atomic_t cont_flag;

static void handle_sigwinch(int signum)
{
    (void)signum;
    winch_flag = 1;
}

static void handle_sigtstp(int signum)
{
    (void)signum;
    tstp_flag = 1;
}

static void handle_sigcont(int signum)
{
    (void)signum;
    cont_flag = 1;
}

int signals_register_sigwinch_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = handle_sigwinch;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGWINCH, &sa, NULL);
}

int signals_register_sigtstp_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGCONT);
    sa.sa_handler = handle_sigtstp;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGTSTP, &sa, NULL);
}

int signals_register_sigcont_handler(void)
{
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGTSTP);
    sa.sa_handler = handle_sigcont;
    sa.sa_flags = 0; // No SA_RESTART--blocking read calls will return
    return sigaction(SIGCONT, &sa, NULL);
}

// Public
int signals_get_winch_flag(void)
{
    return winch_flag;
}

int signals_get_tstp_flag(void)
{
    return tstp_flag;
}

int signals_get_cont_flag(void)
{
    return cont_flag;
}

void signals_clear_flags(void)
{
    winch_flag = 0;
    tstp_flag = 0;
    cont_flag = 0;
}

void signals_terminal_stop(void)
{
    // Reset SIGTSTP to default
    struct sigaction sa;
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa, NULL);

    raise(SIGTSTP); // Re-raise to stop process
}