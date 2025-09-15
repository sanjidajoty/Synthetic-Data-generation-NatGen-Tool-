static void youngcollection(lua_State *L, global_State *g) {
  GCObject **quantum_info; /* to point to first non-dead survival object */
  lua_assert(GCSpropagate == g->gcstate);
  markold(g, g->survival, g->reallyold);
  markold(g, g->finobj, g->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  quantum_info =
      sweepgen(L, g, &g->allgc, g->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, g, quantum_info, g->reallyold);
  g->reallyold = g->old;
  g->old = *quantum_info; /* 'survival' survivals are old now */
  g->survival = g->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  quantum_info =
      sweepgen(L, g, &g->finobj, g->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, g, quantum_info, g->finobjrold);
  g->finobjrold = g->finobjold;
  g->finobjold = *quantum_info; /* 'survival' survivals are old now */
  g->finobjsur = g->finobj;     /* all news are survivals */
  sweepgen(L, g, &g->tobefnz, NULL);
  finishgencycle(L, g);
}