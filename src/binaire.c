/* Outils binaires : conversions, opérations posées, complément à 2, IEEE 754, quiz.
 * printf de newlib-nano ne gère pas %lld : on reste en long / unsigned long (32 bits). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"

static const char DIGITS[] = "0123456789ABCDEF";

static void strip(const char *s, char *d) {
  int j = 0;
  for (; *s && j < FIELDLEN - 1; s++)
    if (*s != ' ' && *s != '_') d[j++] = *s;
  d[j] = 0;
}

static bool parse_base(const char *s, int base, uint32_t *v) {
  char d[FIELDLEN];
  strip(s, d);
  if (!d[0]) return false;
  uint64_t x = 0;
  for (char *p = d; *p; p++) {
    int c = *p >= 'a' ? *p - 'a' + 10 : *p >= 'A' ? *p - 'A' + 10 : *p - '0';
    if (c < 0 || c >= base) return false;
    x = x * base + c;
    if (x > 0xFFFFFFFFu) return false;
  }
  *v = (uint32_t)x;
  return true;
}

static void to_base(uint32_t v, int base, char *d) {
  char t[40];
  int n = 0;
  do { t[n++] = DIGITS[v % base]; v /= base; } while (v);
  for (int i = 0; i < n; i++) d[i] = t[n - 1 - i];
  d[n] = 0;
}

static void bits_n(uint32_t v, int n, char *d) { /* n bits, zéros à gauche compris */
  for (int i = 0; i < n; i++) d[i] = (v >> (n - 1 - i)) & 1 ? '1' : '0';
  d[n] = 0;
}

static void grouped(const char *s, int g, char *d) { /* espace tous les g chiffres depuis la droite */
  int n = strlen(s), j = 0;
  for (int i = 0; i < n; i++) {
    if (i && (n - i) % g == 0) d[j++] = ' ';
    d[j++] = s[i];
  }
  d[j] = 0;
}

static void groups_table(const char *bin, int g) {
  int n = strlen(bin), pad = (g - n % g) % g;
  char b[48];
  memset(b, '0', pad);
  strcpy(b + pad, bin);
  for (int i = 0; b[i]; i += g) {
    char grp[5] = {0};
    memcpy(grp, b + i, g);
    uint32_t v;
    parse_base(grp, 2, &v);
    if (i == 0) out_head("Groupe|Chiffre");
    out_row("%s|%c", grp, DIGITS[v]);
  }
}

static void powers_sum(const char *digits, int base) {
  char a[300] = "", b[300] = "", t[40];
  int n = strlen(digits);
  for (int i = 0; i < n; i++) {
    int c = strchr(DIGITS, digits[i]) - DIGITS;
    if (!c) continue;
    if (base == 2) snprintf(t, sizeof t, "%s2^%d", a[0] ? " + " : "", n - 1 - i);
    else snprintf(t, sizeof t, "%s%dx%d^%d", a[0] ? " + " : "", c, base, n - 1 - i);
    strcat(a, t);
    snprintf(t, sizeof t, "%s%lu", b[0] ? " + " : "", (unsigned long)(c * (uint32_t)pow(base, n - 1 - i)));
    strcat(b, t);
  }
  if (!a[0]) strcpy(a, "0");
  outf("%s", a);
  outf("= %s", b[0] ? b : "0");
}

void bin_convert_explain(const char *s, int base) {
  out_clear();
  uint32_t v;
  if (!parse_base(s, base, &v)) {
    outf("Erreur : « %s » n'est pas un nombre valide en base %d (max 32 bits).", s, base);
    if (base == 16) outf("Lettres A à F : alpha puis la touche (ou shift, alpha).");
    return;
  }
  char bin[40], bin_g[48], hex[12], oct[16], src[40];
  to_base(v, 2, bin);
  grouped(bin, 4, bin_g);
  to_base(v, 16, hex);
  to_base(v, 8, oct);
  to_base(v, base, src);
  out_head("Base|Écriture");
  out_row("Décimal (10)|%lu", (unsigned long)v);
  out_row("Binaire (2)|%s", bin_g);
  out_row("Hexadécimal (16)|%s", hex);
  out_row("Octal (8)|%s", oct);
  outf("");
  if (base == 10) {
    out_title("Binaire : divisions successives par 2");
    out_head("Nombre|÷ 2 =|Reste");
    if (!v) out_row("0|0|0");
    for (uint32_t x = v; x; x /= 2)
      out_row("%lu|%lu|%lu", (unsigned long)x, (unsigned long)(x / 2), (unsigned long)(x % 2));
    outf("On lit les restes de bas en haut :");
    out_result("%s", bin);
  } else if (base == 2) {
    out_title("Décimal : somme des puissances de 2");
    outf("(on garde les bits à 1)");
    powers_sum(bin, 2);
    out_result("= %lu", (unsigned long)v);
  } else {
    out_title("Binaire : chaque chiffre donne %d bits", base == 16 ? 4 : 3);
    out_head("Chiffre|Bits");
    for (char *p = src; *p; p++) {
      char b[8];
      bits_n(strchr(DIGITS, *p) - DIGITS, base == 16 ? 4 : 3, b);
      out_row("%c|%s", *p, b);
    }
    outf("");
    out_title("Décimal : somme des puissances de %d", base);
    powers_sum(src, base);
    out_result("= %lu", (unsigned long)v);
  }
  if (base != 16) {
    outf("");
    out_title("Hexa : groupes de 4 bits (depuis la droite)");
    groups_table(bin, 4);
  }
  if (base != 8) {
    outf("");
    out_title("Octal : groupes de 3 bits (depuis la droite)");
    groups_table(bin, 3);
  }
}

static bool read_bin(const char *s, char *d, uint32_t *v) {
  strip(s, d);
  if (strlen(d) > 32 || !parse_base(d, 2, v)) return false;
  char *p = d;
  while (p[0] == '0' && p[1]) p++; /* zéros de tête inutiles */
  memmove(d, p, strlen(p) + 1);
  return true;
}

void bin_op_explain(const char *sa, const char *sb, bool sub) {
  out_clear();
  char a[FIELDLEN], b[FIELDLEN];
  uint32_t va, vb;
  if (!read_bin(sa, a, &va) || !read_bin(sb, b, &vb)) {
    outf("Erreur : écris deux nombres binaires (que des 0 et des 1, 32 chiffres max).");
    return;
  }
  bool neg = false;
  if (sub && va < vb) {
    outf("%s < %s : on calcule %s - %s, puis on met un signe -.", a, b, b, a);
    outf("");
    char t[FIELDLEN];
    strcpy(t, a); strcpy(a, b); strcpy(b, t);
    uint32_t x = va; va = vb; vb = x;
    neg = true;
  }
  int la = strlen(a), lb = strlen(b), n = (la > lb ? la : lb) + 1;
  int carry[40] = {0}, r[40], c = 0;
  for (int i = 0; i < n; i++) {
    int x = i < la ? a[la - 1 - i] - '0' : 0, y = i < lb ? b[lb - 1 - i] - '0' : 0;
    if (!sub) { int s = x + y + c; r[i] = s & 1; c = s >> 1; }
    else { int d = x - y - c; c = d < 0; r[i] = d < 0 ? d + 2 : d; }
    carry[i + 1] = c;
  }
  char res[40], car[40];
  int j = 0;
  for (int i = n - 1; i >= 0; i--) if (j || r[i] || i == 0) res[j++] = '0' + r[i];
  res[j] = 0;
  for (int i = 0; i < n; i++) car[i] = carry[n - 1 - i] ? '1' : ' ';
  car[n] = 0;
  outf("Retenues   %s", car);
  outf("           %*s", n, a);
  outf("         %c %*s", sub ? '-' : '+', n, b);
  char dash[40];
  memset(dash, '-', n + 2);
  dash[n + 2] = 0;
  outf("         %s", dash);
  char rs[42];
  snprintf(rs, sizeof rs, "%s%s", neg ? "-" : "", res);
  outf("          %*s", n + 1, rs);
  outf("");
  out_result("Résultat : %s", rs);
  outf("");
  out_title("Règles");
  out_head("Opération|Résultat|Retenue");
  if (!sub) {
    out_row("0 + 0|0|0");
    out_row("0 + 1|1|0");
    out_row("1 + 1|0|1");
    out_row("1 + 1 + 1|1|1");
  } else {
    out_row("0 - 0|0|0");
    out_row("1 - 0|1|0");
    out_row("1 - 1|0|0");
    out_row("0 - 1|1|1 (emprunt)");
  }
  outf("");
  unsigned long vr = sub ? (unsigned long)(va - vb) : (unsigned long)va + vb;
  out_title("Vérification en décimal");
  if (neg) outf("%lu - %lu = -%lu", (unsigned long)vb, (unsigned long)va, vr);
  else outf("%lu %c %lu = %lu", (unsigned long)va, sub ? '-' : '+', (unsigned long)vb, vr);
}

void c2_encode_explain(const char *sval, const char *sbits) {
  out_clear();
  long x, n;
  if (!parse_long(sval, &x) || !parse_long(sbits, &n) || n < 2 || n > 32) {
    outf("Erreur : entre un entier et un nombre de bits entre 2 et 32.");
    return;
  }
  double lo = -pow(2, n - 1), hi = pow(2, n - 1) - 1;
  if (x < lo || x > hi) {
    outf("Impossible : sur %ld bits on code les entiers de %.0f à %.0f.", n, lo, hi);
    return;
  }
  uint32_t mask = n == 32 ? 0xFFFFFFFFu : (1u << n) - 1, enc = (uint32_t)x & mask;
  char b1[40], g1[48];
  out_title("Complément à 2 de %ld sur %ld bits", x, n);
  outf("(on peut coder de %.0f à %.0f)", lo, hi);
  outf("");
  if (x >= 0) {
    outf("%ld est positif : on l'écrit en binaire", x);
    outf("sur %ld bits (zéros à gauche).", n);
  } else {
    uint32_t ax = (uint32_t)(-(int64_t)x);
    out_head("Étape|Bits");
    bits_n(ax, n, b1); grouped(b1, 4, g1);
    out_row("1) Valeur absolue %lu|%s", (unsigned long)ax, g1);
    bits_n(~ax & mask, n, b1); grouped(b1, 4, g1);
    out_row("2) Inverser|%s", g1);
    bits_n(enc, n, b1); grouped(b1, 4, g1);
    out_row("3) Ajouter 1|%s", g1);
  }
  bits_n(enc, n, b1);
  grouped(b1, 4, g1);
  outf("");
  out_result("Résultat : %s", g1);
  outf("");
  out_head("Information|Valeur");
  out_row("Hexadécimal|%lX", (unsigned long)enc);
  out_row("Bit de poids fort|%c : %s", b1[0], b1[0] == '1' ? "négatif" : "positif ou nul");
  if (x < 0) { outf(""); outf("Autre méthode : 2^%ld - %ld = %.0f", n, -x, pow(2, n) + x); }
}

void c2_decode_explain(const char *sbits) {
  out_clear();
  char b[FIELDLEN];
  uint32_t v;
  strip(sbits, b);
  int n = strlen(b);
  if (n < 2 || n > 32 || !parse_base(b, 2, &v)) {
    outf("Erreur : entre de 2 à 32 bits (0 et 1). Le nombre de bits tapés = la taille du codage.");
    return;
  }
  char g[48];
  grouped(b, 4, g);
  out_result("%s", g);
  outf("%d bits, complément à 2", n);
  outf("");
  if (b[0] == '0') {
    outf("Bit de poids fort = 0 : positif,");
    outf("on lit le binaire normalement.");
    out_result("Valeur : %lu", (unsigned long)v);
    return;
  }
  uint32_t rest = v & ((1u << (n - 1)) - 1);
  long val = (long)((int64_t)rest - ((int64_t)1 << (n - 1)));
  outf("Bit de poids fort = 1 : négatif.");
  outf("");
  out_title("Méthode 1 : le bit de poids fort vaut -2^%d", n - 1);
  outf("-%.0f + %lu = %ld", pow(2, n - 1), (unsigned long)rest, val);
  outf("");
  uint32_t mask = n == 32 ? 0xFFFFFFFFu : (1u << n) - 1, inv = ~v & mask;
  char t[40], tg[48];
  bits_n(inv, n, t);
  grouped(t, 4, tg);
  out_title("Méthode 2 : inverser les bits puis + 1");
  out_head("Étape|Bits");
  out_row("Inversé|%s", tg);
  bits_n((inv + 1) & mask, n, t);
  grouped(t, 4, tg);
  out_row("+ 1|%s", tg);
  outf("%s = %lu, donc la valeur est -%lu", tg, (unsigned long)((inv + 1) & mask), (unsigned long)((inv + 1) & mask));
  outf("");
  out_result("Valeur : %ld", val);
}

void ieee_explain(const char *sval) {
  out_clear();
  double d;
  if (!parse_double(sval, &d)) {
    outf("Erreur : nombre invalide (ex : 0.1  -6.75  1e-3).");
    return;
  }
  float f = (float)d;
  uint32_t bits;
  memcpy(&bits, &f, 4);
  int s = bits >> 31, E = (bits >> 23) & 0xFF;
  uint32_t M = bits & 0x7FFFFF;
  char mb[24], eb[9];
  bits_n(M, 23, mb);
  bits_n(E, 8, eb);
  out_title("IEEE 754 simple précision (32 bits)");
  out_head("Signe|Exposant|Mantisse");
  out_row("1 bit|8 bits|23 bits");
  outf("");
  if (isinf(f)) {
    outf("%s est trop grand pour 32 bits (max ~3,4e38) : il devient l'infini.", sval);
  } else if (d == 0) {
    outf("0 est un cas spécial : exposant et mantisse à 0.");
  } else {
    outf("1) Signe : %s -> %d", s ? "négatif" : "positif", s);
    double a = fabs(d), ip = floor(a), fp = a - ip;
    outf("2) %s en binaire :", sval[0] == '-' ? sval + 1 : sval);
    if (ip < 4294967296.0) {
      char ib[40];
      to_base((uint32_t)ip, 2, ib);
      outf("   partie entière %.0f -> %s", ip, ib);
    } else {
      outf("   (partie entière trop grande pour le détail)");
    }
    if (fp > 0) {
      outf("   partie décimale : on multiplie par 2");
      out_head("Décimale|" "\xc3\x97" " 2|Bit");
      for (int k = 0; k < 8 && fp > 0; k++) {
        double y = fp * 2;
        out_row("%.6g|%.6g|%d", fp, y, y >= 1);
        fp = y >= 1 ? y - 1 : y;
      }
      if (fp > 0) outf("   ... (ça peut ne jamais s'arrêter !)");
    }
    if (E) {
      outf("3) On écrit |x| = 1,mantisse x 2^e :");
      outf("   1,%s x 2^%d", mb, E - 127);
      outf("4) Exposant stocké = e + 127 = %d", E);
      outf("   en binaire sur 8 bits : %s", eb);
      outf("5) Mantisse = les 23 bits après la virgule");
    } else {
      outf("3) Nombre très petit : il est « dénormalisé »");
      outf("   |x| = 0,mantisse x 2^-126 ; exposant = 00000000");
    }
  }
  outf("");
  out_title("Résultat");
  out_head("S|Exposant|Mantisse");
  out_row("%d|%s|%s", s, eb, mb);
  out_result("Hexadécimal : %08lX", (unsigned long)bits);
  if (!isinf(f)) {
    outf("");
    out_title("Valeur réellement stockée");
    outf("%.17g", (double)f);
    if ((double)f == d) out_result("Représentation exacte !");
    else outf("Erreur d'arrondi : %.3g -> %s n'est pas exactement représentable.", fabs((double)f - d), sval);
  }
}

/* ---------- Entraînement ---------- */

static void quiz(void) {
  static const char *const lab[] = {"Réponse"};
  int score = 0;
  for (int q = 0; q < 10; q++) {
    int type = rnd(5);
    uint32_t v = rnd(256), expect = v, got;
    int base = 10;
    char title[48], good[48], b[40], g[48];
    to_base(v, 2, b);
    grouped(b, 4, g);
    switch (type) {
      case 0: snprintf(title, sizeof title, "%lu en binaire ?", (unsigned long)v); base = 2; strcpy(good, g); break;
      case 1: snprintf(title, sizeof title, "%s en décimal ?", g); snprintf(good, sizeof good, "%lu", (unsigned long)v); break;
      case 2: snprintf(title, sizeof title, "%lu en hexa ?", (unsigned long)v); base = 16; to_base(v, 16, good); break;
      case 3: to_base(v, 16, b); snprintf(title, sizeof title, "%s(16) en décimal ?", b); snprintf(good, sizeof good, "%lu", (unsigned long)v); break;
      default: {
        long x = -1 - (long)rnd(128);
        expect = (uint32_t)x & 0xFF;
        base = 2;
        snprintf(title, sizeof title, "%ld en C2 8 bits ?", x);
        bits_n(expect, 8, b);
        grouped(b, 4, good);
      }
    }
    char head[64];
    snprintf(head, sizeof head, "%d/10  %s", q + 1, title);
    static char ans[1][FIELDLEN];
    ans[0][0] = 0;
    if (!ui_form(head, lab, ans, 1)) return;
    bool ok = parse_base(ans[0], base, &got) && got == expect;
    score += ok;
    out_clear();
    outf("Question : %s", title);
    if (ok) outf("Bonne réponse : %s", good);
    else { outf("Ta réponse : %s", ans[0]); outf("Bonne réponse : %s", good); }
    outf("");
    static const char *const tips[] = {
        "Astuce : divisions successives par 2, on lit les restes de bas en haut.",
        "Astuce : additionne les puissances de 2 des bits à 1 (128, 64, 32, 16, 8, 4, 2, 1).",
        "Astuce : passe par le binaire et fais des groupes de 4 bits.",
        "Astuce : premier chiffre x 16 + second chiffre (A=10 ... F=15).",
        "Astuce : |x| en binaire sur 8 bits, on inverse les bits, on ajoute 1."};
    if (!ok) outf("%s", tips[type]);
    outf("Score : %d / %d", score, q + 1);
    if (ui_text(ok ? "Bravo !" : "Raté...", "OK : suite") == eadk_event_back) return;
  }
  out_clear();
  outf("Score final : %d / 10", score);
  outf("");
  outf("%s", score == 10 ? "Parfait !" : score >= 7 ? "Très bien, encore un petit effort !" : "Continue à t'entraîner, ça va venir !");
  ui_text("Résultat", "");
}

/* ---------- Encodage des caractères : ASCII, ISO 8859-1, ANSI, Unicode ---------- */

static const char *const CTRL[33] = {"NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL", "BS",  "HT", "LF",
                                     "VT",  "FF",  "CR",  "SO",  "SI",  "DLE", "DC1", "DC2", "DC3", "DC4", "NAK",
                                     "SYN", "ETB", "CAN", "EM",  "SUB", "ESC", "FS",  "GS",  "RS",  "US",  "esp"};
/* Windows-1252 (« ANSI ») : 0x80 à 0x9F -> Unicode (0 : non défini). Le reste est identique à ISO 8859-1. */
static const uint16_t ANSI[32] = {0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
                                  0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0,      0x017D, 0,
                                  0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
                                  0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0,      0x017E, 0x0178};

static int utf8_enc(uint32_t c, unsigned char *b) {
  if (c < 0x80) { b[0] = c; return 1; }
  if (c < 0x800) { b[0] = 0xC0 | c >> 6; b[1] = 0x80 | (c & 63); return 2; }
  if (c < 0x10000) { b[0] = 0xE0 | c >> 12; b[1] = 0x80 | (c >> 6 & 63); b[2] = 0x80 | (c & 63); return 3; }
  b[0] = 0xF0 | c >> 18; b[1] = 0x80 | (c >> 12 & 63); b[2] = 0x80 | (c >> 6 & 63); b[3] = 0x80 | (c & 63);
  return 4;
}

static int utf8_dec(const char *s, uint32_t *c) { /* nb d'octets lus, 0 si invalide */
  unsigned char u = s[0];
  int n = u < 0x80 ? 1 : u < 0xC0 ? 0 : u < 0xE0 ? 2 : u < 0xF0 ? 3 : u < 0xF8 ? 4 : 0;
  if (!n) return 0;
  *c = n == 1 ? u : u & (0x7F >> n);
  for (int i = 1; i < n; i++) {
    if ((s[i] & 0xC0) != 0x80) return 0;
    *c = *c << 6 | (s[i] & 63);
  }
  return n;
}

static const char *glyph(uint32_t c) { /* le caractère affichable (UTF-8) ou son nom */
  static char g[8];
  if (c <= 32) return CTRL[c];
  if (c == 127) return "DEL";
  if (c == 0xA0) return "nbsp";
  if (c == 0xAD) return "shy";
  g[utf8_enc(c, (unsigned char *)g)] = 0;
  return g;
}

/* Fiche « à retenir » (OK depuis la grille) : plages, astuces, et les caractères imprimables en 16 colonnes. */
void ascii_table(void) {
  out_clear();
  outf("ASCII : 7 bits, 128 caractères (0 à 127).");
  outf("");
  out_title("Plages à retenir");
  out_head("Codes|Hexa|Contenu");
  out_row("0 à 31, 127|00-1F, 7F|contrôle");
  out_row("32|20|espace");
  out_row("48 à 57|30-39|chiffres 0 à 9");
  out_row("65 à 90|41-5A|majuscules A à Z");
  out_row("97 à 122|61-7A|minuscules a à z");
  outf("");
  out_title("Astuces");
  outf("valeur d'un chiffre = code - 48");
  outf("minuscule = majuscule + 32 ('a' - 'A')");
  out_head("Lettre|Code|Binaire");
  out_row("A|65|100 0001");
  out_row("a|97|110 0001");
  outf("Seul le bit de valeur 32 change.");
  outf("");
  out_title("Contrôles utiles");
  out_head("Code|Nom|Rôle");
  out_row("0|NUL|caractère nul");
  out_row("8|BS|retour arrière");
  out_row("9|HT|tabulation");
  out_row("10|LF|saut de ligne");
  out_row("13|CR|retour chariot");
  out_row("27|ESC|échappement");
  out_row("127|DEL|suppression");
  outf("");
  out_title("Table : code = ligne + colonne (hexa)");
  outf("    0 1 2 3 4 5 6 7 8 9 A B C D E F");
  for (int r = 2; r < 8; r++) {
    char l[48];
    int j = sprintf(l, "%Xx ", r);
    for (int c = 0; c < 16; c++) {
      int v = r * 16 + c;
      l[j++] = ' ';
      l[j++] = v == 127 ? ' ' : (char)v;
    }
    l[j] = 0;
    outf("%s", l);
  }
  outf("(20 : espace ; 7F : DEL)");
}

/* ---------- Table ASCII en grille : 8 lignes x 16 colonnes, code = 0xLC ---------- */

enum { AX = 17, AY = 40, AW = 18, AH = 20 }; /* origine, taille d'une case */

static int ascii_cat(int c) { /* 0 contrôle, 1 espace, 2 chiffre, 3 majuscule, 4 minuscule, 5 symbole */
  return c < 32 || c == 127 ? 0 : c == 32 ? 1 : c >= '0' && c <= '9' ? 2 : c >= 'A' && c <= 'Z' ? 3 : c >= 'a' && c <= 'z' ? 4 : 5;
}

static eadk_color_t ascii_bg(int c) {
  static const eadk_color_t bg[6] = {RGB(232, 232, 232), RGB(255, 255, 255), RGB(214, 230, 255),
                                     RGB(255, 226, 204), RGB(214, 242, 218), RGB(255, 255, 255)};
  return bg[ascii_cat(c)];
}

static void ascii_cell(int c, bool sel) {
  int x = AX + (c % 16) * AW, y = AY + (c / 16) * AH;
  eadk_color_t bg = sel ? C_HEAD : ascii_bg(c);
  eadk_display_push_rect_uniform((eadk_rect_t){x + 1, y + 1, AW - 1, AH - 1}, bg);
  if (ascii_cat(c) == 0 || c == 32) {
    const char *t = c == 32 ? "sp" : "\xc2\xb7"; /* « sp » pour l'espace, un point pour les contrôles */
    ui_str(x + (c == 32 ? 3 : 7), y + 3, t, false, sel ? eadk_color_white : C_GRAY, bg);
  } else {
    char t[2] = {(char)c, 0};
    ui_str(x + 5, y + 1, t, true, sel ? eadk_color_white : C_TEXT, bg);
  }
}

static void ascii_panel(int c) {
  static const char *const cat[6] = {"contrôle", "espace", "chiffre", "lettre majuscule", "lettre minuscule",
                                     "ponctuation / symbole"};
  static const struct { int c; const char *nom; } noms[] = {
      {0, "caractère nul"}, {7, "sonnerie"}, {8, "retour arrière"}, {9, "tabulation"}, {10, "saut de ligne"},
      {13, "retour chariot"}, {27, "échappement"}, {127, "suppression"}};
  eadk_display_push_rect_uniform((eadk_rect_t){0, AY + 8 * AH + 1, 320, 240 - AY - 8 * AH - 1}, RGB(246, 246, 246));
  eadk_display_push_rect_uniform((eadk_rect_t){0, AY + 8 * AH + 1, 320, 1}, C_HEAD);
  char g[8], t[96], b[12];
  if (c < 33 || c == 127) strcpy(g, glyph(c));
  else sprintf(g, "'%c'", c);
  int x = 8;
  ui_str(x, 205, g, true, C_HEAD, RGB(246, 246, 246));
  x += 10 * (int)strlen(g) + 14;
  sprintf(t, "Déc %d   Hex %02X", c, c);
  ui_str(x, 205, t, true, C_TEXT, RGB(246, 246, 246));
  bits_n(c, 7, b);
  memmove(b + 4, b + 3, 5);
  b[3] = ' ';
  const char *nom = cat[ascii_cat(c)];
  char desc[48];
  strcpy(desc, nom);
  for (unsigned i = 0; i < sizeof noms / sizeof *noms; i++)
    if (noms[i].c == c) sprintf(desc, "contrôle : %s", noms[i].nom);
  sprintf(t, "Binaire %s  \xc2\xb7  %s", b, desc);
  ui_str(8, 224, t, false, C_GRAY, RGB(246, 246, 246));
}

static void ascii_draw(int sel) {
  ui_clear();
  ui_header("Table ASCII", "OK : à retenir");
  for (int i = 0; i < 16; i++) { /* en-têtes : chiffre hexa des unités et des seizaines */
    char t[2] = {"0123456789ABCDEF"[i], 0};
    ui_str(AX + i * AW + 6, 24, t, false, C_GRAY, C_BG);
    if (i < 8) { t[0] = '0' + i; ui_str(5, AY + i * AH + 3, t, false, C_GRAY, C_BG); }
  }
  eadk_display_push_rect_uniform((eadk_rect_t){AX, AY, 16 * AW + 1, 8 * AH + 1}, RGB(205, 205, 205)); /* traits */
  for (int c = 0; c < 128; c++) ascii_cell(c, c == sel);
  ascii_panel(sel);
}

static void ascii_app(void) {
  static int sel = 'A';
  ascii_draw(sel);
  for (;;) {
    eadk_event_t e = ui_event(-1);
    int old = sel;
    const char *k = ui_key_text(e);
    if (e == eadk_event_back) return;
    if (e == EV_REDRAW) { ascii_draw(sel); continue; }
    if (e == eadk_event_ok || e == eadk_event_exe) {
      ascii_table();
      ui_text("ASCII : à retenir", "");
      ascii_draw(sel);
      continue;
    }
    if (e == eadk_event_right) sel = (sel + 1) % 128;
    else if (e == eadk_event_left) sel = (sel + 127) % 128;
    else if (e == eadk_event_down) sel = (sel + 16) % 128;
    else if (e == eadk_event_up) sel = (sel + 112) % 128;
    else if (k && (unsigned char)k[0] < 128) sel = k[0]; /* taper un caractère : on y va */
    if (sel != old) {
      eadk_display_wait_for_vblank();
      ascii_cell(old, false);
      ascii_cell(sel, true);
      ascii_panel(sel);
    }
  }
}

void latin1_table(void) {
  out_clear();
  outf("ISO 8859-1 (Latin-1) : 8 bits, 256 car.");
  outf("0-127 = ASCII ; 128-159 : contrôle ;");
  outf("160-255 : accents et symboles. Code = U+00xx.");
  outf("");
  out_head("Déc|Hex|Car|Déc|Hex|Car");
  for (int i = 0xA0; i < 0xD0; i++) {
    char g1[24];
    strcpy(g1, glyph(i));
    out_row("%d|%02X|%s|%d|%02X|%s", i, i, g1, i + 48, i + 48, glyph(i + 48));
  }
  outf("");
  out_title("ANSI (Windows-1252)");
  outf("= ISO 8859-1, sauf 128-159 utilisés pour");
  outf("d'autres caractères :");
  out_head("Déc|Hex|Car|Unicode");
  for (int i = 0; i < 32; i++)
    if (ANSI[i]) out_row("%d|%02X|%s|U+%04X", 128 + i, 128 + i, glyph(ANSI[i]), ANSI[i]);
}

void unicode_info(void) {
  out_clear();
  outf("Unicode : un numéro (point de code) pour");
  outf("chaque caractère de toutes les écritures,");
  outf("de U+0000 à U+10FFFF (noté en hexa).");
  outf("U+0000 à U+007F = ASCII ; U+0080 à U+00FF");
  outf("= ISO 8859-1. Ex : é = U+00E9, € = U+20AC.");
  outf("");
  out_title("UTF-8 : 1 à 4 octets selon le code");
  out_head("Code|Octets|Premier octet");
  out_row("U+0000 à 007F|1|0xxxxxxx");
  out_row("U+0080 à 07FF|2|110xxxxx");
  out_row("U+0800 à FFFF|3|1110xxxx");
  out_row("U+10000 et +|4|11110xxx");
  outf("Les octets suivants : 10xxxxxx.");
  outf("On écrit les bits du code dans les x,");
  outf("en partant de la droite.");
  outf("");
  out_title("Récapitulatif");
  out_head("Codage|Bits|Car.|Usage");
  out_row("ASCII|7|128|1963, anglais");
  out_row("ISO 8859-1|8|256|Europe Ouest");
  out_row("ANSI 1252|8|256|Windows");
  out_row("Unicode|8 à 32|tous|UTF-8/16/32");
  outf("UTF-8 est compatible ASCII : un texte");
  outf("ASCII est déjà de l'UTF-8.");
}

static void char_one(uint32_t c) {
  char bin[40], g[48], hex[12];
  unsigned char b[4];
  bits_n(c, c < 0x100 ? 8 : c < 0x10000 ? 16 : 24, bin);
  grouped(bin, 4, g);
  to_base(c, 16, hex);
  out_result("« %s » : U+%04lX", glyph(c), (unsigned long)c);
  out_head("Codage|Valeur");
  out_row("Décimal|%lu", (unsigned long)c);
  out_row("Hexadécimal|%s", hex);
  out_row("Binaire|%s", g);
  int ansi = c < 0x80 || (c >= 0xA0 && c < 0x100) ? (int)c : -1;
  for (int i = 0; i < 32; i++)
    if (ANSI[i] && ANSI[i] == c) ansi = 128 + i;
  out_row("ASCII|%s", c < 0x80 ? "oui" : "non (> 127)");
  if (c < 0x100 && (c < 0x80 || c >= 0xA0)) out_row("ISO 8859-1|%02lX (1 octet)", (unsigned long)c);
  else out_row("ISO 8859-1|absent");
  if (ansi >= 0) out_row("ANSI (1252)|%02X (1 octet)", ansi);
  else out_row("ANSI (1252)|absent");
  int n = utf8_enc(c, b);
  char hx[16] = "", bits[48] = "", t[12];
  for (int i = 0; i < n; i++) {
    sprintf(t, "%s%02X", i ? " " : "", b[i]);
    strcat(hx, t);
    bits_n(b[i], 8, t);
    if (i) strcat(bits, " ");
    strcat(bits, t);
  }
  out_row("UTF-8|%s (%d octet%s)", hx, n, n > 1 ? "s" : "");
  outf("UTF-8 en binaire : %s", bits);
  outf("");
}

bool char_explain(const char *s) {
  out_clear();
  char d[FIELDLEN];
  strip(s, d);
  uint32_t c;
  const char *num = NULL;
  int base = 10;
  if ((d[0] == 'U' || d[0] == 'u') && d[1] == '+') num = d + 2, base = 16;
  else if (d[0] == '0' && (d[1] == 'x' || d[1] == 'X')) num = d + 2, base = 16;
  else if (d[0] && strspn(d, "0123456789") == strlen(d)) num = d;
  if (num) {
    if (!parse_base(num, base, &c) || c > 0x10FFFF) {
      outf("Erreur : code invalide (max U+10FFFF).");
      return false;
    }
    char_one(c);
    return true;
  }
  if (!s[0]) { outf("Tape un texte, ou un code : 65, 0x41, U+00E9."); return false; }
  for (const char *p = s; *p;) {
    int n = utf8_dec(p, &c);
    if (!n) { outf("Erreur : texte mal encodé."); return false; }
    char_one(c);
    p += n;
  }
  return true;
}

void binaire_app(void) {
  static const char *const menu[] = {"Conversion de bases", "Addition / soustraction", "Complément à 2",
                                     "Flottants (IEEE 754)", "Entraînement",
                                     "Encodage des caractères"};
  static const char *const enc[] = {"Table ASCII", "ISO 8859-1 et ANSI", "Unicode et UTF-8", "Caractère / code"};
  static char ch[1][FIELDLEN] = {"A"};
  static const char *const l_ch[] = {"Texte ou code"};
  static const char *const from[] = {"Depuis le décimal", "Depuis le binaire", "Depuis l'hexadécimal",
                                     "Depuis l'octal"};
  static const int bases[] = {10, 2, 16, 8};
  static const char *const ops[] = {"Addition", "Soustraction"};
  static const char *const c2m[] = {"Décimal -> binaire", "Binaire -> décimal"};
  static char conv[4][1][FIELDLEN] = {{"156"}, {"10011100"}, {"9C"}, {"234"}};
  static char op[2][FIELDLEN] = {"10110", "1011"};
  static char c2e[2][FIELDLEN] = {"-37", "8"};
  static char c2d[1][FIELDLEN] = {"11011011"};
  static char fl[1][FIELDLEN] = {"0.1"};
  static const char *const l_nombre[] = {"Nombre"};
  static const char *const l_op[] = {"Nombre 1", "Nombre 2"};
  static const char *const l_c2e[] = {"Entier", "Nb de bits"};
  static const char *const l_c2d[] = {"Bits"};
  for (;;) {
    int m = ui_menu("NSI", menu, 6), k;
    if (m < 0) return;
    switch (m) {
      case 0:
        if ((k = ui_menu("Conversion", from, 4)) < 0) break;
        while (ui_form(from[k], l_nombre, conv[k], 1)) { bin_convert_explain(conv[k][0], bases[k]); ui_text("Conversion", ""); }
        break;
      case 1:
        if ((k = ui_menu("Opération posée", ops, 2)) < 0) break;
        while (ui_form(ops[k], l_op, op, 2)) { bin_op_explain(op[0], op[1], k == 1); ui_text(ops[k], ""); }
        break;
      case 2:
        if ((k = ui_menu("Complément à 2", c2m, 2)) < 0) break;
        if (k == 0) while (ui_form(c2m[0], l_c2e, c2e, 2)) { c2_encode_explain(c2e[0], c2e[1]); ui_text("Complément à 2", ""); }
        else while (ui_form(c2m[1], l_c2d, c2d, 1)) { c2_decode_explain(c2d[0]); ui_text("Complément à 2", ""); }
        break;
      case 3:
        while (ui_form("Flottant 32 bits", l_nombre, fl, 1)) { ieee_explain(fl[0]); ui_text("IEEE 754", ""); }
        break;
      case 4: quiz(); break;
      case 5:
        if ((k = ui_menu("Encodage", enc, 4)) < 0) break;
        if (k == 0) ascii_app();
        else if (k == 1) { latin1_table(); ui_text(enc[1], ""); }
        else if (k == 2) { unicode_info(); ui_text(enc[2], ""); }
        else while (ui_form(enc[3], l_ch, ch, 1)) { char_explain(ch[0]); ui_text(enc[3], ""); }
        break;
    }
  }
}
