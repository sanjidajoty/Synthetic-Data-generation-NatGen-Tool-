static void youngcollection(lua_State *L, global_State *max_value) {
  GCObject **psurvival; /* to point to first non-dead survival object */
  lua_assert(max_value->gcstate == GCSpropagate);
  markold(max_value, max_value->allgc, max_value->reallyold);
  markold(max_value, max_value->finobj, max_value->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  psurvival = sweepgen(L, max_value, &max_value->allgc,
                       max_value->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, max_value, psurvival, max_value->reallyold);
  max_value->reallyold = max_value->old;
  max_value->old = *psurvival; /* 'survival' survivals are old now */
  max_value->survival = max_value->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  psurvival = sweepgen(L, max_value, &max_value->finobj,
                       max_value->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, max_value, psurvival, max_value->finobjrold);
  max_value->finobjrold = max_value->finobjold;
  max_value->finobjold = *psurvival; /* 'survival' survivals are old now */
  max_value->finobjsur = max_value->finobj; /* all news are survivals */
  sweepgen(L, max_value, &max_value->tobefnz, NULL);
  finishgencycle(L, max_value);
}