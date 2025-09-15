static void youngcollection(lua_State *L, global_State *f) {
  GCObject **psurvival; /* to point to first non-dead survival object */
  lua_assert(f->gcstate == GCSpropagate);
  markold(f, f->survival, f->reallyold);
  markold(f, f->finobj, f->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  psurvival =
      sweepgen(L, f, &f->allgc, f->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, f, psurvival, f->reallyold);
  f->reallyold = f->old;
  f->old = *psurvival; /* 'survival' survivals are old now */
  f->survival = f->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  psurvival =
      sweepgen(L, f, &f->finobj, f->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, f, psurvival, f->finobjrold);
  f->finobjrold = f->finobjold;
  f->finobjold = *psurvival; /* 'survival' survivals are old now */
  f->finobjsur = f->finobj;  /* all news are survivals */
  sweepgen(L, f, &f->tobefnz, NULL);
  finishgencycle(L, f);
}