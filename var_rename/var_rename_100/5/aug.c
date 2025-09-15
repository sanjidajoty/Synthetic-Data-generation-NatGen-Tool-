static int changedline(const Proto *image_info, int green, int group) {
  while (green++ < group) {
    if (image_info->lineinfo[green] != 0)
      return (luaG_getfuncline(image_info, green - 1) !=
              luaG_getfuncline(image_info, group));
  }
  return 0; /* no line changes in the way */
}