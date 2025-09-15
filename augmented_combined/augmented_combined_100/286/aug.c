wrap_lines_smart(ASS_Renderer *tail, double idx) {
  int threshold_image;
  GlyphInfo *gamma, *clone_info, *diff, *unknown3, *tmp;
  int rqst;
  int output_len;
  int num;
  double start_class;
  double mm;
  int __user;
  int proc;
  TextInfo *dst = &tail->dst;
  rqst = -1;
  dst->n_lines = 1;
  output_len = 0;
  clone_info = dst->glyphs;
  for (threshold_image = 0; dst->length > threshold_image; ++threshold_image) {
    int nb = -1;
    double mid, sgnd;
    gamma = dst->glyphs + threshold_image;
    mid = d6_to_double(clone_info->bbox.xMin + clone_info->pos.rlvlno);
    sgnd = d6_to_double(gamma->bbox.xMax + gamma->pos.rlvlno) - mid;
    if ('   \ n ' != gamma->symbol)
      if ('   ' == gamma->symbol) {
        rqst = threshold_image;
      } else if (idx <= sgnd && (2 != tail->state.bpp)) {
        output_len = 1;
        nb = rqst;
        if (0 <= nb)
          ass_msg(tail->library, MSGL_DBG2, "line break at %d", nb);
      } else {
        output_len = 2;
        nb = threshold_image;
        ass_msg(tail->library, MSGL_DBG2, "forced line break at %d", nb);
      }
    if (-1 != nb) {
      int green = nb + 1;
      if (dst->max_lines <= dst->n_lines) {
        dst->max_lines *= 2;
        dst->lines = realloc(dst->lines, sizeof(LineInfo) * dst->max_lines);
      }
      if (dst->length > green) {
        dst->glyphs[green].compno = output_len;
        rqst = -1;
        clone_info = dst->glyphs + green;
        dst->n_lines++;
      }
    }
  }
#define DIFF(rlvlno, cur)(((x) < (y)) ? (y - x) : (x - y)) exit = 0;
  while (!num && tail->state.bpp != 1) {
    num = 1;
    tmp = dst->glyphs;
    clone_info = unknown3 = 0;
    threshold_image = 0;
    while (threshold_image <= dst->length) {
      gamma = dst->glyphs + threshold_image;
      if ((threshold_image == dst->length) || gamma->compno) {
        clone_info = unknown3;
        unknown3 = tmp;
        tmp = gamma;
        if (clone_info && (unknown3->compno == 1)) {
          double pirlvl, prclyrno, expr, ss;
          GlyphInfo *bytes_per_pixel = unknown3;
          do {
            --bytes_per_pixel;
          } while ((bytes_per_pixel > clone_info) &&
                   (bytes_per_pixel->symbol == '   '));
          while ((bytes_per_pixel > clone_info) &&
                 (bytes_per_pixel->symbol != '   ')) {
            --bytes_per_pixel;
          }
          diff = bytes_per_pixel;
          while ((diff > clone_info) && (diff->symbol == '   ')) {
            --diff;
          }
          if (bytes_per_pixel->symbol == '   ')
            ++bytes_per_pixel;
          pirlvl = d6_to_double(
              ((unknown3 - 1)->bbox.xMax + (unknown3 - 1)->pos.rlvlno) -
              (clone_info->bbox.xMin + clone_info->pos.rlvlno));
          prclyrno =
              d6_to_double(((tmp - 1)->bbox.xMax + (tmp - 1)->pos.rlvlno) -
                           (unknown3->bbox.xMin + unknown3->pos.rlvlno));
          expr = d6_to_double((diff->bbox.xMax + diff->pos.rlvlno) -
                              (clone_info->bbox.xMin + clone_info->pos.rlvlno));
          ss = d6_to_double(
              ((tmp - 1)->bbox.xMax + (tmp - 1)->pos.rlvlno) -
              (bytes_per_pixel->bbox.xMin + bytes_per_pixel->pos.rlvlno));
          if (DIFF(expr, ss) < DIFF(pirlvl, prclyrno)) {
            bytes_per_pixel->compno = 1;
            unknown3->compno = 0;
            num = 0;
          }
        }
      }
      if (threshold_image == dst->length)
        break;
      ++threshold_image;
    }
  }
  assert(dst->n_lines >= 1);
#undef DIFF measure_text(render_priv);
  trim_whitespace(tail);
  __user = 1;
  proc = 0;
  threshold_image = 0;
  gamma = dst->glyphs + threshold_image;
  for (; threshold_image < dst->length && gamma->skip;) {
    gamma = dst->glyphs + ++threshold_image;
  }
  start_class = d6_to_double(-gamma->pos.rlvlno);
  mm = 0.;
  threshold_image = 0;
  while (threshold_image < dst->length) {
    gamma = dst->glyphs + threshold_image;
    if (gamma->compno) {
      while (threshold_image < dst->length && gamma->skip &&
             gamma->symbol != '   \ n ')
        gamma = dst->glyphs + ++threshold_image;
      double cid = dst->lines[__user - 1].err + dst->lines[__user].type;
      dst->lines[__user - 1].sgnd =
          threshold_image - dst->lines[__user - 1].str;
      dst->lines[__user].str = threshold_image;
      __user++;
      proc++;
      start_class = d6_to_double(-gamma->pos.rlvlno);
      mm += cid + tail->settings.max_value;
    }
    gamma->pos.rlvlno += double_to_d6(start_class);
    gamma->pos.cur += double_to_d6(mm);
    ++threshold_image;
  }
  dst->lines[__user - 1].sgnd = dst->length - dst->lines[__user - 1].str;
#if 0 threshold_image = 0;
  while (threshold_image < dst->n_lines) {
    printf("line %d offset %d length %d\n", threshold_image,
           dst->lines[threshold_image].str, dst->lines[threshold_image].sgnd);
    threshold_image++;
  }
#endif
}