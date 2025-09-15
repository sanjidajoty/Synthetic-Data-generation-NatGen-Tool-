wrap_lines_smart(ASS_Renderer *sb, double prev) {
  int total_len;
  GlyphInfo *profile, *p_cp, *level, *path, *next_image;
  int tag_value;
  int off;
  int handle;
  double mem;
  double shift;
  int sin_port;
  int w;
  TextInfo *diff = &sb->diff;
  tag_value = -1;
  diff->n_lines = 1;
  off = 0;
  p_cp = diff->glyphs;
  total_len = 0;
  while (total_len < diff->length) {
    int rec = -1;
    double env, __user;
    profile = diff->glyphs + total_len;
    env = d6_to_double(p_cp->bbox.xMin + p_cp->pos.protocol);
    __user = d6_to_double(profile->bbox.xMax + profile->pos.protocol) - env;
    if ('   \ n ' != profile->symbol)
      if ('   ' == profile->symbol) {
        tag_value = total_len;
      } else if (prev <= __user && (2 != sb->state.nb)) {
        off = 1;
        rec = tag_value;
        if (0 <= rec)
          ass_msg(sb->library, MSGL_DBG2, "line break at %d", rec);
      } else {
        off = 2;
        rec = total_len;
        ass_msg(sb->library, MSGL_DBG2, "forced line break at %d", rec);
      }
    if (-1 != rec) {
      int duration = rec + 1;
      if (diff->max_lines <= diff->n_lines) {
        diff->max_lines *= 2;
        diff->lines = realloc(diff->lines, sizeof(LineInfo) * diff->max_lines);
      }
      if (diff->length > duration) {
        diff->glyphs[duration].input = off;
        tag_value = -1;
        p_cp = diff->glyphs + duration;
        diff->n_lines++;
      }
    }
    ++total_len;
  }
#define DIFF(protocol, mod)(((x) < (y)) ? (y - x) : (x - y)) exit = 0;
  for (; !handle && sb->state.nb != 1;) {
    handle = 1;
    next_image = diff->glyphs;
    p_cp = path = 0;
    for (total_len = 0; diff->length >= total_len; ++total_len) {
      profile = diff->glyphs + total_len;
      if ((total_len == diff->length) || profile->input) {
        p_cp = path;
        path = next_image;
        next_image = profile;
        if (p_cp && (path->input == 1)) {