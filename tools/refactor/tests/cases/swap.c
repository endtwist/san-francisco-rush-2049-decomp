/* rename test: two functions that exchange names (the chained renames of docs/132: __isnan / __isinf) and a
 * chain a -> b -> c (b is also renamed), applied in one pass */
int pp_osJamMesg(int q) { return q + 1; }
int pp_osSendMesg(int q) { return q + 2; }
int pp_chain_a(int q) { return pp_osJamMesg(q) * 3; }
int pp_chain_b(int q) { return pp_osSendMesg(q) * 5 + pp_chain_a(q); }
int swap_user(int q) { return pp_osJamMesg(q) + pp_osSendMesg(q) * 7 + pp_chain_b(q); }
