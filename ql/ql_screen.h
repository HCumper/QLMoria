#ifndef UMORIA_QL_SCREEN_H
#define UMORIA_QL_SCREEN_H

#define LINES 24
#define COLS 80
#define ERR (-1)

typedef struct {
  unsigned char cells[LINES][COLS];
  int row, col;
} WINDOW;

extern WINDOW *stdscr;
extern WINDOW *curscr;

int ql_screen_open(void);
void ql_screen_close(void);
void ql_screen_bell(void);
WINDOW *ql_screen_buffer(void);
int move(int row, int col);
int addch(int ch);
int addstr(const char *text);
int mvaddch(int row, int col, int ch);
int mvaddstr(int row, int col, const char *text);
void clear(void);
void clrtoeol(void);
void clrtobot(void);
void refresh(void);
void wrefresh(WINDOW *screen);
void overwrite(const WINDOW *source, WINDOW *destination);
void touchwin(WINDOW *screen);
int getch(void);

#define getyx(screen, y, x) ((y) = (screen)->row, (x) = (screen)->col)

#endif
