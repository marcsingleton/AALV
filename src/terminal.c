#include <limits.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "terminal.h"

#define UINT_STR_MAX 3 * sizeof(UINT_MAX)

int terminal_get_termios(int fd, struct termios *termios_p)
{
    return tcgetattr(fd, termios_p);
}

int terminal_get_window_size(int fd, unsigned int *rows, unsigned int *cols)
{
    struct winsize ws;
    if (ioctl(fd, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0)
        return -1;
    else
    {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
        return 0;
    }
}

int terminal_enable_raw_mode(int fd, struct termios *restore_termiso)
{
    if (restore_termiso && terminal_get_termios(fd, restore_termiso) != 0)
        return -1;
    struct termios raw_termios = *restore_termiso; // Copy current settings to raw;
    cfmakeraw(&raw_termios);
    return tcsetattr(fd, TCSAFLUSH, &raw_termios);
}

int terminal_disable_raw_mode(int fd, struct termios *restore_termiso)
{
    return tcsetattr(fd, TCSAFLUSH, restore_termiso);
}

int terminal_set_blocking_read(int fd)
{
    struct termios termios;
    if (tcgetattr(fd, &termios) == -1)
        return -1;
    termios.c_cc[VMIN] = 1;
    termios.c_cc[VTIME] = 0;
    return tcsetattr(fd, TCSAFLUSH, &termios);
}

int terminal_set_nonblocking_read(int fd)
{
    struct termios termios;
    if (tcgetattr(fd, &termios) == -1)
        return -1;
    termios.c_cc[VMIN] = 0;
    termios.c_cc[VTIME] = 0;
    return tcsetattr(fd, TCSAFLUSH, &termios);
}

int terminal_flush_input(int fd)
{
    return tcflush(fd, TCIFLUSH);
}

int terminal_flush_output(int fd)
{
    return tcflush(fd, TCOFLUSH);
}

void terminal_use_alternate_buffer(int fd)
{
    char s[] = "\x1b[?1049h";
    write(fd, s, sizeof(s) - 1);
}

void terminal_use_normal_buffer(int fd)
{
    char s[] = "\x1b[?1049l";
    write(fd, s, sizeof(s) - 1);
}

void terminal_cursor_up(Array *buffer)
{
    char s[] = "\x1b[A";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_down(Array *buffer)
{
    char s[] = "\x1b[B";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_right(Array *buffer)
{
    char s[] = "\x1b[C";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_left(Array *buffer)
{
    char s[] = "\x1b[D";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_origin(Array *buffer)
{
    char s[] = "\x1b[1;1H";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_ij(Array *buffer, const unsigned int i, const unsigned int j)
{
    char s[4 + 2 * UINT_STR_MAX + 1]; // 4 template, 2 UINTS, and 1 null
    int len = sprintf(s, "\x1b[%d;%dH", i, j);
    array_extend(buffer, s, len);
}

void terminal_cursor_hide(Array *buffer)
{
    char s[] = "\x1b[?25l";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_cursor_show(Array *buffer)
{
    char s[] = "\x1b[?25h";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_clear_screen(Array *buffer)
{
    char s[] = "\x1b[2J";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_clear_line(Array *buffer)
{
    char s[] = "\x1b[2K";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_clear_line_left(Array *buffer)
{
    char s[] = "\x1b[1K";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_clear_line_right(Array *buffer)
{
    char s[] = "\x1b[0K";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_set_foreground_color_4bit(Array *buffer, Color4Bit color)
{
    char s[7];
    int len = sprintf(s, "\x1b[%dm", color);
    array_extend(buffer, s, len);
}

void terminal_set_background_color_4bit(Array *buffer, Color4Bit color)
{
    char s[7];
    int len = sprintf(s, "\x1b[%dm", color);
    array_extend(buffer, s, len);
}

void terminal_set_color_4bit(Array *buffer, Color4Bit fg_color, Color4Bit bg_color)
{
    char s[11];
    int len = sprintf(s, "\x1b[%d;%dm", fg_color, bg_color);
    array_extend(buffer, s, len);
}

void terminal_set_foreground_color_8bit(Array *buffer, Color8Bit color)
{
    char s[12];
    int len = sprintf(s, "\x1b[38;5;%dm", color);
    array_extend(buffer, s, len);
}

void terminal_set_background_color_8bit(Array *buffer, Color8Bit color)
{
    char s[12];
    int len = sprintf(s, "\x1b[48;5;%dm", color);
    array_extend(buffer, s, len);
}

void terminal_set_color_8bit(Array *buffer, Color8Bit fg_color, Color8Bit bg_color)
{
    char s[21];
    int len = sprintf(s, "\x1b[38;5;%d;48;5;%dm", fg_color, bg_color);
    array_extend(buffer, s, len);
}

void terminal_set_foreground_color_default(Array *buffer)
{
    char s[] = "\x1b[39m";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_set_background_color_default(Array *buffer)
{
    char s[] = "\x1b[49m";
    array_extend(buffer, s, sizeof(s) - 1);
}

void terminal_set_color_default(Array *buffer)
{
    char s[] = "\x1b[39;49m";
    array_extend(buffer, s, sizeof(s) - 1);
}
