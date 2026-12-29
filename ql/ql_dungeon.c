/* The QL display can show beyond UMoria's logical gameplay panel. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "config.h"
#include "constant.h"
#include "types.h"
#include "externs.h"
#include "ql_dungeon.h"
#include "ql_screen.h"

enum { MAP_LEFT = 13, MAP_TOP = 1 };
static int top, left, height, width;

static int view_origin(int panel_start, int panel_size, int view_size, int level_size)
{
  int start = panel_start - (view_size - panel_size) / 2;
  if (start < 0)
    return 0;
  if (start > level_size - view_size)
    return level_size - view_size;
  return start;
}

int ql_dungeon_position(int *row, int *col)
{
  *row -= top;
  *col -= left;
  if (*row < 0 || *row >= height || *col < 0 || *col >= width)
    return 0;
  *row += MAP_TOP;
  *col += MAP_LEFT;
  return 1;
}

void ql_draw_dungeon(int full)
{
  int row, col;
  if (full) {
    height = ql_screen_rows - MAP_TOP - 1;
    width = ql_screen_cols - MAP_LEFT - 1;
    if (height > cur_height)
      height = cur_height;
    if (width > cur_width)
      width = cur_width;
    top = view_origin(panel_row_min, SCREEN_HEIGHT, height, cur_height);
    left = view_origin(panel_col_min, SCREEN_WIDTH, width, cur_width);
    for (row = MAP_TOP; row < ql_screen_rows - 1; row++)
      erase_line(row, MAP_LEFT);
  }
  for (row = top; row < top + height; row++)
    for (col = left; col < left + width; col++) {
      int inside_panel = panel_contains(row, col);
      if (full || !inside_panel) {
        /* Only the original panel consumes the game's hallucination RNG. */
        int symbol = !inside_panel && py.flags.image ? ' ' : loc_symbol(row, col);
        mvaddch(row - top + MAP_TOP, col - left + MAP_LEFT, symbol);
      }
    }
}
