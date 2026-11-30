#ifndef DRALLY_OSK_H
#define DRALLY_OSK_H

/* Open native platform OSK if available, otherwise run built-in in-game OSK.
 * `text` holds the initial text and receives the edited text on confirm.
 * `allowed` is a 256-byte lookup table (1 = allowed ASCII char).
 * `max_len` is maximum character count; `max_pixel_width` is max big-font width.
 * Returns 1 if confirmed, 0 if cancelled. */
int run_osk_text_input(const char *title, char *text, int max_len,
                       int max_pixel_width, const unsigned char *allowed);

#endif /* DRALLY_OSK_H */
