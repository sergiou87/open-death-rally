#include "music.h"
#include "soundcfg.h"

#ifdef MUSIC_PLAYER_B
void *xm_music_data = 0;
volatile unsigned char xm_start_pending = 1;
volatile unsigned char xm_current_order = 0;
unsigned xm_position_request = 0xffffffff;
#else
void *s3m_music_data = 0;
volatile unsigned char s3m_start_pending = 0;
volatile unsigned char s3m_current_order = 0;
volatile unsigned char s3m_current_row = 0;
unsigned s3m_position_request = 0xffffffff;
unsigned s3m_s0_count_a = 0;
unsigned s3m_s1_count_a = 0;
unsigned s3m_sa_count_a = 0;
unsigned s3m_sf_count_a = 0;
unsigned s3m_unhandled_count_a = 0;
#endif
