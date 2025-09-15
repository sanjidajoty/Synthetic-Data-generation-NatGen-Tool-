static void youngcollection(lua_State *L, global_State *d) {
  GCObject **pirlvl; /* to point to first non-dead survival object */
  lua_assert(d->gcstate == GCSpropagate);
  markold(d, d->allgc, d->reallyold);
  markold(d, d->finobj, d->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  pirlvl =
      sweepgen(L, d, &d->allgc, d->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, d, pirlvl, d->reallyold);
  d->reallyold = d->old;
  d->old = *pirlvl; /* 'survival' survivals are old now */
  d->survival = d->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  pirlvl =
      sweepgen(L, d, &d->finobj, d->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, d, pirlvl, d->finobjrold);
  d->finobjrold = d->finobjold;
  d->finobjold = *pirlvl;   /* 'survival' survivals are old now */
  d->finobjsur = d->finobj; /* all news are survivals */
  sweepgen(L, d, &d->tobefnz, NULL);
  finishgencycle(L, d);
}