#ifndef UI_H
#define UI_H

#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>

#define RGB(r, g, b) ((eadk_color_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define C_BG eadk_color_white
#define C_TEXT RGB(30, 30, 30)
#define C_HEAD RGB(255, 181, 49)
#define C_SEL RGB(255, 232, 186)
#define C_GRAY RGB(120, 120, 120)
#define C_GOOD RGB(0, 140, 60)
#define C_BAD RGB(200, 30, 30)

/* Petite police : 7x14 px, 45 colonnes. Grande : 10x18 px, 32 colonnes. */
#define COLS 45
#define MAXLINES 200
#define LINELEN 128 /* octets (UTF-8), >= COLS caractères */
#define FIELDLEN 64

extern char out[MAXLINES][LINELEN];
extern int nout;
extern bool g_quit;

/* Tampon de texte affiché par ui_text(). Les lignes trop longues sont coupées. */
void out_clear(void);
void outf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
/* Mise en forme (dessinée par ui_text) : titre de section, tableau, résultat encadré.
 * Dans out_head / out_row, les cellules sont séparées par « | ». */
#define OUT_TITLE '\x01'
#define OUT_HEAD '\x02'
#define OUT_ROW '\x03'
#define OUT_RESULT '\x04'
void out_title(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void out_head(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void out_row(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void out_result(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
bool out_has(const char *needle); /* pour les tests ; les cellules s'y lisent « a | b » */

void ui_clear(void);
void ui_header(const char *title, const char *hint);
void ui_str(int x, int y, const char *s, bool large, eadk_color_t fg, eadk_color_t bg);
#define EV_REDRAW 0xFFFE                     /* écran perdu (extinction) : tout redessiner */
eadk_event_t ui_event(int32_t timeout_ms); /* 0xFFFF si rien ; les touches sont < 216 */

const char *ui_key_text(eadk_event_t e); /* caractère tapé (UTF-8) ou NULL */
int ui_menu(const char *title, const char *const items[], int n); /* -1 = retour */
bool ui_form(const char *title, const char *const labels[], char bufs[][FIELDLEN], int n);
eadk_event_t ui_text(const char *title, const char *hint); /* retour / OK / EXE */
void ui_draw_lines(int y, int bottom); /* dessine out[] sans défilement */
void ui_message(const char *title, const char *msg);

void ui_big(int y, const char *s, eadk_color_t fg); /* chiffres 7 segments, centrés */
void ui_math(int x, int y, const char *s, eadk_color_t fg, eadk_color_t bg); /* grande police, x^2 en exposant */
int ui_math_width(const char *s); /* largeur en pixels (grande police) */
#define RESULT_W 292              /* largeur max d'un résultat encadré en grande police */

uint32_t rnd(uint32_t n); /* uniforme dans [0, n) */
bool parse_double(const char *s, double *v);
bool parse_long(const char *s, long *v);
void fmt_num(char *dst, double v); /* 4 décimales max, zéros inutiles retirés */

/* Les outils */
void maths_app(void);
void physchim_app(void);
void formules_menu(int group); /* 0 : quantité de matière, 1-4 : physique */
void binaire_app(void);
void chrono_app(void);
void minuteur_app(void);
void aleatoire_app(void);
void batterie_app(void);
void utilitaires_app(void);

/* Parties « calcul » testables (remplissent out[]) */
bool chimie_explain(const char *reactifs, const char *produits);
bool avancement_explain(const char *reactifs, const char *produits, const char *quantites);
double masse_molaire(const char *formule, bool detail); /* < 0 si erreur */
void masse_explain(const char *formule);
bool demi_explain(const char *espece, const char *conjuguee);
bool bilan_explain(const char *reactif1, const char *reactif2);
bool formule_explain(int idx, char f[5][FIELDLEN]);
void second_degre_explain(const char *a, const char *b, const char *c);
void suite_explain(bool geo, const char *u0, const char *raison, const char *n);
void trigo_table(void);
void meme_point_explain(const char *sa, const char *sb);
void mesures_explain(const char *sa);
void deg_rad_explain(const char *sa);
void derivee_locale_explain(const char *p, const char *q, const char *r, const char *s, const char *a);
void derivees_regles(void);
int pct_from_voltage(float v);
void bin_convert_explain(const char *s, int base);
void bin_op_explain(const char *a, const char *b, bool sub);
void c2_encode_explain(const char *val, const char *bits);
void c2_decode_explain(const char *bits);
void ieee_explain(const char *val);
void ascii_table(void);
void latin1_table(void);
void unicode_info(void);
bool char_explain(const char *s); /* texte, ou code : 65, 0x41, U+00E9 */

#endif
