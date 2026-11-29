#ifndef PARTICLE_H
#define PARTICLE_H

#pragma pack(push, 1)
struct SpriteParticle {
    int x, y;
    int x_velocity, y_velocity;
    unsigned char pixels[4][4];
    unsigned char phase;
};
#pragma pack(pop)

extern struct SpriteParticle sprite_particles[969];
extern int particle_step_count, particle_gravity;
extern unsigned char *particle_frame_buffer;

extern int particle_source_x, particle_source_y;
extern int particle_launch_index, particle_settled_count, particle_spawn_progress;
extern int particle_launch_x[100];

int update_sprite_particles(void);
void update_picture_particles(void);

#endif
