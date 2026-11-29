#ifndef PROFILE_H
#define PROFILE_H

struct PlayerProfile {
    char name[12];
    int damage;
    int engine_level;
    int tire_level;
    int armor_level;
    int car_model;
    unsigned char reserved_20[12];
    int car_color;
    int money;
    int loan_tier;
    int loan_races_left;
    int car_value;
    int portrait;
    int points;
    int rank;
    int wins;
    int races;
    int last_income;
    int total_income;
    int market_items[4];
};

struct CarSpecification {
    char name[12];
    int purchase_price;
    char description[6][40];
    char armed_description[6][40];
    char purchase_description[6][40];
    char engine_descriptions[4][6][40];
    int engine_levels;
    int tire_levels;
    int armor_levels;
    int engine_prices[4];
    int tire_prices[4];
    int armor_prices[4];
    int repair_cost;
};

extern struct PlayerProfile player_profiles[];
extern struct CarSpecification car_specifications[];
extern int car_engine_speeds_mph[6][5];
extern int current_profile;
extern int discounted_repairs;
extern unsigned char *saved_game_buffer;
extern int game_difficulty, player_is_leader;
extern int shop_market_available;
extern int market_item_prices[4];
int prepare_market_item_prices(void);
extern int shop_warning_frames;

void read_saved_game_label(unsigned char *label, const char *filename);
int load_game_menu(void);
void save_game_menu(void);
int handle_quicksave_keys(void);
int show_sabotage_result(void);
void show_adversary_challenge(void);
int check_shop_market_access(void);
int show_insufficient_funds(int price);
int advance_profile_counter(int penalty);
int get_repair_cost(void);
void rank_player_profiles(int count);
void sort_player_profiles(int first, int last);
extern struct PlayerProfile profile_swap_buffer;
extern unsigned char race_lineups[][4];
void sort_race_lineup(int first, int last, int row);
extern unsigned char race_opponent_choices[14];
extern unsigned char race_profile_used[20];
extern unsigned char race_track_choices[3];
extern unsigned char race_signup_counts[3];
extern int previous_race_tracks[3];
void prepare_race_choices(void);
void draw_race_offers(void);
void add_random_race_signup(int chance);
void draw_multiplayer_results(void);
void draw_multiplayer_rank_rows(void);
extern int result_race_class, result_current_disqualified;
void draw_race_result_rows(int count, unsigned char *profiles);
void award_easy_race_points(int mode);
void award_medium_race_points(int mode);
void award_hard_race_points(int mode);

extern unsigned char multiplayer_race_tracks[];
extern int race_lap_count;
extern int race_lap_minutes, race_lap_seconds, race_lap_centiseconds;
extern int race_best_lap_minutes, race_best_lap_seconds, race_best_lap_centiseconds;
void draw_race_statistics(void);

#endif
