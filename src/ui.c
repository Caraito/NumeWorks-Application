#include "ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char out[MAXLINES][LINELEN];
int nout;
bool g_quit;

/* ---------- Tampon de texte ---------- */

void out_clear(void) { nout = 0; }

static void add_line(const char *s, int len) {
  if (nout >= MAXLINES) return;
  if (len > LINELEN - 1) {
    len = LINELEN - 1;
    while (len > 0 && (s[len] & 0xC0) == 0x80) len--; /* ne pas couper un caractère UTF-8 */
  }
  memcpy(out[nout], s, len);
  out[nout][len] = 0;
  nout++;
}

static void add_wrapped(const char *s) {
  for (;;) {
    int cols = 0, i = 0, lastsp = -1;
    while (s[i]) {
      if ((s[i] & 0xC0) != 0x80) {
        if (cols == COLS) break;
        cols++;
      }
      if (s[i] == ' ') lastsp = i;
      i++;
    }
    if (!s[i]) { add_line(s, i); return; }
    int brk = lastsp > 0 ? lastsp : i;
    add_line(s, brk);
    s += brk;
    while (*s == ' ') s++;
    if (!*s) return;
  }
}

void outf(const char *fmt, ...) {
  char buf[600];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  char *p = buf;
  for (;;) {
    char *nl = strchr(p, '\n');
    if (nl) *nl = 0;
    add_wrapped(p);
    if (!nl) break;
    p = nl + 1;
  }
}

static void out_marked(char mark, const char *fmt, va_list ap) {
  char buf[LINELEN];
  buf[0] = mark;
  vsnprintf(buf + 1, sizeof buf - 1, fmt, ap);
  if (mark == OUT_HEAD || mark == OUT_ROW)
    for (char *q = buf; *q; q++)
      if (*q == '|') *q = '\t';
  add_line(buf, strlen(buf));
}

#define MARKED(name, mark)                    \
  void name(const char *fmt, ...) {           \
    va_list ap;                               \
    va_start(ap, fmt);                        \
    out_marked(mark, fmt, ap);                \
    va_end(ap);                               \
  }
MARKED(out_title, OUT_TITLE)
MARKED(out_head, OUT_HEAD)
MARKED(out_row, OUT_ROW)
MARKED(out_result, OUT_RESULT)

bool out_has(const char *needle) {
  for (int i = 0; i < nout; i++) {
    char plain[3 * LINELEN];
    int j = 0;
    for (const char *q = out[i]; *q; q++) {
      if (*q >= OUT_TITLE && *q <= OUT_RESULT) continue;
      if (*q == '\t') { strcpy(plain + j, " | "); j += 3; }
      else plain[j++] = *q;
    }
    plain[j] = 0;
    if (strstr(plain, needle)) return true;
  }
  return false;
}

/* ---------- Dessin ---------- */

/* La police NumWorks n'a pas les lettres accentuées précomposées : elle dessine
 * « e » + accent combinant. On convertit donc é -> e + U+0301, etc. */
static const char nfd_base[33] = "aaaaaa\0ceeeeiiii\0nooooo\0\0uuuuy\0y";
static const unsigned char nfd_mark[32] = {
    0x80, 0x81, 0x82, 0x83, 0x88, 0x8A, 0,    0xA7, 0x80, 0x81, 0x82,
    0x88, 0x80, 0x81, 0x82, 0x88, 0,    0x83, 0x80, 0x81, 0x82, 0x83,
    0x88, 0,    0,    0x80, 0x81, 0x82, 0x88, 0x81, 0,    0x88};

static const char *nfd(const char *s) {
  static char d[3 * LINELEN];
  int j = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p && j < (int)sizeof d - 4; p++) {
    if (p[0] == 0xC3 && p[1] >= 0x80 && p[1] != 0x9F) {
      int idx = (p[1] | 0x20) - 0xA0;
      if (nfd_base[idx]) {
        d[j++] = p[1] < 0xA0 ? nfd_base[idx] - 32 : nfd_base[idx];
        d[j++] = (char)0xCC;
        d[j++] = (char)nfd_mark[idx];
        p++;
        continue;
      }
    }
    d[j++] = *p;
  }
  d[j] = 0;
  return d;
}

void ui_str(int x, int y, const char *s, bool large, eadk_color_t fg, eadk_color_t bg) {
  eadk_display_draw_string(nfd(s), (eadk_point_t){x, y}, large, fg, bg);
}

/* Ne repeint pas le bandeau (ui_header le fait juste après) : repeindre en blanc puis en jaune
 * fait apparaître des traits blancs pendant le rafraîchissement de l'écran. */
void ui_clear(void) {
  eadk_display_wait_for_vblank();
  eadk_display_push_rect_uniform((eadk_rect_t){0, 22, 320, 218}, C_BG);
}

/* Après une extinction (shift + ON/OFF), l'écran est réinitialisé et son contenu perdu :
 * il affiche du bruit. On relit un pixel du bandeau ; s'il a changé, tout est à redessiner.
 * La valeur de référence est relue (et non supposée égale à C_HEAD) : la relecture peut arrondir. */
static eadk_color_t mark;

static eadk_color_t read_mark(void) {
  eadk_color_t c = 0;
  eadk_display_pull_rect((eadk_rect_t){0, 0, 1, 1}, &c);
  return c;
}

void ui_header(const char *title, const char *hint) {
  eadk_display_push_rect_uniform((eadk_rect_t){0, 0, 320, 22}, C_HEAD);
  mark = read_mark();
  ui_str(6, 2, title, true, eadk_color_white, C_HEAD);
  int tw = 0, w = 0;
  for (const char *p = title; *p; p++) tw += (*p & 0xC0) != 0x80;
  for (const char *p = hint ? hint : ""; *p; p++) w += (*p & 0xC0) != 0x80;
  if (w && 6 + 10 * tw + 8 + 7 * w <= 314) ui_str(314 - 7 * w, 4, hint, false, eadk_color_white, C_HEAD);
}

eadk_event_t ui_event(int32_t timeout_ms) {
  if (g_quit) return eadk_event_back;
  /* Les identifiants >= 216 sont des événements spéciaux (aucune touche). */
  for (;;) {
    int32_t t = timeout_ms >= 0 && timeout_ms < 500 ? timeout_ms : 500; /* revérifie l'écran 2 fois/s */
    eadk_event_t e = eadk_event_get(&t);
    if (read_mark() != mark) return EV_REDRAW;
    if (e < 216) return e;
    if (timeout_ms >= 0 && (timeout_ms -= 500) <= 0) return 0xFFFF;
  }
}

/* Caractère produit par une touche, ou NULL. */
const char *ui_key_text(eadk_event_t e) {
  static char b[2];
  b[1] = 0;
  if (e >= 126 && e <= 142) { b[0] = 'a' + e - 126; return b; }
  if (e >= 144 && e <= 148) { b[0] = 'r' + e - 144; return b; }
  if (e >= 150 && e <= 153) { b[0] = 'w' + e - 150; return b; }
  if (e >= 180 && e <= 196) { b[0] = 'A' + e - 180; return b; }
  if (e >= 198 && e <= 202) { b[0] = 'R' + e - 198; return b; }
  if (e >= 204 && e <= 207) { b[0] = 'W' + e - 204; return b; }
  switch (e) {
    case eadk_event_zero: return "0";
    case eadk_event_one: return "1";
    case eadk_event_two: return "2";
    case eadk_event_three: return "3";
    case eadk_event_four: return "4";
    case eadk_event_five: return "5";
    case eadk_event_six: return "6";
    case eadk_event_seven: return "7";
    case eadk_event_eight: return "8";
    case eadk_event_nine: return "9";
    case eadk_event_dot: return ".";
    case eadk_event_comma: return ",";
    case eadk_event_plus: return "+";
    case eadk_event_minus: return "-";
    case eadk_event_multiplication: return "*";
    case eadk_event_division: return "/";
    case eadk_event_power: return "^";
    case eadk_event_left_parenthesis: return "(";
    case eadk_event_right_parenthesis: return ")";
    case eadk_event_left_bracket: return "[";
    case eadk_event_right_bracket: return "]";
    case eadk_event_ee: return "e";
    case eadk_event_space: return " ";
    case eadk_event_equal: return "=";
    case eadk_event_greater: return ">";
    case eadk_event_lower: return "<";
    case eadk_event_underscore: return "_";
    case eadk_event_pi: return "\xcf\x80"; /* π */
    default: return NULL;
  }
}

/* ---------- Écrans génériques ---------- */

int ui_menu(const char *title, const char *const items[], int n) {
  static const char *keys[24]; /* position mémorisée par menu (titre) */
  static int sels[24];
  int slot = 0;
  while (slot < 23 && keys[slot] && strcmp(keys[slot], title)) slot++;
  keys[slot] = title;
  int sel = sels[slot] < n ? sels[slot] : 0;
  for (;;) {
    if (g_quit) return -1;
    eadk_display_wait_for_vblank();
    ui_header(title, "");
    eadk_display_push_rect_uniform((eadk_rect_t){0, 22, 320, 6}, C_BG);
    eadk_display_push_rect_uniform((eadk_rect_t){0, 28 + n * 26, 320, 212 - n * 26}, C_BG);
    for (int i = 0; i < n; i++) {
      int y = 28 + i * 26;
      eadk_color_t bg = i == sel ? C_SEL : C_BG;
      eadk_display_push_rect_uniform((eadk_rect_t){0, y, 320, 26}, bg);
      char line[64];
      snprintf(line, sizeof line, "%d  %s", i + 1, items[i]);
      ui_str(10, y + 4, line, true, C_TEXT, bg);
    }
    if (!strcmp(title, "Outils")) ui_str(10, 220, "Fait par Caraito · licence MIT", false, C_GRAY, C_BG);
    eadk_event_t e = ui_event(-1);
    if (e == eadk_event_up) sel = (sel + n - 1) % n;
    else if (e == eadk_event_down) sel = (sel + 1) % n;
    else if (e == eadk_event_back) return -1;
    else if (e == eadk_event_ok || e == eadk_event_exe) { sels[slot] = sel; return sel; }
    else {
      const char *t = ui_key_text(e);
      if (t && *t >= '1' && *t <= '0' + n) { sels[slot] = *t - '1'; return *t - '1'; }
    }
  }
}

static int utf8_len(const char *s) {
  int n = 0;
  for (; *s; s++) n += (*s & 0xC0) != 0x80;
  return n;
}

static bool cont(char c) { return (c & 0xC0) == 0x80; } /* octet de suite UTF-8 */

bool ui_form(const char *title, const char *const labels[], char bufs[][FIELDLEN], int n) {
  int sel = 0, c = strlen(bufs[0]); /* c : position du curseur (octets) */
  for (;;) {
    if (g_quit) return false;
    ui_clear();
    ui_header(title, "EXE : valider");
    for (int i = 0; i < n; i++) {
      int y = 28 + i * 32;
      ui_str(8, y + 5, labels[i], false, C_TEXT, C_BG);
      eadk_color_t border = i == sel ? C_HEAD : C_GRAY;
      int bw = i == sel ? 2 : 1;
      eadk_display_push_rect_uniform((eadk_rect_t){118, y, 196, 26}, border);
      eadk_display_push_rect_uniform((eadk_rect_t){118 + bw, y + bw, 196 - 2 * bw, 26 - 2 * bw}, C_BG);
      const char *v = bufs[i];
      int cc = 0; /* curseur en caractères */
      for (int j = 0; i == sel && j < c; j++) cc += !cont(v[j]);
      int skip = i == sel && cc > 18 ? cc - 18 : i != sel && utf8_len(v) > 18 ? utf8_len(v) - 18 : 0;
      for (; skip > 0; skip--, cc--) { v++; while (cont(*v)) v++; }
      char vis[FIELDLEN];
      int j = 0;
      for (int k = 0; v[j] && (k < 18 || cont(v[j])); j++) k += !cont(v[j]);
      memcpy(vis, v, j);
      vis[j] = 0;
      ui_str(123, y + 4, vis, true, C_TEXT, C_BG);
      if (i == sel) eadk_display_push_rect_uniform((eadk_rect_t){123 + 10 * cc, y + 4, 2, 18}, C_HEAD);
    }
    ui_str(8, 224, "haut/bas : champ   gauche/droite : curseur", false, C_GRAY, C_BG);
    eadk_event_t e = ui_event(-1);
    char *b = bufs[sel];
    int l = strlen(b);
    if (e == eadk_event_back) return false;
    else if (e == eadk_event_exe) return true;
    else if (e == eadk_event_ok) { if (sel == n - 1) return true; sel++; c = strlen(bufs[sel]); }
    else if (e == eadk_event_up) { sel = (sel + n - 1) % n; c = strlen(bufs[sel]); }
    else if (e == eadk_event_down) { sel = (sel + 1) % n; c = strlen(bufs[sel]); }
    else if (e == eadk_event_left) { if (c > 0) c--; while (c > 0 && cont(b[c])) c--; }
    else if (e == eadk_event_right) { if (c < l) c++; while (c < l && cont(b[c])) c++; }
    else if (e == eadk_event_backspace) {
      int p = c;
      if (p > 0) p--;
      while (p > 0 && cont(b[p])) p--;
      memmove(b + p, b + c, l - c + 1);
      c = p;
    } else if (e == eadk_event_clear) { b[0] = 0; c = 0; }
    else {
      const char *t = ui_key_text(e);
      int tl = t ? strlen(t) : 0;
      if (t && l + tl < FIELDLEN) { memmove(b + c + tl, b + c, l - c + 1); memcpy(b + c, t, tl); c += tl; }
    }
  }
}

/* ---------- Affichage des résultats : texte, titres, tableaux, résultats encadrés ---------- */

#define TXT_TOP 24
#define TXT_BOTTOM 240
#define TBL_X 4
#define TBL_W 310
#define C_LINE RGB(210, 210, 210)
#define C_ZEBRA RGB(255, 246, 228)
#define C_RESBG RGB(255, 236, 200)

static void ui_math_small(int x, int y, const char *s, eadk_color_t fg, eadk_color_t bg);
static int small_w(const char *s);

static bool is_tbl(int i) { return i >= 0 && i < nout && (out[i][0] == OUT_HEAD || out[i][0] == OUT_ROW); }

static int line_h(int i) {
  switch (out[i][0]) {
    case OUT_TITLE: return 20;
    case OUT_HEAD: return 18;
    case OUT_ROW: return 17;
    case OUT_RESULT: return 24;
    default: return out[i][0] ? 14 : 7;
  }
}

static int cell(const char *s, int k, char *d) { /* k-ième cellule de la ligne s (sans la marque) ; nb de cellules */
  int n = 0;
  d[0] = 0;
  for (const char *q = s + 1;; n++) {
    const char *e = strchr(q, '\t');
    int len = e ? e - q : (int)strlen(q);
    if (n == k) { memcpy(d, q, len); d[len] = 0; }
    if (!e) return n + 1;
    q = e + 1;
  }
}

static int ncols_of(int i) { char d[LINELEN]; return cell(out[i], 0, d); }

static int head_of(int i) { /* en-tête du tableau contenant la ligne i, ou -1 */
  while (is_tbl(i) && out[i][0] != OUT_HEAD) i--;
  return is_tbl(i) ? i : -1;
}

/* Largeurs des colonnes : la plus longue cellule de chaque colonne, puis étirement à toute la largeur. */
static void col_widths(int i, int *w, int *nc) {
  int a = i, b = i;
  while (is_tbl(a - 1) && out[a][0] != OUT_HEAD) a--;
  while (is_tbl(b + 1) && out[b + 1][0] != OUT_HEAD) b++;
  *nc = 0;
  for (int k = 0; k < 8; k++) w[k] = 0;
  for (int l = a; l <= b; l++) {
    int n = ncols_of(l);
    if (n > 8) n = 8;
    if (n > *nc) *nc = n;
    for (int k = 0; k < n; k++) {
      char d[LINELEN];
      cell(out[l], k, d);
      int px = small_w(d) + 10;
      if (px > w[k]) w[k] = px;
    }
  }
  int tot = 0;
  for (int k = 0; k < *nc; k++) tot += w[k];
  if (tot < TBL_W) {
    int extra = TBL_W - tot;
    for (int k = 0; k < *nc; k++) w[k] += extra / *nc + (k < extra % *nc);
  }
}

static void draw_line(int i, int y, int row_idx) {
  const char *s = out[i];
  int h = line_h(i);
  if (s[0] == OUT_TITLE) {
    eadk_display_push_rect_uniform((eadk_rect_t){0, y, 316, h}, C_BG);
    ui_str(4, y + 3, s + 1, false, RGB(214, 120, 0), C_BG);
    eadk_display_push_rect_uniform((eadk_rect_t){4, y + h - 3, 306, 2}, C_HEAD);
  } else if (s[0] == OUT_RESULT) {
    eadk_display_push_rect_uniform((eadk_rect_t){0, y, 316, h}, C_BG);
    eadk_display_push_rect_uniform((eadk_rect_t){4, y + 1, 306, h - 2}, C_RESBG);
    eadk_display_push_rect_uniform((eadk_rect_t){4, y + 1, 4, h - 2}, C_HEAD);
    if (ui_math_width(s + 1) <= RESULT_W) ui_math(14, y + 4, s + 1, C_TEXT, C_RESBG);
    else ui_math_small(14, y + 7, s + 1, C_TEXT, C_RESBG);
  } else if (s[0] == OUT_HEAD || s[0] == OUT_ROW) {
    int w[8], nc;
    col_widths(i, w, &nc);
    bool head = s[0] == OUT_HEAD;
    eadk_color_t bg = head ? C_HEAD : row_idx % 2 ? C_ZEBRA : C_BG;
    eadk_display_push_rect_uniform((eadk_rect_t){0, y, 316, h}, C_BG);
    eadk_display_push_rect_uniform((eadk_rect_t){TBL_X, y, TBL_W, h}, bg);
    int x = TBL_X, n = ncols_of(i);
    for (int k = 0; k < nc && k < n; k++) {
      char d[LINELEN];
      cell(s, k, d);
      int tw = small_w(d), cx = k == 0 ? x + 5 : x + (w[k] - tw) / 2; /* 1re colonne à gauche, les autres centrées */
      if (tw > w[k] - 4) cx = x + 2;
      ui_math_small(cx, y + 2, d, head ? eadk_color_white : C_TEXT, bg);
      if (k) eadk_display_push_rect_uniform((eadk_rect_t){x, y, 1, h}, head ? RGB(255, 210, 140) : C_LINE);
      x += w[k];
    }
    if (!is_tbl(i + 1) || out[i + 1][0] == OUT_HEAD || !head)
      eadk_display_push_rect_uniform((eadk_rect_t){TBL_X, y + h - 1, TBL_W, 1}, head ? C_HEAD : C_LINE);
    if (!head) { /* bords gauche et droit */
      eadk_display_push_rect_uniform((eadk_rect_t){TBL_X, y, 1, h}, C_LINE);
      eadk_display_push_rect_uniform((eadk_rect_t){TBL_X + TBL_W - 1, y, 1, h}, C_LINE);
    }
  } else {
    eadk_display_push_rect_uniform((eadk_rect_t){0, y, 316, h}, C_BG);
    if (s[0]) ui_math_small(4, y, s, C_TEXT, C_BG);
  }
}

static int row_index(int i) { /* rang de la ligne dans son tableau (pour l'alternance des couleurs) */
  int n = 0;
  while (is_tbl(i - 1) && out[i - 1][0] == OUT_ROW) { i--; n++; }
  return n;
}

/* Dessine à partir de la ligne top ; renvoie l'indice de la première ligne qui ne tient pas. */
static int render(int top, bool draw) {
  int y = TXT_TOP, i = top;
  int hd = out[top][0] == OUT_ROW ? head_of(top) : -1; /* en-tête collant quand on défile dans un tableau */
  if (hd >= 0) {
    if (draw) draw_line(hd, y, 0);
    y += line_h(hd);
  }
  for (; i < nout && y + line_h(i) <= TXT_BOTTOM; i++) {
    /* un en-tête ou un titre seul en bas de l'écran : on le garde pour la page suivante */
    if ((out[i][0] == OUT_HEAD || out[i][0] == OUT_TITLE) && i + 1 < nout && i > top &&
        y + line_h(i) + line_h(i + 1) > TXT_BOTTOM)
      break;
    if (draw) draw_line(i, y, row_index(i));
    y += line_h(i);
  }
  if (draw && y < TXT_BOTTOM) eadk_display_push_rect_uniform((eadk_rect_t){0, y, 316, TXT_BOTTOM - y}, C_BG);
  return i;
}

void ui_draw_lines(int y, int bottom) {
  int i = 0;
  for (; i < nout && y + line_h(i) <= bottom; i++) {
    draw_line(i, y, row_index(i));
    y += line_h(i);
  }
  if (y < bottom) eadk_display_push_rect_uniform((eadk_rect_t){0, y, 320, bottom - y}, C_BG);
}

eadk_event_t ui_text(const char *title, const char *hint) {
  int top = 0, maxtop = 0;
  while (maxtop < nout - 1 && render(maxtop, false) < nout) maxtop++;
  bool full = true;
  for (;;) {
    if (g_quit) return eadk_event_back;
    if (full) { ui_clear(); ui_header(title, hint); full = false; }
    else eadk_display_wait_for_vblank();
    int next = nout ? render(top, true) : 0;
    if (maxtop > 0) { /* barre de défilement */
      int vis = next - top, h = 215 * vis / nout, y = 24 + (215 - h) * top / maxtop;
      eadk_display_push_rect_uniform((eadk_rect_t){316, 24, 4, 216}, C_SEL);
      eadk_display_push_rect_uniform((eadk_rect_t){316, y, 4, h}, C_HEAD);
    }
    eadk_event_t e = ui_event(-1);
    if (e == EV_REDRAW) full = true;
    else if (e == eadk_event_up && top > 0) top--;
    else if (e == eadk_event_down && top < maxtop) top++;
    else if (e == eadk_event_left && top > 0) { /* page précédente : elle se termine juste avant top */
      int t = top - 1;
      while (t > 0 && render(t - 1, false) >= top) t--;
      top = t;
    } else if (e == eadk_event_right) top = next < maxtop ? next : maxtop;
    else if (e == eadk_event_back || e == eadk_event_ok || e == eadk_event_exe) return e;
  }
}

void ui_message(const char *title, const char *msg) {
  out_clear();
  outf("%s", msg);
  ui_text(title, "");
}

/* ---------- Gros chiffres (7 segments) ---------- */

#define SEG_W 28
#define SEG_H 52
#define SEG_T 6

static void seg_digit(int x, int y, int d, eadk_color_t fg) {
  static const uint8_t mask[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  const int w = SEG_W, h2 = SEG_H / 2, t = SEG_T, v = h2 - t - t / 2;
  const eadk_rect_t r[7] = {
      {x + t, y, w - 2 * t, t},                 /* a */
      {x + w - t, y + t, t, v},                 /* b */
      {x + w - t, y + h2 + t / 2, t, v},        /* c */
      {x + t, y + SEG_H - t, w - 2 * t, t},     /* d */
      {x, y + h2 + t / 2, t, v},                /* e */
      {x, y + t, t, v},                         /* f */
      {x + t, y + h2 - t / 2, w - 2 * t, t},    /* g */
  };
  for (int i = 0; i < 7; i++)
    eadk_display_push_rect_uniform(r[i], (mask[d] >> i) & 1 ? fg : RGB(238, 238, 238));
}

void ui_big(int y, const char *s, eadk_color_t fg) {
  int w = 0;
  for (const char *p = s; *p; p++) w += (*p >= '0' && *p <= '9' ? SEG_W : 12) + 6;
  int x = (320 - w + 6) / 2;
  for (const char *p = s; *p; p++) {
    if (*p >= '0' && *p <= '9') { seg_digit(x, y, *p - '0', fg); x += SEG_W + 6; continue; }
    eadk_display_push_rect_uniform((eadk_rect_t){x, y, 12, SEG_H}, C_BG);
    if (*p == ':') {
      eadk_display_push_rect_uniform((eadk_rect_t){x + 3, y + SEG_H / 3 - 3, SEG_T, SEG_T}, fg);
      eadk_display_push_rect_uniform((eadk_rect_t){x + 3, y + 2 * SEG_H / 3 - 3, SEG_T, SEG_T}, fg);
    } else if (*p == '.') {
      eadk_display_push_rect_uniform((eadk_rect_t){x + 3, y + SEG_H - SEG_T, SEG_T, SEG_T}, fg);
    }
    x += 12 + 6;
  }
}

/* ---------- Formules : « x^2 », « e^x », « x^(n-1) » avec l'exposant en petit, surélevé ---------- */

static int math_walk(int x, int y, const char *s, bool draw, bool large, eadk_color_t fg, eadk_color_t bg) {
  int x0 = x;
  char t[LINELEN];
  while (*s) {
    bool sup = *s == '^';
    int n = 0;
    if (sup) {
      s++;
      if (*s == '(') { /* exposant entre parenthèses : on retire les parenthèses */
        int depth = 0;
        for (s++; *s && (*s != ')' || depth); s++) { depth += (*s == '(') - (*s == ')'); t[n++] = *s; }
        if (*s) s++;
      } else {
        if (*s == '-' && s[1] >= '0' && s[1] <= '9') t[n++] = *s++; /* 2^-126 */
        while ((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z')) t[n++] = *s++;
        /* charge d'un ion : Fe^2+, Cl^-, H^+ (signe suivi d'une fin, d'un espace, d'une ponctuation) */
        if ((*s == '+' || *s == '-') && (!s[1] || strchr(" ,;)]/|", s[1]))) t[n++] = *s++;
      }
    } else {
      while (*s && *s != '^' && n < LINELEN - 1) t[n++] = *s++;
    }
    if (sup && !n) { t[n++] = '^'; sup = false; } /* « ^ » seul : un vrai caractère */
    t[n] = 0;
    int w = 0;
    for (const char *p = t; *p; p++) w += (*p & 0xC0) != 0x80;
    w *= sup || !large ? 7 : 10;
    if (draw && n) ui_str(x, sup ? y - (large ? 3 : 2) : y, t, large && !sup, fg, bg);
    x += w + (sup ? 1 : 0);
  }
  return x - x0;
}

int ui_math_width(const char *s) { return math_walk(0, 0, s, false, true, 0, 0); }
void ui_math(int x, int y, const char *s, eadk_color_t fg, eadk_color_t bg) { math_walk(x, y, s, true, true, fg, bg); }
static void ui_math_small(int x, int y, const char *s, eadk_color_t fg, eadk_color_t bg) { math_walk(x, y, s, true, false, fg, bg); }
static int small_w(const char *s) { return math_walk(0, 0, s, false, false, 0, 0); }

/* ---------- Divers ---------- */

uint32_t rnd(uint32_t n) {
  if (n == 0) return 0;
  uint32_t lim = UINT32_MAX - UINT32_MAX % n, r;
  do r = eadk_random(); while (r >= lim);
  return r % n;
}

static bool clean_num(const char *s, char *d) {
  int j = 0;
  for (; *s && j < FIELDLEN - 1; s++) {
    if (*s == ' ') continue;
    d[j++] = *s == ',' ? '.' : *s;
  }
  d[j] = 0;
  return j > 0;
}

bool parse_double(const char *s, double *v) {
  char d[FIELDLEN], *end;
  if (!clean_num(s, d)) return false;
  *v = strtod(d, &end);
  return *end == 0;
}

bool parse_long(const char *s, long *v) {
  char d[FIELDLEN], *end;
  if (!clean_num(s, d)) return false;
  *v = strtol(d, &end, 10);
  return *end == 0;
}

void fmt_num(char *dst, double v) {
  if (v != 0 && (v > 1e9 || v < -1e9 || (v < 1e-4 && v > -1e-4))) {
    sprintf(dst, "%.5g", v);
    return;
  }
  sprintf(dst, "%.4f", v);
  char *p = dst + strlen(dst) - 1;
  while (*p == '0') *p-- = 0;
  if (*p == '.') *p = 0;
  if (!strcmp(dst, "-0")) strcpy(dst, "0");
}
