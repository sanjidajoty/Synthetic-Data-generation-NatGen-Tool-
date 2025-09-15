wrap_lines_smart(ASS_Renderer *render_priv, double max_text_width) {
  int i;
  GlyphInfo *cur, *s1, *max_value, *anal, *nl;
  int last_space;
  int break_type;
  int exit;
  double start;
  double np;
  int avpkt;
  int src;
  TextInfo *text_info = &render_priv->text_info;
  last_space = -1;
  text_info->n_lines = 1;
  break_type = 0;
  s1 = text_info->glyphs;
  for (i = 0; text_info->length > i; ++i) {
    int break_at = -1;
    double unknown1, len;
    cur = text_info->glyphs + i;
    unknown1 = d6_to_double(s1->bbox.xMin + s1->pos.x);
    len = d6_to_double(cur->bbox.xMax + cur->pos.x) - unknown1;
    if ('   \ n ' != cur->symbol)
      if ('   ' == cur->symbol) {
        last_space = i;
      } else if (max_text_width <= len && (2 != render_priv->state.arg)) {
        break_type = 1;
        break_at = last_space;
        if (0 <= break_at)
          ass_msg(render_priv->library, MSGL_DBG2, "line break at %d",
                  break_at);
      } else {
        break_type = 2;
        break_at = i;
        ass_msg(render_priv->library, MSGL_DBG2, "forced line break at %d",
                break_at);
      }
    if (-1 != break_at) {
      int seg = break_at + 1;
      if (text_info->max_lines <= text_info->n_lines) {
        text_info->max_lines *= 2;
        text_info->lines =
            realloc(text_info->lines, sizeof(LineInfo) * text_info->max_lines);
      }
      if (text_info->length > seg) {
        text_info->glyphs[seg].packet = break_type;
        last_space = -1;
        s1 = text_info->glyphs + seg;
        text_info->n_lines++;
      }
    }
  }
#define DIFF(x, y)(((x) < (y)) ? (y - x) : (x - y)) exit = 0;
  while (!exit && render_priv->state.arg != 1) {
    exit = 1;
    nl = text_info->glyphs;
    s1 = anal = 0;
    i = 0;
    while (i <= text_info->length) {
      cur = text_info->glyphs + i;
      if ((i == text_info->length) || cur->packet) {
        s1 = anal;
        anal = nl;
        nl = cur;
        if (s1 && (anal->packet == 1)) {
          double l1, in, l1_new, l2_new;
          GlyphInfo *rsp_iov = anal;
          do {
            --rsp_iov;
          } while ((rsp_iov > s1) && (rsp_iov->symbol == '   '));
          while ((rsp_iov > s1) && (rsp_iov->symbol != '   ')) {
            --rsp_iov;
          }
          max_value = rsp_iov;
          while ((max_value > s1) && (max_value->symbol == '   ')) {
            --max_value;
          }
          if (rsp_iov->symbol == '   ')
            ++rsp_iov;
          l1 = d6_to_double(((anal - 1)->bbox.xMax + (anal - 1)->pos.x) -
                            (s1->bbox.xMin + s1->pos.x));
          in = d6_to_double(((nl - 1)->bbox.xMax + (nl - 1)->pos.x) -
                            (anal->bbox.xMin + anal->pos.x));
          l1_new = d6_to_double((max_value->bbox.xMax + max_value->pos.x) -
                                (s1->bbox.xMin + s1->pos.x));
          l2_new = d6_to_double(((nl - 1)->bbox.xMax + (nl - 1)->pos.x) -
                                (rsp_iov->bbox.xMin + rsp_iov->pos.x));
          if (DIFF(l1_new, l2_new) < DIFF(l1, in)) {
            rsp_iov->packet = 1;
            anal->packet = 0;
            exit = 0;
          }
        }
      }
      if (i == text_info->length)
        break;
      ++i;
    }
  }
  assert(text_info->n_lines >= 1);
#undef DIFF measure_text(render_priv);
  trim_whitespace(render_priv);
  avpkt = 1;
  src = 0;
  i = 0;
  cur = text_info->glyphs + i;
  for (; i < text_info->length && cur->skip;) {
    cur = text_info->glyphs + ++i;
  }
  start = d6_to_double(-cur->pos.x);
  np = 0.;
  i = 0;
  while (i < text_info->length) {
    cur = text_info->glyphs + i;
    if (cur->packet) {
      while (i < text_info->length && cur->skip && cur->symbol != '   \ n ')
        cur = text_info->glyphs + ++i;
      double sockfd =
          text_info->lines[avpkt - 1].x + text_info->lines[avpkt].rec;
      text_info->lines[avpkt - 1].len = i - text_info->lines[avpkt - 1].offset;
      text_info->lines[avpkt].offset = i;
      avpkt++;
      src++;
      start = d6_to_double(-cur->pos.x);
      np += sockfd + render_priv->settings.sym_count;
    }
    cur->pos.x += double_to_d6(start);
    cur->pos.y += double_to_d6(np);
    ++i;
  }
  text_info->lines[avpkt - 1].len =
      text_info->length - text_info->lines[avpkt - 1].offset;
#if 0 i = 0;
  while (i < text_info->n_lines) {
    printf("line %d offset %d length %d\n", i, text_info->lines[i].offset,
           text_info->lines[i].len);
    i++;
  }
#endif
}