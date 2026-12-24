#include <pebble.h>

// Orange Pixel: a blocky pixel watchface. See agent.md for the full design spec.

// ---- Palette ---------------------------------------------------------------

#define COLOR_BG      GColorBlack
#define COLOR_ORANGE  COLOR_FALLBACK(GColorOrange, GColorWhite)
#define COLOR_GREY    COLOR_FALLBACK(GColorLightGray, GColorWhite)

// ---- Glyphs ----------------------------------------------------------------

// Big digits: 7 rows, 5 cells wide (the 1 is 3 wide).
static const char BIG_DIGITS[10][7][6] = {
  { "#####", "#...#", "#...#", "#.#.#", "#...#", "#...#", "#####" }, // 0
  { ".#.",   "##.",   ".#.",   ".#.",   ".#.",   ".#.",   "###"   }, // 1
  { "#####", "#...#", "....#", "#####", "#....", "#...#", "#####" }, // 2
  { ".###.", "#...#", "....#", "..###", "....#", "#...#", ".###." }, // 3
  { "...##", "..#.#", ".#..#", "#...#", "#####", "....#", "....#" }, // 4
  { "#####", "#...#", "#....", "#####", "....#", "#...#", "#####" }, // 5
  { "#####", "#...#", "#....", "#####", "#...#", "#...#", "#####" }, // 6
  { "#####", "#...#", "....#", "...#.", "..#..", ".#...", "###.." }, // 7
  { "#####", "#...#", "#...#", "#####", "#...#", "#...#", "#####" }, // 8
  { "#####", "#...#", "#...#", "#####", "....#", "#...#", "#####" }, // 9
};

#define BIG_ROWS   7
#define BIG_WIDTH  5
#define SMALL_ROWS 5

typedef struct {
  char ch;
  char rows[SMALL_ROWS][6];
} SmallGlyph;

// Small font: 5 rows. Only the characters the date line uses.
static const SmallGlyph SMALL_GLYPHS[] = {
  { '0', { "####", "#..#", "#..#", "#..#", "####" } }, // plus centred dot
  { '1', { ".#.",  "##.",  ".#.",  ".#.",  "###"  } },
  { '2', { "####", "...#", "####", "#...", "####" } },
  { '3', { "####", "...#", ".###", "...#", "####" } },
  { '4', { "..##", ".#.#", "#..#", "####", "...#" } },
  { '5', { "####", "#...", "####", "...#", "####" } },
  { '6', { "####", "#...", "####", "#..#", "####" } },
  { '7', { "####", "...#", "..#.", ".#..", "##.." } },
  { '8', { "####", "#..#", "####", "#..#", "####" } },
  { '9', { "####", "#..#", "####", "...#", "####" } },
  { 'A', { "####", "#..#", "####", "#..#", "#..#" } },
  { 'D', { "###.", "#..#", "#..#", "#..#", "###." } },
  { 'E', { "####", "#...", "####", "#...", "####" } },
  { 'F', { "####", "#...", "####", "#...", "#..." } },
  { 'H', { "#..#", "#..#", "####", "#..#", "#..#" } },
  { 'I', { "###",  ".#.",  ".#.",  ".#.",  "###"  } },
  { 'M', { "#...#", "##.##", "#.#.#", "#...#", "#...#" } },
  { 'N', { "####", "#..#", "#..#", "#..#", "#..#" } },
  { 'O', { "####", "#..#", "#..#", "#..#", "####" } },
  { 'R', { "###.", "#..#", "###.", "#..#", "#..#" } },
  { 'S', { "####", "#...", "####", "...#", "####" } },
  { 'T', { "#####", "..#..", "..#..", "..#..", "..#.." } },
  { 'U', { "#..#", "#..#", "#..#", "#..#", "####" } },
  { 'W', { "#...#", "#...#", "#.#.#", "##.##", "#...#" } },
};

// Indexed by tm_wday (0 = Sunday).
static const char *const WEEKDAYS[7] = {
  "SUN", "MON", "TUE", "WED", "THUR", "FRI", "SAT"
};

static const SmallGlyph *prv_small_glyph(char ch) {
  for (size_t i = 0; i < ARRAY_LENGTH(SMALL_GLYPHS); i++) {
    if (SMALL_GLYPHS[i].ch == ch) {
      return &SMALL_GLYPHS[i];
    }
  }
  return NULL;
}

// Draws a bitmap whose rows are '#'/'.' strings, filling each run of '#' with
// one rect. `stride` is the distance in chars from one row to the next.
static void prv_draw_rows(GContext *ctx, const char *rows, int nrows, int stride,
                          int x0, int y0, int cell) {
  for (int r = 0; r < nrows; r++) {
    const char *row = rows + r * stride;
    int c = 0;
    while (row[c]) {
      if (row[c] != '#') {
        c++;
        continue;
      }
      int start = c;
      while (row[c] == '#') {
        c++;
      }
      graphics_fill_rect(ctx, GRect(x0 + start * cell, y0 + r * cell,
                                    (c - start) * cell, cell), 0, GCornerNone);
    }
  }
}

// ---- Layout ----------------------------------------------------------------

typedef struct {
  int cell;        // big cell, c
  int small;       // small cell, p
  int col_gap;     // between the two digit columns
  int row_gap;     // between the hour row and the minute row
  int date_gap;    // between the minute row and the date line
  int letter_gap;  // between small glyphs
  int word_gap;    // between the date number and the weekday
  int width;       // whole block
  int height;
} Layout;

static Layout prv_layout_for_cell(int c) {
  Layout l;
  l.cell = c;
  l.small = (2 * c + 3) / 7;
  if (l.small < 1) {
    l.small = 1;
  }
  l.col_gap = 2 * c - 2;
  l.row_gap = 2 * c;
  l.date_gap = 3 * c - 2;
  l.letter_gap = l.small + l.small / 2;
  l.word_gap = 5 * l.small;
  l.width = 2 * BIG_WIDTH * c + l.col_gap;
  l.height = 2 * BIG_ROWS * c + l.row_gap + l.date_gap + SMALL_ROWS * l.small;
  return l;
}

// The block keeps at least one big cell clear of the screen edge.
static bool prv_layout_fits(const Layout *l, GSize size) {
  if (PBL_IF_ROUND_ELSE(true, false)) {
    int r = (size.w < size.h ? size.w : size.h) / 2 - l->cell;
    int hx = (l->width + 1) / 2;
    int hy = (l->height + 1) / 2;
    return hx * hx + hy * hy <= r * r;
  }
  return l->width <= size.w - 2 * l->cell &&
         l->height <= size.h - 2 * l->cell;
}

static Layout prv_layout_for(GSize size) {
  for (int c = 24; c > 2; c--) {
    Layout l = prv_layout_for_cell(c);
    if (prv_layout_fits(&l, size)) {
      return l;
    }
  }
  return prv_layout_for_cell(2);
}

// ---- Drawing ---------------------------------------------------------------

typedef enum { ALIGN_LEFT, ALIGN_RIGHT } Align;

static void prv_draw_big_digit(GContext *ctx, int digit, int box_x, int y,
                               int cell, Align align) {
  const char *rows = BIG_DIGITS[digit][0];
  int glyph_w = (int)strlen(rows);
  int x = box_x + (align == ALIGN_RIGHT ? (BIG_WIDTH - glyph_w) * cell : 0);
  prv_draw_rows(ctx, rows, BIG_ROWS, sizeof(BIG_DIGITS[0][0]), x, y, cell);
}

static void prv_draw_big_pair(GContext *ctx, int value, int x, int y,
                              const Layout *l) {
  int box = BIG_WIDTH * l->cell;
  // The left column sits one cell lower than the right, as in the preview.
  // The date line stays below it, so the block's height is unchanged.
  prv_draw_big_digit(ctx, value / 10, x, y + l->cell, l->cell, ALIGN_RIGHT);
  prv_draw_big_digit(ctx, value % 10, x + box + l->col_gap, y, l->cell,
                     ALIGN_LEFT);
}

static int prv_small_text_width(const char *text, const Layout *l) {
  int w = 0;
  for (const char *p = text; *p; p++) {
    const SmallGlyph *g = prv_small_glyph(*p);
    if (g) {
      w += (int)strlen(g->rows[0]) * l->small + (p[1] ? l->letter_gap : 0);
    }
  }
  return w;
}

static int prv_draw_small_text(GContext *ctx, const char *text, int x, int y,
                               const Layout *l) {
  int p = l->small;
  for (const char *ch = text; *ch; ch++) {
    const SmallGlyph *g = prv_small_glyph(*ch);
    if (!g) {
      continue;
    }
    int glyph_w = (int)strlen(g->rows[0]);
    prv_draw_rows(ctx, g->rows[0], SMALL_ROWS, sizeof(g->rows[0]), x, y, p);
    if (*ch == '0') {
      // The small 0 carries a centred dot to tell it apart from the letter O.
      graphics_fill_rect(ctx, GRect(x + (glyph_w * p - p) / 2, y + 2 * p, p, p),
                         0, GCornerNone);
    }
    x += glyph_w * p + l->letter_gap;
  }
  return x;
}

static Window *s_window;
static Layer *s_canvas;
static struct tm s_now;

static void prv_canvas_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  Layout l = prv_layout_for(bounds.size);

  graphics_context_set_fill_color(ctx, COLOR_BG);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  int x = bounds.origin.x + (bounds.size.w - l.width) / 2;
  int y = bounds.origin.y + (bounds.size.h - l.height) / 2;

  int hour = s_now.tm_hour;
  if (!clock_is_24h_style()) {
    hour %= 12;
    if (hour == 0) {
      hour = 12;
    }
  }

  graphics_context_set_fill_color(ctx, COLOR_ORANGE);
  prv_draw_big_pair(ctx, hour, x, y, &l);
  y += BIG_ROWS * l.cell + l.row_gap;

  graphics_context_set_fill_color(ctx, COLOR_GREY);
  prv_draw_big_pair(ctx, s_now.tm_min, x, y, &l);
  y += BIG_ROWS * l.cell + l.date_gap;

  char day_num[3];
  snprintf(day_num, sizeof(day_num), "%02d", s_now.tm_mday);
  const char *weekday = WEEKDAYS[s_now.tm_wday % 7];

  int line_w = prv_small_text_width(day_num, &l) + l.word_gap +
               prv_small_text_width(weekday, &l);
  int line_x = bounds.origin.x + (bounds.size.w - line_w) / 2;

  graphics_context_set_fill_color(ctx, COLOR_ORANGE);
  line_x = prv_draw_small_text(ctx, day_num, line_x, y, &l);
  line_x += l.word_gap - l.letter_gap;

  graphics_context_set_fill_color(ctx, COLOR_GREY);
  prv_draw_small_text(ctx, weekday, line_x, y, &l);
}

// ---- Time ------------------------------------------------------------------

static void prv_update_time(struct tm *tick_time) {
  s_now = *tick_time;
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  prv_update_time(tick_time);
}

// ---- Window ----------------------------------------------------------------

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, prv_canvas_update);
  layer_add_child(root, s_canvas);
}

static void prv_window_unload(Window *window) {
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

static void prv_init(void) {
  s_window = window_create();
  window_set_background_color(s_window, COLOR_BG);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, false);

  time_t now = time(NULL);
  prv_update_time(localtime(&now));
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
