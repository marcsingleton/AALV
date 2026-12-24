#ifndef INPUT_H
#define INPUT_H

#include "array.h"
#include "action.h"
#include "state.h"

/*
 * Reading and parsing normal mode input
 *
 * The parser follows the following grammar:
 *   BUFFER = [COUNT] ACTION
 *   COUNT = SIGN DIGITS | DIGITS
 *   SIGN = "+" | "-"
 *   DIGITS = "0" | 1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9"
 */

enum ParseResult
{
    PARSE_SUCCESS = 0,
    PARSE_INCOMPLETE,
    PARSE_FAIL
};

int input_read_key(Array *buffer, int fd);
int input_parse_digits(Array *buffer, size_t *index, int *count);
int input_parse_count(Array *buffer, size_t *index, int *count, int *is_null);
int input_parse_action(Array *buffer, size_t *index, ActionFunction *action_fn);
int input_parse_buffer(Array *buffer, ActionFunction *action_fn, ActionArgs *action_arg);
int input_execute_action(State *state, ActionFunction *action_fn, ActionArgs *action_arg);
void input_write_buffer_flush(Array *write_buffer, int fd);
void input_read_buffer_flush(Array *read_buffer, int fd);

#endif // INPUT_H
