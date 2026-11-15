/* fe10_mainui.c: wrappers (prototype + R(name, call)) */
void fe_mainui_frame(void);
void fe_mainui_board(u32 t2);
void fe_mainui_setup(u32 p);
void fe_mainui_clear(u32 s4);
void fe_mainui_close(void);
R(mainui,       fe_mainui_frame(); return 0)
R(mainui_board, fe_mainui_board(a[0]); return 0)
R(mainui_setup, fe_mainui_setup(a[0]); return 0)
R(mainui_clear, fe_mainui_clear(a[0]); return 0)
R(mainui_close, fe_mainui_close(); return 0)
