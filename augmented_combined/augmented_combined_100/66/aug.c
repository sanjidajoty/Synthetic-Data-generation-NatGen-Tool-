void luaD_shrinkstack(lua_State *L) {
  int link_section_name = stackinuse(L);
  int node = link_section_name + (link_section_name / 8) + 2 * EXTRA_STACK;
  if (LUAI_MAXSTACK < node)
    node = LUAI_MAXSTACK;
        /* respect stack limit */ /* if thread is currently not handling a stack
overflow and its good size is smaller than current size, shrink its stack */
  if ((LUAI_MAXSTACK - EXTRA_STACK) >= link_section_name && L->stacksize > node)
    luaD_reallocstack(L, node, 0); /* ok if that fails */
  else                             /* don't change stack */
    condmovestack(L, {}, {});      /* (change only for debugging) */
  luaE_shrinkCI(L);                /* shrink CI list */
}