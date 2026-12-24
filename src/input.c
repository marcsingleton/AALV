#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "input.h"
#include "terminal.h"

#define ESC 27

int input_read_key(Array *buffer, int fd)
{
    char c;
    int n = 0;
    if (read(fd, &c, 1) > 0)
    {
        if (array_append(buffer, &c) != 0)
            return -1;
        n++;
    }

    return n;
}

int input_parse_digits(Array *buffer, size_t *index, int *digits)
{
    if (!buffer || !index || !digits)
        return PARSE_FAIL;

    size_t new_index = *index;
    if (new_index >= buffer->len)
        return PARSE_INCOMPLETE;

    int new_digits = 0;
    char c = *(char *)array_get(buffer, new_index);
    if (!isdigit(c) || c == '0')
        return PARSE_FAIL;
    else
    {
        for (; new_index < buffer->len; new_index++)
        {
            c = *(char *)array_get(buffer, new_index);
            if (!isdigit(c))
                break;
            if (new_digits > (INT_MAX - (c - '0')) / 10)
                return PARSE_FAIL;
            new_digits = 10 * new_digits + (c - '0');
        }
    }

    *index = new_index;
    *digits = new_digits;

    return PARSE_SUCCESS;
}

int input_parse_count(Array *buffer, size_t *index, int *count, int *is_null)
{
    if (!buffer || !index || !count)
        return PARSE_FAIL;

    size_t new_index = *index;
    if (new_index >= buffer->len)
        return PARSE_INCOMPLETE;

    int sign;
    int digits;
    char c = *(char *)array_get(buffer, new_index);
    if (c == '+' || c == '-')
    {
        sign = (c == '+') ? 1 : -1;
        new_index++;
        int retcode = input_parse_digits(buffer, &new_index, &digits);
        switch (retcode)
        {
        case PARSE_SUCCESS:
            *is_null = 0;
            break;
        case PARSE_INCOMPLETE:
        case PARSE_FAIL:
            return retcode;
        }
    }
    else
    {
        sign = 1;
        int retcode = input_parse_digits(buffer, &new_index, &digits);
        switch (retcode)
        {
        case PARSE_SUCCESS:
            *is_null = 0;
            break;
        case PARSE_INCOMPLETE:
            return retcode;
        case PARSE_FAIL:
            digits = 1;
            *is_null = 1;
            break;
        }
    }

    *index = new_index;
    *count = sign * digits;

    return PARSE_SUCCESS;
}

int input_parse_action(Array *buffer, size_t *index, ActionFunction *action_fn)
{
    if (!buffer || !index || !action_fn)
        return PARSE_FAIL;

    size_t new_index = *index;
    if (new_index >= buffer->len)
        return PARSE_INCOMPLETE;

    ActionFunction new_action_fn;
    char c = *(char *)array_get(buffer, new_index);
    switch (c)
    {
    case ESC:
        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        switch (c)
        {
        case '[': // Expect escape sequence
            break;
        default:
            return PARSE_FAIL;
        }

        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        switch (c)
        {
        case 'A':
            new_action_fn = action_move_up;
            break;
        case 'B':
            new_action_fn = action_move_down;
            break;
        case 'C':
            new_action_fn = action_move_right;
            break;
        case 'D':
            new_action_fn = action_move_left;
            break;
        default:
            return PARSE_FAIL;
        }
        break;
    case 'k':
        new_action_fn = action_move_up;
        break;
    case 'j':
        new_action_fn = action_move_down;
        break;
    case 'l':
        new_action_fn = action_move_right;
        break;
    case 'h':
        new_action_fn = action_move_left;
        break;
    case CTRL('b'):
        new_action_fn = action_move_page_up;
        break;
    case CTRL('f'):
        new_action_fn = action_move_page_down;
        break;
    case CTRL('n'):
        new_action_fn = action_move_page_right;
        break;
    case CTRL('p'):
        new_action_fn = action_move_page_left;
        break;
    case CTRL('u'):
        new_action_fn = action_move_half_page_up;
        break;
    case CTRL('d'):
        new_action_fn = action_move_half_page_down;
        break;
    case CTRL('r'):
        new_action_fn = action_move_half_page_right;
        break;
    case CTRL('l'):
        new_action_fn = action_move_half_page_left;
        break;
    case '$':
        new_action_fn = action_move_last_column;
        break;
    case '0':
        new_action_fn = action_move_first_column;
        break;
    case '|':
        new_action_fn = action_move_to_column;
        break;
    case '^':
        new_action_fn = action_move_first_non_gap_or_non_whitespace;
        break;
    case 'g':
        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        switch (c)
        {
        case 'g':
            new_action_fn = action_move_first_row;
            break;
        case '_':
            new_action_fn = action_move_last_non_gap_or_non_whitespace;
            break;
        case '0':
            new_action_fn = action_move_left_edge;
            break;
        case 'm':
            new_action_fn = action_move_horizontal_middle;
            break;
        case 'M':
            new_action_fn = action_move_middle_column;
            break;
        case '$':
            new_action_fn = action_move_right_edge;
            break;
        default:
            return PARSE_FAIL;
        }
        break;
    case 'G':
        new_action_fn = action_move_to_or_last_row;
        break;
    case 'H':
        new_action_fn = action_move_top_edge;
        break;
    case 'M':
        new_action_fn = action_move_vertical_middle;
        break;
    case 'L':
        new_action_fn = action_move_bottom_edge;
        break;
    case 'z':
        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        switch (c)
        {
        case 'z':
            new_action_fn = action_move_row_to_center;
            break;
        default:
            return PARSE_FAIL;
        }
        break;
    case ']':
        new_action_fn = action_increase_header_sequence_divider;
        break;
    case '[':
        new_action_fn = action_decrease_header_sequence_divider;
        break;
    case '}':
        new_action_fn = action_increase_ruler_records_divider;
        break;
    case '{':
        new_action_fn = action_decrease_ruler_records_divider;
        break;
    case ')':
        new_action_fn = action_increase_tick_spacing;
        break;
    case '(':
        new_action_fn = action_decrease_tick_spacing;
        break;
    case ':':
        new_action_fn = action_enter_command_mode;
        break;
    case CTRL('w'):
        // A little inelegant, but it's only twice
        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        if (c != ESC)
            return PARSE_FAIL;

        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        if (c != '[')
            return PARSE_FAIL;

        if (++new_index >= buffer->len)
            return PARSE_INCOMPLETE;
        c = *(char *)array_get(buffer, new_index);
        switch (c)
        {
        case 'C':
            new_action_fn = action_set_sequence_pane_active;
            break;
        case 'D':
            new_action_fn = action_set_header_pane_active;
            break;
        default:
            return PARSE_FAIL;
        }
        break;
    case CTRL('Z'):
        new_action_fn = action_raise_sigtstp;
        break;
    default:
        return PARSE_FAIL;
    }

    *index = new_index;
    *action_fn = new_action_fn;

    return PARSE_SUCCESS;
}

int input_parse_count_action(Array *buffer, size_t *index, ActionFunction *action_fn, ActionArgs *action_args)
{
    int retcode;

    retcode = input_parse_count(buffer, index, &action_args->count, &action_args->is_null);
    switch (retcode)
    {
    case PARSE_SUCCESS:
        break;
    case PARSE_INCOMPLETE:
    case PARSE_FAIL:
        return retcode;
    }

    retcode = input_parse_action(buffer, index, action_fn);

    return retcode;
}

int input_parse_buffer(Array *buffer, ActionFunction *action_fn, ActionArgs *action_args)
{
    size_t index = 0;

    int retcode = input_parse_count_action(buffer, &index, action_fn, action_args);
    switch (retcode)
    {
    case PARSE_SUCCESS:
        return PARSE_SUCCESS;
    case PARSE_INCOMPLETE:
    case PARSE_FAIL:
        break;
    }

    return retcode;
}

int input_execute_action(State *state, ActionFunction *action_fn, ActionArgs *action_args)
{
    (*action_fn)(state, action_args);
    return 0;
}

void input_write_buffer_flush(Array *write_buffer, int fd)
{
    write(fd, write_buffer->data, write_buffer->len);
    write_buffer->len = 0;
}

void input_read_buffer_flush(Array *read_buffer, int fd)
{
    terminal_flush_input(fd);
    read_buffer->len = 0;
}
