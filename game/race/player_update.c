/*
 * race_player_update — per-viewport camera and player update.
 *
 * Runs every rendered frame, from race_frame_players. In replay playback it moves
 * the viewed-car cursor (the player byte of viewport 0) to the next active car. For each viewport
 * it picks the camera view: in attract mode a random view every 2.5 to 3.5 s
 * (from a linear congruential generator, seed), and pad input cycles the
 * views. It then updates the viewport's wheel-contact average, which needs at
 * least three wheels on the ground, and places each car's model object at its
 * record position, 0.25 higher. The scan for the viewed car has no exit when no
 * car qualifies; that is the ROM's behaviour and it is kept.
 *
 * ROM: 0x800EB90C (2000 bytes)
 * Native: the viewports are views[] (the car of a viewport is View.player), the car records game_car[] (CarData: render_state is the camera view
 * mode, slot_35C the viewport of the car) and cars[] (Car), the pad words p1_cur_words / edge words, the per-viewport tables cam_hold (the fourth viewport's word is arr_801106C0[0]), vec,
 * wheel_contact_count and wheel_contact_avg, the car models models[].obj (Xform). The camera functions init_view3, profile_view_set, blink_resurrecting_cars,
 * mat3_copy are called directly; init_camera_on_track_for and setcamview_for gather the road and the profile and call the typed functions.
 *
 * dc-direct: 0x800EB690=game/camera/init_camera_on_track.c, 0x800EB028=game/camera/setcamview.c, 0x80001578=runtime/shims/shims.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef race_player_update
#undef profile_view_set
#undef mat3_copy

void race_player_update(void);
void init_view3(CarData *gc);
void pp_profile_view_set(ProfileRef *handle, u8 value);
void blink_resurrecting_cars(void);
void mat3_copy(const f32 *src, f32 *dst);
void init_camera_on_track_for(const CarData *object);   /* camera/init_camera_on_track.c */
void setcamview_for(CarData *e);                         /* camera/setcamview.c */
f32 pp_shim_viGetTimeToDeadline(void);                   /* runtime/shims/shims.c */

static u32 lcg(void)
{
    u32 x = (u32)seed.unk_0_0 * 0x41C64E6Du + 0x3039u;

    seed.unk_0_0 = (s32)x;
    return x;
}

/* the hold time of viewport s: cam_hold has three words, the fourth viewport's word is the first entry of arr_801106C0 */
static f32 *hold_time(s32 s)
{
    if (s == 3)
        return &arr_801106C0[0];
    return &NAT_AT(cam_hold, s).time;
}

static void zero_vec(vec_t *v)
{
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}

/* cvt.w.s under round-to-zero: the IDO unsigned conversion sequence of the
 * ROM (pp_f2i_u32: negative -> 0xFFFFFFFF; out of range traps on the R4300).
 * Here the operand is always in [0, 11). */
static u32 f2u_rz(f32 f)
{
    return pp_f2i_u32(f);
}

/* the cursor goes to the next car that is in the game or whose viewport is not taken */
static void viewed_car_cycle(void)
{
    s32 v = (u8)NAT_AT(views, 0).player;
    CarData *rec = &NAT_AT(game_car, v);

    rec->slot_35C = -1;
    for (;;) {
        v++;
        if (!(v < track_801527A4.nslots)) {
            v = 0;
        }
        rec = &NAT_AT(game_car, v);
        if (NAT_AT(cars, v).in_game_7C8 != 0)
            break;
        if (rec->slot_35C >= 0)
            break;
    }
    rec->slot_35C = 0;
    NAT_AT(views, 0).player = (u8)v;
}

static s32 attract_camera(CarData *rec, s32 s, s32 m)
{
    f32 clock = race_clock;
    f32 t0 = NAT_AT(unk_801106A0.last_clock, s);
    u32 r1;
    u32 r2;
    f32 a;

    if (!(*hold_time(s) < clock - t0) && !(clock < t0))
        return m;
    if (m == 4)
        return m;
    if (!(pp_shim_viGetTimeToDeadline() > 3.0f))
        return m;
    NAT_AT(unk_801106A0.last_clock, s) = race_clock;
    r1 = lcg();
    r2 = lcg();
    a = (f32)(s32)((r1 >> 16) & 0x7FFF) * 1.0f / 32768.0f;
    *hold_time(s) = (f32)(a + 2.5);
    switch (f2u_rz((f32)(s32)((r2 >> 16) & 0x7FFF) * 11.0f / 32768.0f)) {
    case 0: return 0;
    case 1: zero_vec(&NAT_AT(vec, s)); return 1;
    case 2: return m == 3 ? m : 2;
    case 3: return m == 2 ? m : 3;
    case 4: init_view3(rec); return 10;
    default:
        init_camera_on_track_for(rec);
        *hold_time(s) = 3.0f;
        return 6;
    }
}

static s32 pad_camera(PlayerRec *in, CarData *rec, s32 m)
{
    ProfileSlot *handle;

    /* the byte at +0 of the player record: the high byte of its car word */
    if (NAT_AT(finished, (u32)in->car >> 24).controller != 0 && m != 4)
        return 5;
    if (m == 4)
        return m;
    if ((in->pressed & in->edge) == 0)
        return m;
    m++;
    if (!(m < 4))
        m = 0;
    handle = in->handle_48 != NULL ? in->handle_48->object : NULL;
    if (handle != NULL && handle->next != NULL)
        pp_profile_view_set((ProfileRef *)in->handle_48, (u8)m);
    if (m == 1) {
        zero_vec(&NAT_AT(vec, rec->slot_35C));
    } else if (m == 2) {
        View *cam;

        init_view3(rec);
        cam = &NAT_AT(views, rec->slot_35C);
        cam->v84_84[0] = rec->pos[0];
        cam->v84_84[1] = rec->pos[1] + 1.0f;
        cam->v84_84[2] = rec->pos[2];
    } else if (m == 3) {
        init_view3(rec);
    }
    return m;
}

static void wheel_contacts(const Car *car, s32 s)
{
    const f32 suscomp[4] = { car->suscomp_0, car->suscomp_1_5D0, car->suscomp_2, car->suscomp_3 };
    s32 w;
    s32 n;

    NAT_AT(wheel_contact_count, s) = 0;
    NAT_AT(wheel_contact_avg, s) = 0.0f;
    for (w = 0; w < 4; w++) {
        if (car->wheel_gap[w] < 4.0f) {
            NAT_AT(wheel_contact_count, s) = (s8)(NAT_AT(wheel_contact_count, s) + 1);
            NAT_AT(wheel_contact_avg, s) = NAT_AT(wheel_contact_avg, s) + suscomp[w];
        }
    }
    n = NAT_AT(wheel_contact_count, s);
    if (n >= 3)
        NAT_AT(wheel_contact_avg, s) = NAT_AT(wheel_contact_avg, s) / (f32)n;
    else
        NAT_AT(wheel_contact_avg, s) = 0.0f;
}

/* race_player_update @ 0x800EB90C */
void race_player_update(void)
{
    s32 v;
    s32 i;

    if (game_mode == 2 && (p1_cur_words[1] & 2u) && (unk_80156998[1] & 4u))
        viewed_car_cycle();

    for (v = 0; v < nplayers; v++) {
        View *view = &NAT_AT(views, v);
        PlayerRec *in = &NAT_AT(players, v);
        u32 c = (u8)view->player;
        CarData *rec = &NAT_AT(game_car, c);
        Car *car = &NAT_AT(cars, c);
        s32 m = rec->render_state;
        s32 s = rec->slot_35C;

        if (gstate & 8u)
            m = attract_camera(rec, s, m);
        else
            m = pad_camera(in, rec, m);
        if (m != rec->render_state) {
            rec->saved_render_state = (s8)m;
            rec->render_state = (s8)m;
        }
        setcamview_for(rec);
        wheel_contacts(car, s);
    }

    blink_resurrecting_cars();
    for (i = 0; i < 6; i++) {
        Car *car = &cars[i];
        CarData *rec = &game_car[i];
        s32 model;
        Xform *obj;
        f32 y;

        if (car->in_game_7C8 == 0)
            continue;
        model = rec->model_F4;
        if (model < 0 || car->kind == 2 || car->hide_car_7DF_ != 0)
            continue;
        obj = NAT_AT(models, (s16)model).obj;
        obj->pos_x = rec->pos[0];
        obj->pos_y = rec->pos[1];
        y = obj->pos_y;          /* ROM order: y re-read before z is stored */
        obj->pos_z = rec->pos[2];
        obj->pos_y = y + 0.25f;
        mat3_copy(&rec->dr_uvs_tilt_00, obj->m);
    }
}

PPRet pp_thunk_race_player_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_player_update();
    return r;
}
const PPPortInfo pp_info_race_player_update = { "CheckCameraView", 0x800EB90Cu, "", 'v', 32, pp_thunk_race_player_update, 'h' };
