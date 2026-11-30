#include <string.h>

extern void prepare_market_item_prices(void);
extern void show_loan_offer(void);
extern void draw_shop_continue_help(void);
extern void draw_race_statistics(void);
extern void run_racing_menu(void);
extern void run_multiplayer_menu(int choice);
extern void poll_race_controls(void);
extern void quit_race_on_ctrl_alt_del(void);

void check_shop_market_access(void) { prepare_market_item_prices(); }
void draw_market_left(void) { show_loan_offer(); }
void draw_shop_continue_panel(void) { draw_shop_continue_help(); }
void draw_statistics_background(void) { draw_race_statistics(); }
void run_singleplayer_menu(void) { run_racing_menu(); }
void run_multiplayer_menu_entry(int choice) { run_multiplayer_menu(choice); }
void race_tick_handler(void) { poll_race_controls(); }
void race_abort_handler(void) { quit_race_on_ctrl_alt_del(); }

void *memset_call(void *dst, int val, unsigned len)
{
    return memset(dst, val, len);
}

void *clear_ring(void *dst, int val, unsigned len)
{
    return memset(dst, val, len);
}
