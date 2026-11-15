/* fe10_tracksetup.c */
void fe_track_setup(void);
s32 fe_track_venue_ok(s32 venue);
s32 fe_track_row_ok(s32 k);
void fe_track_screen_objects(void);
void fe_track_venue_models(void);
R(tracksetup,          fe_track_setup(); return 0)
R(tracksetup_venue_ok, return (u32)fe_track_venue_ok((s32)a[0]))
R(tracksetup_row_ok,   return (u32)fe_track_row_ok((s32)a[0]))
R(tracksetup_objects,  fe_track_screen_objects(); return 0)
R(tracksetup_models,   fe_track_venue_models(); return 0)
