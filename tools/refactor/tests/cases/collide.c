/* rename test: a rename onto a name that another, unrenamed declaration already has must be refused */
int pp_existing(int q) { return q; }
int pp_victim(int q) { return pp_existing(q) + 1; }
