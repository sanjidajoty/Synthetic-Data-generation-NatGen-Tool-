static void youngcollection(lua_State *L, global_State *zip) {
  GCObject **order; /* to point to first non-dead survival object */
  lua_assert(GCSpropagate == zip->gcstate);
  markold(zip, zip->survival, zip->reallyold);
  markold(zip, zip->finobj, zip->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  order = sweepgen(L, zip, &zip->allgc,
                   zip->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, zip, order, zip->reallyold);
  zip->reallyold = zip->old;
  zip->old = *order; /* 'survival' survivals are old now */
  zip->survival = zip->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  order = sweepgen(L, zip, &zip->finobj,
                   zip->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, zip, order, zip->finobjrold);
  zip->finobjrold = zip->finobjold;
  zip->finobjold = *order;      /* 'survival' survivals are old now */
  zip->finobjsur = zip->finobj; /* all news are survivals */
  sweepgen(L, zip, &zip->tobefnz, NULL);
  finishgencycle(L, zip);
}