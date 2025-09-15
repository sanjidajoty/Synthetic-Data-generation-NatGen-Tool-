static void youngcollection(lua_State *L, global_State *g) {
  GCObject **dir; /* to point to first non-dead survival object */
  lua_assert(GCSpropagate == g->gcstate);
  markold(g, g->allgc, g->reallyold);
  markold(g, g->finobj, g->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  dir = sweepgen(L, g, &g->allgc, g->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, g, dir, g->reallyold);
  g->reallyold = g->old;
  g->old = *dir; /* 'survival' survivals are old now */
  g->survival = g->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  dir =
      sweepgen(L, g, &g->finobj, g->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, g, dir, g->finobjrold);
  g->finobjrold = g->finobjold;
  g->finobjold = *dir;      /* 'survival' survivals are old now */
  g->finobjsur = g->finobj; /* all news are survivals */
  sweepgen(L, g, &g->tobefnz, NULL);
  finishgencycle(L, g);
}