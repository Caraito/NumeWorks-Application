/* Tests des calculs, sur l'ordinateur : make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"

/* Bouchons de l'API calculatrice (rien à afficher pendant les tests). */
void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) {}
void eadk_display_draw_string(const char *t, eadk_point_t p, bool l, eadk_color_t a, eadk_color_t b) {}
static eadk_color_t pixel; /* le pixel relu par ui_event pour détecter un écran perdu */
void eadk_display_pull_rect(eadk_rect_t r, eadk_color_t *p) { *p = pixel; }
static const eadk_event_t *keys; /* touches simulées pour ui_form, puis « retour » */
static int nkeys;
eadk_event_t eadk_event_get(int32_t *t) { return nkeys > 0 ? (nkeys--, *keys++) : eadk_event_back; }
bool eadk_display_wait_for_vblank(void) { return true; }
uint32_t eadk_random(void) { return rand(); }
void eadk_backlight_set_brightness(uint8_t b) {}
uint8_t eadk_backlight_brightness(void) { return 100; }
uint32_t _eadk_timing_millis_low(void) { return 0; }
uint32_t _eadk_timing_millis_high(void) { return 0; }
float eadk_battery_voltage(void) { return 3.9f; }
bool eadk_battery_is_charging(void) { return false; }
uint8_t eadk_battery_level(void) { return 3; }

static int fails;

static void expect(const char *what, const char *needle) {
  if (!out_has(needle)) {
    fails++;
    printf("ÉCHEC %s : « %s » absent. Sortie :\n", what, needle);
    for (int i = 0; i < nout; i++) printf("  | %s\n", out[i]);
  }
}

int main(void) {
  chimie_explain("CH4+O2", "CO2+H2O");
  expect("combustion", "CH4 + 2 O2 \xe2\x86\x92 CO2 + 2 H2O");
  chimie_explain("Ca(OH)2 + HCl", "CaCl2 + H2O");
  expect("parenthèses", "Ca(OH)2 + 2 HCl");
  expect("parenthèses 2", "\xe2\x86\x92 CaCl2 + 2 H2O");
  chimie_explain("CuSO4.5H2O", "CuSO4+H2O");
  expect("hydrate", "CuSO4.5H2O \xe2\x86\x92 CuSO4 + 5 H2O");
  chimie_explain("MnO4^-+Fe^2++H^+", "Mn^2++Fe^3++H2O");
  expect("ions", "MnO4^- + 5 Fe^2+ + 8 H^+");
  expect("ions 2", "\xe2\x86\x92 Mn^2+ + 5 Fe^3+ + 4 H2O");
  expect("charges", "Charges | +17 | +17");
  chimie_explain("Fe^3+ + e^-", "Fe^2+");
  expect("électron", "Fe^3+ + e^- \xe2\x86\x92 Fe^2+");
  chimie_explain("K4[Fe(CN)6]+KMnO4+H2SO4", "KHSO4+Fe2(SO4)3+MnSO4+HNO3+CO2+H2O");
  expect("difficile", "10 K4[Fe(CN)6] + 122 KMnO4 + 299 H2SO4");
  expect("difficile 2", "162 KHSO4 + 5 Fe2(SO4)3 + 122 MnSO4 + 60");
  chimie_explain("h2o", "H2+O2");
  expect("minuscule", "majuscule");
  chimie_explain("Xy2", "X");
  expect("inconnu", "Élément inconnu : Xy");
  chimie_explain("H2", "O2");
  expect("impossible", "Impossible");
  chimie_explain("Ca(OH2", "H2O");
  expect("parenthèse", "Parenthèse non fermée");

  masse_explain("C6H12O6");
  expect("masse molaire", "M = 180.156 g/mol");
  expect("masse détail", "C | 6 | 12.011 | 72.066");
  masse_explain("Ca(OH)2");
  expect("masse parenthèses", "M = 74.092 g/mol");

  demi_explain("MnO4^-", "");
  expect("demi auto", "Couple MnO4^- / Mn^2+");
  expect("demi MnO4", "MnO4^- + 8 H^+ + 5 e^-");
  expect("demi MnO4 2", "= Mn^2+ + 4 H2O");
  demi_explain("Fe^2+", "");
  expect("demi 2 couples", "Fe^2+ appartient à 2 couples");
  expect("demi Fe3", "Fe^3+ + e^- = Fe^2+");
  expect("demi Fe", "Fe^2+ + 2 e^- = Fe");
  demi_explain("O2", "H2O");
  expect("demi manuel", "O2 + 4 H^+ + 4 e^- = 2 H2O");
  demi_explain("Zn", "Zn^2+");
  expect("demi manuel inversé", "Zn^2+ + 2 e^- = Zn");
  demi_explain("CH3CH2OH", "");
  expect("demi éthanol", "CH3COOH + 4 H^+ + 4 e^-");
  expect("demi éthanol 2", "= CH3CH2OH + H2O");
  demi_explain("Xe", "");
  expect("demi inconnu", "pas de couple");
  bilan_explain("MnO4^-", "Fe^2+");
  expect("bilan oxydant", "Oxydant | MnO4^-");
  expect("bilan facteur", "(\xc3\x97 5)");
  expect("bilan", "MnO4^- + 5 Fe^2+ + 8 H^+");
  bilan_explain("Fe^2+", "H2O2");
  expect("bilan H2O2", "Oxydant | H2O2");
  expect("bilan H2O2 éq", "H2O2 + 2 Fe^2+ + 2 H^+");
  bilan_explain("Cu", "Ag^+");
  expect("bilan métaux", "2 Ag^+ + Cu \xe2\x86\x92 2 Ag + Cu^2+");
  bilan_explain("I^-", "S2O3^2-");
  expect("bilan impossible", "Je ne trouve pas");

  avancement_explain("CH4+O2", "CO2+H2O", "2, 3");
  expect("limitant", "Réactif limitant : O2");
  expect("xmax", "x max = 1.5 mol");
  expect("en cours", "En cours | x | 2 - x | 3 - 2x | x | 2x");
  expect("final", "Final | 1.5 | 0.5 | 0 | 1.5 | 3");
  expect("x max réactif", "O2 | 3 / 2 | 1.5");
  avancement_explain("CH4+O2", "CO2+H2O", "2, 4");
  expect("stoechio", "stoechiométrique");
  avancement_explain("CH4+O2", "CO2+H2O", "2");
  expect("quantités manquantes", "au moins la quantité");

  {
    char q[5][FIELDLEN] = {"", "H2O", "9"};
    formule_explain(0, q);
    expect("n=m/M formule", "M calculée à partir de la formule H2O");
    expect("n=m/M M", "M | 18.015 | g/mol");
    expect("n=m/M", "n = 0.4996 mol");
    char d[5][FIELDLEN] = {"0.1", "", "0.01", "100"};
    formule_explain(3, d);
    expect("dilution", "V1 = 10");
    char e[5][FIELDLEN] = {"1", "", ""};
    formule_explain(1, e);
    expect("deux vides", "exactement une case");
    char ec[5][FIELDLEN] = {"", "2", "3"};
    formule_explain(4, ec);
    expect("Ec", "Ec = 9 J");
    char ev[5][FIELDLEN] = {"9", "2", ""};
    formule_explain(4, ev);
    expect("Ec -> v", "v = 3 m/s");
    char gr[5][FIELDLEN] = {"", "5.972e24", "70", "6.371e6"};
    formule_explain(9, gr);
    expect("gravitation", "F = 687.");
    char ur[5][FIELDLEN] = {"12", "", "0.5"};
    formule_explain(10, ur);
    expect("U=RI", "R = 24 \xce\xa9");
    char ph[5][FIELDLEN] = {"", "500"};
    formule_explain(16, ph);
    expect("photon eV", "E = 2.4797 eV");
    char sn[5][FIELDLEN] = {"1", "30", "1.5", ""};
    formule_explain(17, sn);
    expect("Snell", "i2 = 19.4712");
    char tot[5][FIELDLEN] = {"1.5", "60", "1", ""};
    formule_explain(17, tot);
    expect("réflexion totale", "réflexion totale");
    char cj[5][FIELDLEN] = {"", "-30", "10"};
    formule_explain(18, cj);
    expect("conjugaison", "OA' = 15 cm");
    char cf[5][FIELDLEN] = {"", "-10", "10"};
    formule_explain(18, cf);
    expect("objet au foyer", "infini");
    char w[5][FIELDLEN] = {"", "10", "5", "60"};
    formule_explain(8, w);
    expect("travail cos", "W = 25 J");
    char wa[5][FIELDLEN] = {"25", "10", "5", ""};
    formule_explain(8, wa);
    expect("travail angle", "\xce\xb1 = 60");
  }

  { /* curseur : gauche, gauche, effacer, π, droite, 1 */
    static const eadk_event_t k[] = {eadk_event_left, eadk_event_left, eadk_event_backspace, eadk_event_pi,
                                     eadk_event_right, eadk_event_one, eadk_event_exe};
    static const char *const lab[] = {"x"};
    char b[1][FIELDLEN] = {"13" "\xcf\x80" "/6"};
    keys = k; nkeys = 7;
    if (!ui_form("t", lab, b, 1) || strcmp(b[0], "13" "\xcf\x80" "/16")) { fails++; printf("ÉCHEC curseur : %s\n", b[0]); }
  }
  second_degre_explain("2", "-4", "-6");
  expect("delta", "\xce\x94 = b^2 - 4ac = (-4)^2 - 4 \xc3\x97 2 \xc3\x97 (-6) = 64");
  expect("x1", "x1 = -1");
  expect("factorisée", "f(x) = 2(x + 1)(x - 3)");
  expect("canonique", "f(x) = 2(x - 1)^2 - 8");
  expect("sommet", "Sommet S(1 ; -8) : minimum");
  expect("signe", "f(x) < 0 sur ]-1 ; 3[");
  expect("variations", "f croissante sur [1 ; +\xe2\x88\x9e[");
  expect("extremum", "Minimum de f : f(1) = -8");
  expect("tableau variations", "f(x) |   | \xe2\x86\x98 | -8 | \xe2\x86\x97 |  ");
  expect("tableau signes", "f(x) |   | + | 0 | - | 0 | + |  ");
  second_degre_explain("-1", "2", "3");
  expect("variations a<0", "f croissante sur ]-\xe2\x88\x9e ; 1]");
  second_degre_explain("1", "-2", "-1");
  expect("racine exacte", "1 - \xe2\x88\x9a" "2");
  second_degre_explain("1", "0", "-2");
  expect("racine exacte b=0", "x1 = -\xe2\x88\x9a" "2");
  second_degre_explain("2", "1", "-2");
  expect("racine exacte fraction", "(-1 - \xe2\x88\x9a" "17)/4");
  second_degre_explain("1", "2", "1");
  expect("double", "f(x) = (x + 1)^2");
  second_degre_explain("1", "0", "1");
  expect("delta négatif", "pas de racine réelle");
  second_degre_explain("0", "1", "1");
  expect("a nul", "a = 0");

  trigo_table();
  expect("trigo 30", "30\xc2\xb0 | \xcf\x80/6 | \xe2\x88\x9a" "3/2 | 1/2");
  expect("trigo 150", "150\xc2\xb0 | 5\xcf\x80/6 | -\xe2\x88\x9a" "3/2 | 1/2");
  expect("trigo 270", "270\xc2\xb0 | 3\xcf\x80/2 | 0 | -1");
  expect("trigo 315", "315\xc2\xb0 | 7\xcf\x80/4 | \xe2\x88\x9a" "2/2 | -\xe2\x88\x9a" "2/2");
  meme_point_explain("13\xcf\x80/6", "\xcf\x80/6");
  expect("même point", "13\xcf\x80/6 = \xcf\x80/6 + 2\xcf\x80 \xc3\x97 1");
  expect("principale", "a | \xcf\x80/6");
  expect("principale b", "b | \xcf\x80/6");
  meme_point_explain("-\xcf\x80/3", "5pi/3");
  expect("même point k<0", "k = (a - b) / 2\xcf\x80 = -1");
  expect("k négatif", "+ 2\xcf\x80 \xc3\x97 (-1)");
  meme_point_explain("\xcf\x80/4", "\xcf\x80/2");
  expect("différents", "points DIFFÉRENTS");
  expect("k fraction", "= -1/8");
  meme_point_explain("3\xcf\x80", "-\xcf\x80");
  expect("principale pi", "a | \xcf\x80");
  expect("principale pi b", "b | \xcf\x80");
  meme_point_explain("13/6", "\xcf\x80");
  expect("sans pi", "touche \xcf\x80");
  mesures_explain("37\xcf\x80/6");
  expect("mesure étape", "37\xcf\x80/6 = \xcf\x80/6 + 2\xcf\x80 \xc3\x97 3");
  expect("mesure positive", "Plus petite positive | \xcf\x80/6");
  expect("mesure négative", "Plus grande négative | -11\xcf\x80/6");
  expect("mesure k=-1", "-1 | -11\xcf\x80/6");
  mesures_explain("-7\xcf\x80/4");
  expect("mesure principale neg", "Mesure principale : \xcf\x80/4");
  mesures_explain("-\xcf\x80/2");
  expect("mesure positive 2", "Plus petite positive | 3\xcf\x80/2");
  mesures_explain("0\xcf\x80");
  expect("mesure nulle", "Plus grande négative | -2\xcf\x80");
  deg_rad_explain("150");
  expect("deg->rad", "= 5\xcf\x80/6 rad");
  deg_rad_explain("5\xcf\x80/6");
  expect("rad->deg", "= 150\xc2\xb0");
  deg_rad_explain("\xcf\x80/7");
  expect("rad->deg fraction", "= 180/7\xc2\xb0");
  deg_rad_explain("22,5");
  expect("deg décimal", "0.3927 rad");
  deg_rad_explain("abc");
  expect("deg erreur", "Radians : avec");
  suite_explain(false, "3", "2", "10");
  expect("arith un", "u(10) = 3 + 10 \xc3\x97 2");
  expect("arith un 2", "u(10) = 23");
  expect("arith somme", "= 143");
  suite_explain(true, "2", "3", "5");
  expect("geo un", "= 486");
  expect("geo somme", "= 728");
  expect("geo variation", "croissante");
  expect("geo termes", "3 | 54 | 3");

  if (pct_from_voltage(4.2f) != 100 || pct_from_voltage(3.82f) != 50 || pct_from_voltage(3.0f) != 0 ||
      pct_from_voltage(3.85f) != 56) {
    fails++;
    printf("ÉCHEC batterie : %d %d %d %d\n", pct_from_voltage(4.2f), pct_from_voltage(3.82f), pct_from_voltage(3.0f),
           pct_from_voltage(3.85f));
  }

  bin_convert_explain("156", 10);
  expect("dec->bin", "Binaire (2) | 1001 1100");
  expect("dec->hex", "Hexadécimal (16) | 9C");
  expect("dec->oct", "Octal (8) | 234");
  expect("divisions", "156 | 78 | 0");
  bin_convert_explain("9c", 16);
  expect("hex->dec", "Décimal (10) | 156");
  expect("hex puissances", "9x16^1 + 12x16^0");
  bin_convert_explain("102", 2);
  expect("bin invalide", "Erreur");

  bin_op_explain("10110", "1011", false);
  expect("addition", "100001");
  expect("addition vérif", "22 + 11 = 33");
  bin_op_explain("1011", "10110", true);
  expect("soustraction négative", "-1011");
  expect("soustraction vérif", "11 - 22 = -11");

  c2_encode_explain("-37", "8");
  expect("C2", "Résultat : 1101 1011");
  expect("C2 hexa", "Hexadécimal | DB");
  c2_encode_explain("200", "8");
  expect("C2 hors limites", "de -128 à 127");
  c2_decode_explain("11011011");
  expect("C2 décodage", "Valeur : -37");

  ieee_explain("0.1");
  expect("IEEE 0.1", "Hexadécimal : 3DCCCCCD");
  expect("IEEE arrondi", "Erreur d'arrondi");
  ieee_explain("-6.75");
  expect("IEEE -6.75", "Hexadécimal : C0D80000");
  expect("IEEE exact", "Représentation exacte");

  ascii_table();
  expect("ASCII plages", "65 à 90 | 41-5A | majuscules A à Z");
  expect("ASCII ligne 4x", "4x  @ A B C D E F G H I J K L M N O");
  expect("ASCII LF", "10 | LF | saut de ligne");
  derivee_locale_explain("0", "1", "-3", "2", "2");
  expect("dérivée f(a)", "f(2) = 0");
  expect("dérivée f(a+h)", "f(2 + h) = (2 + h)^2 - 3(2 + h) + 2");
  expect("dérivée développée", "= h^2 + h");
  expect("dérivée t(h)", "t(h) = h + 1");
  expect("dérivée f'(a)", "f'(2) = 1");
  expect("tangente", "y = x - 2");
  derivee_locale_explain("1", "0", "0", "0", "-1");
  expect("cube t(h)", "t(h) = h^2 - 3h + 3");
  expect("cube tangente", "y = 3x + 2");
  derivee_locale_explain("0", "0", "5", "1", "3");
  expect("affine", "f'(3) = 5");
  derivee_locale_explain("a", "0", "0", "0", "1");
  expect("dérivée erreur", "Erreur");
  derivees_regles();
  expect("dérivée racine", "\xe2\x88\x9ax | 1/(2\xe2\x88\x9ax) | [0 ; +\xe2\x88\x9e[ | ]0 ; +\xe2\x88\x9e[");
  expect("dérivée inverse", "1/x | -1/x^2 | R* | R*");
  expect("dérivée x^n négatif", "x^n | n\xc2\xb7x^(n-1) | R* | R*");
  latin1_table();
  expect("ANSI euro", "128 | 80 | \xe2\x82\xac | U+20AC");
  char_explain("U+00E9");
  expect("é UTF-8", "UTF-8 | C3 A9 (2 octets)");
  expect("é Latin-1", "ISO 8859-1 | E9");
  char_explain("Ab");
  expect("texte A", "Hexadécimal | 41");
  expect("texte b", "UTF-8 | 62 (1 octet)");
  char_explain("8364");
  expect("€ ANSI", "ANSI (1252) | 80");
  expect("€ UTF-8", "UTF-8 | E2 82 AC (3 octets)");
  {
    char g[5][FIELDLEN] = {"", "5.97e24", "6.37e6"};
    formule_explain(25, g);
    expect("champ g", "g = 9.8");
    char e[5][FIELDLEN] = {"", "1e-6", "1e-6", "1"};
    formule_explain(27, e);
    expect("Coulomb", "F = 0.009");
  }

  /* Extinction/rallumage : le contenu de l'écran change sous nos pieds -> EV_REDRAW. */
  pixel = C_HEAD;
  ui_header("Test", "");
  if (ui_event(0) == EV_REDRAW) { fails++; printf("ÉCHEC écran intact pris pour perdu\n"); }
  pixel = 0x1234;
  if (ui_event(0) != EV_REDRAW) { fails++; printf("ÉCHEC écran perdu non détecté\n"); }

  printf(fails ? "%d test(s) en échec\n" : "Tous les tests passent.\n", fails);
  return fails != 0;
}
