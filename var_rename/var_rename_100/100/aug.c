static void youngcollection(lua_State *L, global_State *pixel_value) {
  GCObject **arg; /* to point to first non-dead survival object */
  lua_assert(pixel_value->gcstate == GCSpropagate);
  markold(pixel_value, pixel_value->survival, pixel_value->reallyold);
  markold(pixel_value, pixel_value->finobj, pixel_value->finobjrold);
  atomic(L); /* sweep nursery and get a pointer to its last live element */
  arg = sweepgen(L, pixel_value, &pixel_value->allgc,
                 pixel_value->survival); /* sweep 'survival' and 'old' */
  sweepgen(L, pixel_value, arg, pixel_value->reallyold);
  pixel_value->reallyold = pixel_value->old;
  pixel_value->old = *arg; /* 'survival' survivals are old now */
  pixel_value->survival = pixel_value->allgc;
      /* all news are survivals */ /* repeat for 'finobj' lists */
  arg = sweepgen(L, pixel_value, &pixel_value->finobj,
                 pixel_value->finobjsur); /* sweep 'survival' and 'old' */
  sweepgen(L, pixel_value, arg, pixel_value->finobjrold);
  pixel_value->finobjrold = pixel_value->finobjold;
  pixel_value->finobjold = *arg; /* 'survival' survivals are old now */
  pixel_value->finobjsur = pixel_value->finobj; /* all news are survivals */
  sweepgen(L, pixel_value, &pixel_value->tobefnz, NULL);
  finishgencycle(L, pixel_value);
}