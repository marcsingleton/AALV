#include <ctype.h>
#include <signal.h>
#include <stdbool.h>
#include <string.h>

#include "action.h"
#include "scroller.h"

// Private
static size_t get_page_ncols(FileState *active_file)
{
    if (!active_file->data.records.data)
        return 0;

    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t offset_i = scroller_get_offset_i(scroller);
    size_t offset_j = scroller_get_offset_j(scroller);
    unsigned int scroller_height = scroller_get_height(scroller);

    size_t max_index;
    if (scroller_height > active_file->data.records.len - offset_j) // Invariant: offset < len
        max_index = active_file->data.records.len;
    else
        max_index = offset_j + scroller_height;

    size_t ncols = 0;
    switch (scroller->active_pane_index)
    {
    case SCROLLER_HEADER_PANE:
        for (size_t record_index = offset_i; record_index < max_index; record_index++)
        {
            SeqRecord *record = active_file->data.records.data + record_index;
            size_t row_ncols = strlen(record->header);
            if (row_ncols > ncols)
                ncols = row_ncols;
        }
        break;
    case SCROLLER_SEQUENCE_PANE:
        for (size_t record_index = offset_i; record_index < max_index; record_index++)
        {
            SeqRecord *record = active_file->data.records.data + record_index;
            size_t row_ncols = record->len;
            if (row_ncols > ncols)
                ncols = row_ncols;
        }
    }

    return ncols;
}

static size_t get_row_ncols(FileState *active_file)
{
    if (!active_file->data.records.data)
        return 0;

    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t index_i = scroller_get_index_i(scroller);
    SeqRecord *record = active_file->data.records.data + index_i;

    size_t ncols = 0;
    switch (scroller->active_pane_index)
    {
    case SCROLLER_HEADER_PANE:
        ncols = strlen(record->header);
        break;
    case SCROLLER_SEQUENCE_PANE:
        ncols = record->len;
        break;
    }
    return ncols;
}

// Public
void action_move_up(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    if (count >= 0)
        scroller_move_up(scroller, active_file->data.records.len, count);
    else
        scroller_move_down(scroller, active_file->data.records.len, -count);
}

void action_move_down(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    if (count >= 0)
        scroller_move_down(scroller, active_file->data.records.len, count);
    else
        scroller_move_up(scroller, active_file->data.records.len, -count);
}

void action_move_right(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_row_ncols(active_file);
    if (count >= 0)
        scroller_move_right(scroller, active_file->data.records.len, ncols, count);
    else
        scroller_move_left(scroller, active_file->data.records.len, ncols, -count);
}

void action_move_left(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_row_ncols(active_file);
    if (count >= 0)
        scroller_move_left(scroller, active_file->data.records.len, ncols, count);
    else
        scroller_move_right(scroller, active_file->data.records.len, ncols, -count);
}

void action_move_page_up(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_up(scroller, active_file->data.records.len, PAGE_SIZE_FULL);
}

void action_move_half_page_up(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_up(scroller, active_file->data.records.len, PAGE_SIZE_HALF);
}

void action_move_page_down(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_down(scroller, active_file->data.records.len, PAGE_SIZE_FULL);
}

void action_move_half_page_down(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_down(scroller, active_file->data.records.len, PAGE_SIZE_HALF);
}

void action_move_page_right(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_page_ncols(active_file);
    scroller_move_page_right(scroller, active_file->data.records.len, ncols, PAGE_SIZE_FULL);
}

void action_move_half_page_right(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_page_ncols(active_file);
    scroller_move_page_right(scroller, active_file->data.records.len, ncols, PAGE_SIZE_HALF);
}

void action_move_page_left(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_left(scroller, active_file->data.records.len, PAGE_SIZE_FULL);
}

void action_move_half_page_left(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_page_left(scroller, active_file->data.records.len, PAGE_SIZE_HALF);
}

void action_move_first_column(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_first_column(scroller, active_file->data.records.len);
}

void action_move_middle_column(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_row_ncols(active_file);
    scroller_move_to_column(scroller, active_file->data.records.len, ncols, ncols / 2);
}

void action_move_last_column(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_row_ncols(active_file);
    scroller_move_last_column(scroller, active_file->data.records.len, ncols);
}

void action_move_to_column(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t ncols = get_row_ncols(active_file);

    if (active_file->layout.tick_offset > count)
        count = 0;
    else
        count = count - active_file->layout.tick_offset;

    scroller_move_to_column(scroller, active_file->data.records.len, ncols, count);
}

void action_move_first_non_gap_or_non_whitespace(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t index_i = scroller_get_index_i(scroller);
    SeqRecord *record = active_file->data.records.data + index_i;
    size_t ncols = get_row_ncols(active_file);

    size_t count;
    switch (scroller->active_pane_index)
    {
    case SCROLLER_HEADER_PANE:
    {
        for (count = 0; count < ncols; count++)
        {
            if (!isspace(record->header[count]))
                break;
        }
        break;
    }
    case SCROLLER_SEQUENCE_PANE:
    {
        Alphabet *alphabet = sequences_seq_type_to_alphabet(record->type);
        if (alphabet)
        {
            for (count = 0; count < ncols; count++)
                if (!sequences_sym_is_gap(alphabet, record->seq[count]))
                    break;
        }
        else
            count = 0;
        break;
    }
    }

    scroller_move_to_column(scroller, active_file->data.records.len, ncols, count);
}

void action_move_last_non_gap_or_non_whitespace(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;

    LinkedScroller *scroller = &active_file->layout.scroller;
    size_t index_i = scroller_get_index_i(scroller);
    SeqRecord *record = active_file->data.records.data + index_i;
    size_t ncols = get_row_ncols(active_file);

    size_t count;
    switch (scroller->active_pane_index)
    {
    case SCROLLER_HEADER_PANE:
    {
        count = (ncols > 0) ? ncols - 1 : 0;
        for (; 0 < count; count--)
        {
            if (!isspace(record->header[count]))
                break;
        }
        break;
    }
    case SCROLLER_SEQUENCE_PANE:
    {
        Alphabet *alphabet = sequences_seq_type_to_alphabet(record->type);
        if (alphabet)
        {
            count = (ncols > 0) ? ncols - 1 : 0;
            for (; 0 < count; count--)
                if (!sequences_sym_is_gap(alphabet, record->seq[count]))
                    break;
        }
        else
            count = 0;
        break;
    }
    }

    scroller_move_to_column(scroller, active_file->data.records.len, ncols, count);
}

void action_move_first_row(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_first_row(scroller, active_file->data.records.len);
}

void action_move_to_or_last_row(State *state, ActionArgs *action_args)
{
    int count = action_args->count;
    int is_null = action_args->is_null;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    if (is_null == 1)
        scroller_move_last_row(scroller, active_file->data.records.len);
    else
    {
        if (count <= 0) // Non-positive as row 1
            count = 1;
        count--; // 0-indexed

        scroller_move_to_row(scroller, active_file->data.records.len, count);
    }
}

void action_move_top_edge(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_top_edge(scroller, active_file->data.records.len);
}

void action_move_bottom_edge(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_bottom_edge(scroller, active_file->data.records.len);
}

void action_move_right_edge(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_right_edge(scroller, active_file->data.records.len);
}

void action_move_left_edge(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_left_edge(scroller, active_file->data.records.len);
}

void action_move_vertical_middle(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_vertical_middle(scroller, active_file->data.records.len);
}

void action_move_horizontal_middle(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_horizontal_middle(scroller, active_file->data.records.len);
}

void action_move_row_to_center(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_move_row_to_center(scroller, active_file->data.records.len);
}

void action_increase_header_sequence_divider(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_header_sequence_divider(state, active_file->layout.header_sequence_divider + 1);
}

void action_decrease_header_sequence_divider(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_header_sequence_divider(state, active_file->layout.header_sequence_divider - 1);
}

void action_increase_ruler_records_divider(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_ruler_records_divider(state, active_file->layout.ruler_records_divider + 1);
}

void action_decrease_ruler_records_divider(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_ruler_records_divider(state, active_file->layout.ruler_records_divider - 1);
}

void action_increase_tick_spacing(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_tick_spacing(state, active_file->layout.tick_spacing + 1);
}

void action_decrease_tick_spacing(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    state_set_tick_spacing(state, active_file->layout.tick_spacing - 1);
}

void action_enter_command_mode(State *state, ActionArgs *action_args)
{
    (void)action_args;
    state->mode = COMMAND;
    state->refresh_command_pane = true;
}

void action_set_header_pane_active(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_set_active_pane(scroller, SCROLLER_HEADER_PANE);
}

void action_set_sequence_pane_active(State *state, ActionArgs *action_args)
{
    (void)action_args;
    FileState *active_file = state->active_file;
    LinkedScroller *scroller = &active_file->layout.scroller;
    scroller_set_active_pane(scroller, SCROLLER_SEQUENCE_PANE);
}

void action_raise_sigtstp(State *state, ActionArgs *action_args)
{
    (void)state;
    (void)action_args;
    raise(SIGTSTP);
}
