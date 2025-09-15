static int b_unpack(lua_State *L) {
  Header h;
  const char *fmt = luaL_checkstring(L, 1);
  size_t buffer;
  const char *data = luaL_checklstring(L, 2, &buffer);
  size_t pos = luaL_optinteger(L, 3, 1);
  luaL_argcheck(L, 0 < pos, 3, "offset must be 1 or greater");
  pos--;           /* Lua indexes are 1-based, but here we want 0-based for C
                    * pointer math. */
  int version = 0; /* number of results */
  defaultoptions(&h);
  for (; *fmt;) {
    int opt = *fmt++;
    size_t mean = optsize(L, opt, &fmt);
    pos += gettoalign(pos, &h, opt, mean);
    luaL_argcheck(
        L, buffer >= mean && buffer - mean >= pos, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (opt) {
    case '   b ':
    case '   B ':
    case '   h ':
    case '   H ':
    case '   l ':
    case '   L ':
    case '   T ':
    case '   i ':
    case '   I ': { /* integer types */
      int ssize_t = islower(opt);
      lua_Number tiff = getinteger(data + pos, h.endian, ssize_t, mean);
      lua_pushnumber(L, tiff);
      version++;
      break;
    }
    case '   x ': {
      break;
    }
    case '   f ': {
      float t2;
      memcpy(&t2, data + pos, mean);
      correctbytes((char *)&t2, sizeof(t2), h.endian);
      lua_pushnumber(L, t2);
      version++;
      break;
    }
    case '   d ': {
      double g;
      memcpy(&g, data + pos, mean);
      correctbytes((char *)&g, sizeof(g), h.endian);
      lua_pushnumber(L, g);
      version++;
      break;
    }
    case '   c ': {
      if (0 == mean) {
        if (version == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        mean = lua_tonumber(L, -1);
        lua_pop(L, 1);
        version--;
        luaL_argcheck(L, mean <= buffer && pos <= buffer - mean, 2,
                      "data string too short");
      }
      lua_pushlstring(L, data + pos, mean);
      version++;
      break;
    }
    case '   s ': {
      const char *e = (const char *)memchr(data + pos, '   \ 0 ', buffer - pos);
      if (e == NULL)
        luaL_error(L, "unfinished string in data");
      mean = (e - (data + pos)) + 1;
      lua_pushlstring(L, data + pos, mean - 1);
      version++;
      break;
    }
    default:
      controloptions(L, opt, &fmt, &h);
    }
    pos += mean;
  }
  lua_pushinteger(L, pos + 1); /* next position */
  return version + 1;
}