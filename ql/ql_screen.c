/* QDOS console adapter for UMoria. SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <qdos.h>
#include <sys/qlib.h>
#include <unistd.h>

#include "config.h"
#include "constant.h"
#include "ql_screen.h"

/* C68 uses this console for all three standard streams on a normal launch. */
char _conname[] = "con_496x250a8x3";
void (*_consetup)(chanid_t, WINDOWDEF_t *) = NULL;

enum {
  SCREEN_WAIT = 2, INPUT_WAIT = 10,
  CELL_WIDTH = 6, CELL_HEIGHT = 10,
  WINDOW_X = 8, WINDOW_Y = 3,
  BASE_WIDTH = 496, BASE_HEIGHT = 250,
  BASE_CELLS = QL_BASE_ROWS * QL_BASE_COLS
};

static WINDOW screen, saved, physical;
WINDOW *stdscr = &screen;
WINDOW *curscr = &physical;
int ql_screen_rows = QL_BASE_ROWS, ql_screen_cols = QL_BASE_COLS;
static unsigned char base_cells[3 * BASE_CELLS];
static unsigned char *expanded_cells;
static size_t cell_count = BASE_CELLS;
static chanid_t console;
static int opened, own_console, redraw_pending;

/* The console driver validates the window against the guest's display limits.
   Offset the probe to leave the same outer margins as the standard window. */
static int fit_window(unsigned short *extent, int increment, int maximum,
                      QLRECT_t *window)
{
  int low = 0;
  int high = maximum;
  int base = *extent;
  while (low < high) {
    int middle = low + (high - low + 1) / 2;
    int result;
    *extent = base + increment * middle;
    result = sd_wdef(console, SCREEN_WAIT, 0, 0, window);
    if (result == ERR_OR)
      high = middle - 1;
    else if (result < 0)
      return 0;
    else
      low = middle;
  }
  return low;
}

static int set_window(void)
{
  QLRECT_t window = {BASE_WIDTH, BASE_HEIGHT, WINDOW_X * 2, WINDOW_Y * 2};
  int cols = QL_BASE_COLS + fit_window(&window.q_width, CELL_WIDTH,
                                     MAX_WIDTH - SCREEN_WIDTH, &window);
  int rows;
  window.q_width = BASE_WIDTH;
  rows = QL_BASE_ROWS + fit_window(&window.q_height, CELL_HEIGHT,
                                 MAX_HEIGHT - SCREEN_HEIGHT, &window);
  if (cols > QL_BASE_COLS || rows > QL_BASE_ROWS)
    expanded_cells = malloc((size_t)cols * rows * 3);
  if (expanded_cells) {
    window.q_width = BASE_WIDTH + (cols - QL_BASE_COLS) * CELL_WIDTH;
    window.q_height = BASE_HEIGHT + (rows - QL_BASE_ROWS) * CELL_HEIGHT;
    window.q_x = WINDOW_X;
    window.q_y = WINDOW_Y;
    if (sd_wdef(console, SCREEN_WAIT, 0, 0, &window) >= 0) {
      ql_screen_cols = cols;
      ql_screen_rows = rows;
      cell_count = (size_t)cols * rows;
      return 0;
    }
    free(expanded_cells);
    expanded_cells = NULL;
  }
  window.q_width = BASE_WIDTH;
  window.q_height = BASE_HEIGHT;
  window.q_x = WINDOW_X;
  window.q_y = WINDOW_Y;
  return sd_wdef(console, SCREEN_WAIT, 0, 0, &window);
}

int ql_screen_open(void)
{
  QLRECT_t chars;
  /* Reuse the job's startup console. A redirected stream needs its own CON. */
  console = getchid(STDIN_FILENO);
  own_console = console < 0 || console != getchid(STDOUT_FILENO)
    || !isatty(STDIN_FILENO);
  if (own_console)
    console = io_open(_conname, 0);
  if (console < 0)
    return -1;
  if (set_window() < 0
      || sd_setsz(console, SCREEN_WAIT, 0, 0) < 0
      || sd_chenq(console, SCREEN_WAIT, &chars) < 0
      || chars.q_width < ql_screen_cols || chars.q_height < ql_screen_rows
      || sd_setpa(console, SCREEN_WAIT, 0) < 0
      || sd_setst(console, SCREEN_WAIT, 0) < 0
      || sd_setin(console, SCREEN_WAIT, 7) < 0) {
    opened = 1;
    ql_screen_close();
    return -1;
  }
  screen.cells = expanded_cells ? expanded_cells : base_cells;
  saved.cells = screen.cells + cell_count;
  physical.cells = saved.cells + cell_count;
  _endmsg = NULL;
  opened = 1;
  clear();
  redraw_pending = sd_clear(console, SCREEN_WAIT) < 0;
  memset(physical.cells, redraw_pending ? 0 : ' ', cell_count);
  return 0;
}

void ql_screen_close(void)
{
  if (!opened)
    return;
  sd_curs(console, SCREEN_WAIT);
  if (own_console)
    io_close(console);
  free(expanded_cells);
  expanded_cells = NULL;
  ql_screen_rows = QL_BASE_ROWS;
  ql_screen_cols = QL_BASE_COLS;
  cell_count = BASE_CELLS;
  opened = 0;
}

void ql_screen_bell(void)
{
  io_sbyte(console, SCREEN_WAIT, '\a');
}

WINDOW *ql_screen_buffer(void) { return &saved; }

int move(int row, int col)
{
  if (row < 0 || row >= ql_screen_rows || col < 0 || col >= ql_screen_cols)
    return ERR;
  screen.row = row;
  screen.col = col;
  return 0;
}

int addch(int ch)
{
  if (screen.col < ql_screen_cols)
    screen.cells[(size_t)screen.row * ql_screen_cols + screen.col++] = (ch & 0x7f) >= 32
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
  while (*text && screen.col < ql_screen_cols)
    addch(*text++);
  return 0;
}

void clear(void)
{
  memset(screen.cells, ' ', cell_count);
  move(0, 0);
}

void clrtoeol(void)
{
  memset(screen.cells + (size_t)screen.row * ql_screen_cols + screen.col,
         ' ', ql_screen_cols - screen.col);
}

void clrtobot(void)
{
  clrtoeol();
  memset(screen.cells + (size_t)(screen.row + 1) * ql_screen_cols, ' ',
         (size_t)(ql_screen_rows - screen.row - 1) * ql_screen_cols);
}

void refresh(void)
{
  int row;
  if (!opened)
    return;
  redraw_pending = 1;
  for (row = 0; row < ql_screen_rows; row++) {
    int first = 0;
    int last = ql_screen_cols - 1;
    int written;
    unsigned char *line = screen.cells + (size_t)row * ql_screen_cols;
    unsigned char *shown = physical.cells + (size_t)row * ql_screen_cols;
    while (first < ql_screen_cols && line[first] == shown[first])
      first++;
    if (first == ql_screen_cols)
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
                         screen.col < ql_screen_cols ? screen.col : ql_screen_cols - 1,
                         screen.row) < 0;
}

void wrefresh(WINDOW *target)
{
  if (target == curscr)
    memset(physical.cells, 0, cell_count);
  refresh();
}

void overwrite(const WINDOW *source, WINDOW *destination)
{
  memcpy(destination->cells, source->cells, cell_count);
  destination->row = source->row;
  destination->col = source->col;
}

void touchwin(WINDOW *target)
{
  if (target == stdscr)
    memset(physical.cells, 0, cell_count);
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
