#ifndef OBJECTS_H
#define OBJECTS_H

struct TrackObject {
    int vertex_count;
    int polygon_count;
    int vertex_x[75];
    int vertex_y[75];
    int vertex_depth[75];
    int min_x;
    int max_x;
    int min_y;
    int max_y;
    int poly_v0[100];
    int poly_v1[100];
    int poly_v2[100];
    int poly_color[100];
    int world_x;
    int world_y;
    int x;
    int y;
    int projected_x[75];
    int projected_y[75];
    int culled;
    int distance_squared;
    int render_order;
};

extern struct TrackObject track_objects[];
extern int track_object_count;
extern int track_object_index;
extern int track_vertex_index;
extern int track_render_index;
extern int track_vertex_shades[][75];
extern int track_decorations_enabled;
extern unsigned char track_shade_table_1[];
extern unsigned char track_shade_table_2[];
extern unsigned char track_shade_table_3[];

void sort_track_objects(int first, int last);
void prepare_track_object_order(void);
void update_track_object_visibility(void);
void project_track_object(void);
void draw_track_objects(void);
void compute_track_vertex_shades(void);

struct TrackDecoration {
    int width;
    int height;
    int texture_offset;
    int x;
    int y;
    int depth;
    int screen_x;
    int screen_y;
    int reserved_20;
    int object_index, polygon_index;
};
extern int track_decoration_count;
extern struct TrackDecoration track_decorations[];
extern unsigned char *track_scene_textures;
extern int track_polygon_links[][100];
extern int track_decoration_index;
void build_track_polygon_links(void);

#endif
