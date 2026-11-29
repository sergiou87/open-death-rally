#ifndef MISSIONS_H
#define MISSIONS_H

extern int steroid_mission_result;
extern int hit_mission_result;
extern char hit_target_name[11];
extern char mission_result_lines[4][10][80];
extern char winning_streak_bonus_lines[6][10][80];
extern char clean_race_bonus_lines[6][10][80];
extern char elimination_bonus_lines[6][10][80];

int show_steroid_mission_result(void);
int show_hit_mission_result(void);
void show_winning_streak_bonus(void);
void show_clean_race_bonus(void);
void show_elimination_bonus(void);

#endif
