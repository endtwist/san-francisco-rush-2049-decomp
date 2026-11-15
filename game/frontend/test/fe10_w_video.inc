/* fe10_video.c: wrappers (prototype + R(name, call)) */
s32 fe_video_draw(u32 a0);
void fe_video_adjust(void);
R(video,    return (u32)fe_video_draw(a[0]))
R(videoadj, fe_video_adjust(); return 0)
