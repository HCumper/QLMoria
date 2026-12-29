/* QDOS console adapter for UMoria. SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include <qdos.h>
#include <sys/qlib.h>
#include <unistd.h>

#include "ql_screen.h"

/* C68 uses this console for all three standard streams on a normal launch. */
char _conname[] = "con_496x250a8x3";
void (*_consetup)(chanid_t, WINDOWDEF_t *) = NULL;

enum { SCREEN_WAIT = 2, INPUT_WAIT = 10 };

static WINDOW screen, saved, physical;
WINDOW *stdscr = &screen;
WINDOW *curscr = &physical;
static chanid_t console;
static int opened, own_console, redraw_pending;

int ql_screen_open(void)
{
  /* Reuse the job's startup console. A redirected stream needs its own CON. */
  console = getchid(STDIN_FILENO);
  own_console = console < 0 || console != getchid(STDOUT_FILENO)
    || !isatty(STDIN_FILENO);
  if (own_console)
    console = io_open(_conname, 0);
  if (console < 0)
    return -1;
  if (sd_setsz(console, SCREEN_WAIT, 0, 0) < 0
      || sd_setpa(console, SCREEN_WAIT, 0) < 0
      || sd_setst(console, SCREEN_WAIT, 0) < 0
      || sd_setin(console, SCREEN_WAIT, 7) < 0) {
    if (own_console)
      io_close(console);
    return -1;
  }
  _endmsg = NULL;
  opened = 1;
  clear();
  redraw_pending = sd_clear(console, SCREEN_WAIT) < 0;
  memset(physical.cells, redraw_pending ? 0 : ' ', sizeof physical.cells);
  return 0;
}

void ql_screen_close(void)
{
  if (!opened)
    return;
  sd_curs(console, SCREEN_WAIT);
  if (own_console)
    io_close(console);
  opened = 0;
}

void ql_screen_bell(void)
{
  io_sbyte(console, SCREEN_WAIT, '\a');
}

WINDOW *ql_screen_buffer(void) { return &saved; }

int move(int row, int col)
{
  if (row < 0 || row >= LINES || col < 0 || col >= COLS)
    return ERR;
  screen.row = row;
  screen.col = col;
  return 0;
}

int addch(int ch)
{
  if (screen.col < COLS)
    screen.cells[screen.row][screen.col++] = (ch & 0x7f) >= 32
      ? (ch & 0x7f) : ' ';
  return 0;
}

int mvaddch(int row, int col, int ch)
{
  return move(row, col) == ERR ? ERR : addch(ch);
}

int mvaddstr(int row, int col, const char *text)
{
  if (move(row, col) == ERR)
    return ERR;
  return addstr(text);
}

int addstr(const char *text)
{
  while (*text && screen.col < COLS)
    addch(*text++);
  return 0;
}

void clear(void)
{
  memset(screen.cells, ' ', sizeof screen.cells);
  move(0, 0);
}

void clrtoeol(void)
{
  memset(screen.cells[screen.row] + screen.col, ' ', COLS - screen.col);
}

void clrtobot(void)
{
  int row;
  clrtoeol();
  for (row = screen.row + 1; row < LINES; row++)
    memset(screen.cells[row], ' ', COLS);
}

void refresh(void)
{
  int row;
  if (!opened)
    return;
  redraw_pending = 1;
  for (row = 0; row < LINES; row++) {
    int first = 0;
    int last = COLS - 1;
    int written;
    unsigned char *line = screen.cells[row];
    unsigned char *shown = physical.cells[row];
    while (first < COLS && line[first] == shown[first])
      first++;
    if (first == COLS)
      continue;
    while (line[last] == shown[last])
      last--;
    if (sd_pos(console, SCREEN_WAIT, first, row) < 0)
      return;
    written = io_sstrg(console, SCREEN_WAIT, line + first, last - first + 1);
    if (written > 0)
      memcpy(shown + first, line + first, written);
    if (written != last - first + 1)
      return;
  }
  redraw_pending = sd_pos(console, SCREEN_WAIT,
                         screen.col < COLS ? screen.col : COLS - 1, screen.row) < 0;
}

void wrefresh(WINDOW *target)
{
  if (target == curscr)
    memset(physical.cells, 0, sizeof physical.cells);
  refresh();
}

void overwrite(const WINDOW *source, WINDOW *destination)
{
  *destination = *source;
}

void touchwin(WINDOW *target)
{
  if (target == stdscr)
    memset(physical.cells, 0, sizeof physical.cells);
}

int getch(void)
{
  char key;
  int result;
  int cursor_ready = 0;
  do {
    if (redraw_pending) {
      sd_curs(console, SCREEN_WAIT);
      refresh();
      cursor_ready = 0;
    }
    if (!cursor_ready)
      cursor_ready = sd_cure(console, SCREEN_WAIT) >= 0;
    result = io_fbyte(console, INPUT_WAIT, &key);
  } while (result == ERR_NC);
  sd_curs(console, SCREEN_WAIT);
  if (result < 0)
    return EOF;
  switch ((unsigned char) key) {
    case 13: return '\n';
    case 192: return '4';
    case 200: return '6';
    case 208: return '8';
    case 216: return '2';
    case 194: return 127;
    default: return (unsigned char) key;
  }
}

int check_input(int microsec)
{
  char key;
  /* QDOS schedules in 20 ms ticks. A zero timeout only checks the queue. */
  return io_fbyte(console, microsec > 0 ? 1 : 0, &key) >= 0;
}
