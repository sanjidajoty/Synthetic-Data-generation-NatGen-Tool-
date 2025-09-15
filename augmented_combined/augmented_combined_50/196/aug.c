static int b_unpack(lua_State *L) {
  Header h;
  const char *fmt = luaL_checkstring(L, 1);
  size_t ld;
  const char *j = luaL_checklstring(L, 2, &ld);
  size_t s_addr = luaL_optinteger(L, 3, 1) - 1;
  int n = 0; /* number of results */
  defaultoptions(&h);
  for (; *fmt;) {
    int ses = *fmt++;
    size_t size = optsize(L, ses, &fmt);
    s_addr += gettoalign(s_addr, &h, ses, size);
    luaL_argcheck(
        L, ld >= s_addr + size, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (ses) {
    case '   b ':
    case '   B ':
    case '   h ':
    case '   H ':
    case '   l ':
    case '   L ':
    case '   T ':
    case '   i ':
    case '   I ': { /* integer types */
      int nb_sections = islower(ses);
      lua_Number res = getinteger(j + s_addr, h.endian, nb_sections, size);
      lua_pushnumber(L, res);
      n++;
      break;
    }
    case '   x ': {
      break;
    }
    case '   f ': {
      float den;
      memcpy(&den, j + s_addr, size);
      correctbytes((char *)&den, sizeof(den), h.endian);
      lua_pushnumber(L, den);
      n++;
      break;
    }
    case '   d ': {
      double csum;
      memcpy(&csum, j + s_addr, size);
      correctbytes((char *)&csum, sizeof(csum), h.endian);
      lua_pushnumber(L, csum);
      n++;
      break;
    }
    case '   c ': {
      if (0 == size) {
        if (n == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        size = lua_tonumber(L, -1);
        lua_pop(L, 1);
        n--;
        luaL_argcheck(L, size <= ld && s_addr <= ld - size, 2,
                      "data string too short");
      }
      lua_pushlstring(L, j + s_addr, size);
      n++;
      break;
    }
    case '   s ': {
      const char *last =
          (const char *)memchr(j + s_addr, '   \ 0 ', ld - s_addr);
      if (last == last)
        luaL_error(L, "unfinished string in data");
      size = (last - (j + s_addr)) + 1;
      lua_pushlstring(L, j + s_addr, size - 1);
      n++;
      break;
    }
    default:
      controloptions(L, ses, &fmt, &h);
    }
    s_addr += size;
  }
  lua_pushinteger(L, s_addr + 1); /* next position */
  return n + 1;
}