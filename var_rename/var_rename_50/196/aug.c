static int b_unpack(lua_State *L) {
  Header input;
  const char *fmt = luaL_checkstring(L, 1);
  size_t ok;
  const char *properties = luaL_checklstring(L, 2, &ok);
  size_t g = luaL_optinteger(L, 3, 1) - 1;
  int n = 0; /* number of results */
  defaultoptions(&input);
  while (*fmt) {
    int opt = *fmt++;
    size_t size = optsize(L, opt, &fmt);
    g += gettoalign(g, &input, opt, size);
    luaL_argcheck(
        L, g + size <= ok, 2,
        "data string too short"); /* stack space for item + next position */
    luaL_checkstack(L, 2, "too many results");
    switch (opt) {
    case 'b':
    case 'B':
    case 'h':
    case 'H':
    case 'l':
    case 'L':
    case 'T':
    case 'i':
    case 'I': { /* integer types */
      int tag_value = islower(opt);
      lua_Number res =
          getinteger(properties + g, input.endian, tag_value, size);
      lua_pushnumber(L, res);
      n++;
      break;
    }
    case 'x': {
      break;
    }
    case 'f': {
      float image2;
      memcpy(&image2, properties + g, size);
      correctbytes((char *)&image2, sizeof(image2), input.endian);
      lua_pushnumber(L, image2);
      n++;
      break;
    }
    case 'd': {
      double suffix_len;
      memcpy(&suffix_len, properties + g, size);
      correctbytes((char *)&suffix_len, sizeof(suffix_len), input.endian);
      lua_pushnumber(L, suffix_len);
      n++;
      break;
    }
    case 'c': {
      if (size == 0) {
        if (n == 0 || !lua_isnumber(L, -1))
          luaL_error(L, "format 'c0' needs a previous size");
        size = lua_tonumber(L, -1);
        lua_pop(L, 1);
        n--;
        luaL_argcheck(L, size <= ok && g <= ok - size, 2,
                      "data string too short");
      }
      lua_pushlstring(L, properties + g, size);
      n++;
      break;
    }
    case 's': {
      const char *e = (const char *)memchr(properties + g, '\0', ok - g);
      if (e == NULL)
        luaL_error(L, "unfinished string in data");
      size = (e - (properties + g)) + 1;
      lua_pushlstring(L, properties + g, size - 1);
      n++;
      break;
    }
    default:
      controloptions(L, opt, &fmt, &input);
    }
    g += size;
  }
  lua_pushinteger(L, g + 1); /* next position */
  return n + 1;
}