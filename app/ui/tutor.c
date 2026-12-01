/* SPDX-License-Identifier: MPL-2.0 */
/* TEUF: LOAF BREAKER's TUTORIAL taught the breaks: gone. What the rest of the UI asks of it, empty. (Part of app.c's
 * unity: included there in order.) */
static uint32_t tut_ok;
static int tut_on(void) { return 0; }
static void tut_start(void) {}
static void tut_quit(void) { set.tut = 0xFEu; }
static void tut_skip(void) {}
static void tut_frame(const brk_status_t *st) { (void)st; }
static int tut_home_stay(void) { return 0; }
static void tut_head(char *a, char *b) { a[0] = b[0] = 0; }
static void tut_leds(uint32_t *b, uint32_t *k, int playing) { (void)b; (void)k; (void)playing; }
