#ifndef SIGNALS_H
#define SIGNALS_H

int signals_register_sigwinch_handler(void);
int signals_register_sigtstp_handler(void);
int signals_register_sigcont_handler(void);

int signals_get_winch_flag(void);
int signals_get_tstp_flag(void);
int signals_get_cont_flag(void);
void signals_clear_flags(void);

void signals_terminal_stop(void);

#endif // SIGNALS_H
