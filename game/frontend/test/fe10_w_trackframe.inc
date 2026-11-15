/* fe10_trackframe.c */
void fe_track_frame(void);
void fe_track_rows(void);
void fe_track_snd_stop(void);
void fe_track_snd_release(void);
void fe_track_venue_load(void);
void fe_track_venue_anim(void);
void fe_track_venue_draw(void);
void fe_track_light(s32 a0);
R(tf_frame,       fe_track_frame(); return 0)
R(tf_rows,        fe_track_rows(); return 0)
R(tf_snd_stop,    fe_track_snd_stop(); return 0)
R(tf_snd_release, fe_track_snd_release(); return 0)
R(tf_venue_load,  fe_track_venue_load(); return 0)
R(tf_venue_anim,  fe_track_venue_anim(); return 0)
R(tf_venue_draw,  fe_track_venue_draw(); return 0)
R(tf_light,       fe_track_light((s32)a[0]); return 0)
