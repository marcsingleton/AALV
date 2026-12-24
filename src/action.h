#ifndef ACTION_H
#define ACTION_H

/*
 * Action implementations
 *
 * Functions in this module may modify the global State variable. They should refrain from displaying any changes and
 * should instead mark panes to be refreshed as necessary.
 *
 * Actions receive parsed input through ActionArgs. Each function should interpret its count and is_null fields as
 * appropriate.
 */

#include "state.h"

typedef struct ActionArgs
{
    int count;
    int is_null;
} ActionArgs;

typedef void (*ActionFunction)(State *, ActionArgs *);

void action_move_up(State *state, ActionArgs *action_args);
void action_move_down(State *state, ActionArgs *action_args);
void action_move_right(State *state, ActionArgs *action_args);
void action_move_left(State *state, ActionArgs *action_args);
void action_move_page_up(State *state, ActionArgs *action_args);
void action_move_half_page_up(State *state, ActionArgs *action_args);
void action_move_page_down(State *state, ActionArgs *action_args);
void action_move_half_page_down(State *state, ActionArgs *action_args);
void action_move_page_right(State *state, ActionArgs *action_args);
void action_move_half_page_right(State *state, ActionArgs *action_args);
void action_move_page_left(State *state, ActionArgs *action_args);
void action_move_half_page_left(State *state, ActionArgs *action_args);
void action_move_first_column(State *state, ActionArgs *action_args);
void action_move_middle_column(State *state, ActionArgs *action_args);
void action_move_last_column(State *state, ActionArgs *action_args);
void action_move_to_column(State *state, ActionArgs *action_args);
void action_move_first_non_gap_or_non_whitespace(State *state, ActionArgs *action_args);
void action_move_last_non_gap_or_non_whitespace(State *state, ActionArgs *action_args);
void action_move_first_row(State *state, ActionArgs *action_args);
void action_move_to_or_last_row(State *state, ActionArgs *action_args);
void action_move_top_edge(State *state, ActionArgs *action_args);
void action_move_bottom_edge(State *state, ActionArgs *action_args);
void action_move_right_edge(State *state, ActionArgs *action_args);
void action_move_left_edge(State *state, ActionArgs *action_args);
void action_move_vertical_middle(State *state, ActionArgs *action_args);
void action_move_horizontal_middle(State *state, ActionArgs *action_args);
void action_move_row_to_center(State *state, ActionArgs *action_args);
void action_increase_header_sequence_divider(State *state, ActionArgs *action_args);
void action_decrease_header_sequence_divider(State *state, ActionArgs *action_args);
void action_increase_ruler_records_divider(State *state, ActionArgs *action_args);
void action_decrease_ruler_records_divider(State *state, ActionArgs *action_args);
void action_increase_tick_spacing(State *state, ActionArgs *action_args);
void action_decrease_tick_spacing(State *state, ActionArgs *action_args);
void action_enter_command_mode(State *state, ActionArgs *action_args);
void action_set_header_pane_active(State *state, ActionArgs *action_args);
void action_set_sequence_pane_active(State *state, ActionArgs *action_args);
void action_raise_sigtstp(State *state, ActionArgs *action_args);

#endif // ACTION_H
