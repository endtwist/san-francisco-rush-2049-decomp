/* Rush2049-Win/src/scene.h — STAND-IN scene renderer (port of
 * Rendering/SceneAssets.swift + the stand-in path of Rendering/Renderer.swift):
 * the extracted venue mesh and the 13 car meshes drawn at the poses the ROM
 * physics writes to the mirror, with a host chase camera. Not the game's draw
 * code (that is the HLE path, hle.h). */
#ifndef RUSH_SCENE_H
#define RUSH_SCENE_H
#include "vmath.h"

typedef struct { int body; V3 pos, fwd, left, up; } CarPose;

int  scene_init(void);                  /* GL context current; 0 ok */
int  scene_load_venue(const char *mesh); /* <mesh>_mesh.json + <mesh>_textures.json; 0 ok */
/* draw the venue + cars with the chase camera on poses[player] (W x H pixels;
 * caller cleared the framebuffer). orbit: free overview camera. */
void scene_draw(const CarPose *poses, int n, int player, int orbit, float dt, int W, int H);

#endif
