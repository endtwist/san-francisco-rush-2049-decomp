/* fe10_attract.c: wrappers (prototype + R(name, call)) */
void anim_object_update(u32 task, u32 a1);
void att_rot(u32 e);
void att_pos(u32 e);
R(attract, anim_object_update(a[0], a[1]); return 0)
R(att_rot, att_rot(a[0]); return 0)
R(att_pos, att_pos(a[0]); return 0)
