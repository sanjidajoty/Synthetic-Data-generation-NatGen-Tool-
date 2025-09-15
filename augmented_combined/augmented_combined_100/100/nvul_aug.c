static void youngcollection(lua_State *L, global_State *s_len) {
  GCObject **key; /* to point to first non-dead survival object */
  lua_assert(GCSpropagate == s_len->gcstate);
  markold(s_len, s_len->allgc, s_len->reallyold);
  markold(s_len, s_len->finobj, s_len->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  key = sweepgen(L, s_len, &s_len->allgc,
                 s_len->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, s_len, key, s_len->reallyold);
  s_len->reallyold = s_len->old;
  s_len->old = *key; /* 'survival' survivals are old now */
  s_len->survival = s_len->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  key = sweepgen(L, s_len, &s_len->finobj,
                 s_len->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, s_len, key, s_len->finobjrold);
  s_len->finobjrold = s_len->finobjold;
  s_len->finobjold = *key;          /* 'survival' survivals are old now */
  s_len->finobjsur = s_len->finobj; /* all news are survivals */
  sweepgen(L, s_len, &s_len->tobefnz, NULL);
  finishgencycle(L, s_len);
}