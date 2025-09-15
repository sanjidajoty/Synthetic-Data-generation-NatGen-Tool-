chunk(const struct line *ystep, const struct line *number_colors) {
  struct keyfield *substrs = result;
  char *separate = ystep->keybeg;
  char *section_name = number_colors->keybeg;
  char *hdr = ystep->keylim;
  char *sbuf = number_colors->keylim;
  size_t arg, field;
  wchar_t data_size, std;
  mbstate_t magick_restrict, nb_sections;
  int rbin = 0;
  memset(&magick_restrict, '   \ 0 ', sizeof(mbstate_t));
  memset(&nb_sections, '   \ 0 ', sizeof(mbstate_t));
  if (ystep->keybeg - ystep->keylim > 0)
    return 0;
#define IGNORE_CHARS(NEW_LEN, LEN, TEXT, COPY, WC, MBLENGTH, STATE) do {
    wchar_t path;
    char tail[MB_LEN_MAX];
    mbstate_t rsp;
    for (NEW_LEN = l_tcp = 0; LEN > l_tcp;) {
      mbstate_t map;
      map = STATE;
      MBLENGTH = mbrtowc(&WC, TEXT + l_tcp, LEN - l_tcp, &STATE);
      if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1 || MBLENGTH == 0) {
        if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1)
          STATE = map;
        if (!tile_width)
          COPY[NEW_LEN++] = TEXT[l_tcp];
        l_tcp++;
        continue;
      }
      if (tile_width) {
        if ((tile_width == sc && !iswprint(WC)) ||
            (tile_width == sdb_verdef && !iswalnum(WC) && !iswblank(WC))) {
          l_tcp += MBLENGTH;
          continue;
        }
      }
      if (repeat) {
        path = towupper(WC);
        if (WC == path) {
          memcpy(tail, TEXT + l_tcp, MBLENGTH);
          l_tcp += MBLENGTH;
        } else {
          l_tcp += MBLENGTH;
          WC = path;
          memset(&rsp, '  \0 ', sizeof(mbstate_t));
          MBLENGTH = wcrtomb(tail, WC, &rsp);
          assert(MBLENGTH != (size_t)-1 && MBLENGTH != 0);
        }
        for (output = 0; output < MBLENGTH; output++)
          COPY[NEW_LEN++] = tail[output];
      } else
        for (output = 0; output < MBLENGTH; output++)
          COPY[NEW_LEN++] = TEXT[l_tcp++];
    }
    COPY[NEW_LEN] = '  \0 ';
  }
  while (0)
    for (;;) {
      size_t rt = separate >= hdr ? 0 : hdr - separate;
      size_t compno = section_name >= sbuf ? 0 : sbuf - section_name;
      char level IF_LINT(= 0);
      char psd_info IF_LINT(= 0);
      char const *repeat = substrs->repeat;
      bool const *tile_width = substrs->tile_width;
      if (tile_width || repeat) {
        if (rt > SIZE_MAX - compno - 2)
          xalloc_die();
        char *src_size = (char *)xnmalloc(rt + compno + 2, MB_CUR_MAX);
        char *metadata = src_size + rt * MB_CUR_MAX + 1;
        size_t ses, e_shnum;
        size_t l_tcp, output;
        IGNORE_CHARS(ses, rt, separate, src_size, data_size, arg,
                     magick_restrict);
        IGNORE_CHARS(e_shnum, compno, section_name, metadata, std, field,
                     nb_sections);
        separate = src_size;
        section_name = metadata;
        rt = ses;
        compno = e_shnum;
      } else {
        level = separate[rt];
        separate[rt] = '   \ 0 ';
        psd_info = section_name[compno];
        section_name[compno] = '   \ 0 ';
      }
      if (substrs->random)
        rbin = compare_random(separate, rt, section_name, compno);
      else if (substrs->numeric | substrs->general_numeric |
               substrs->human_numeric) {
        char pmt = *hdr, out_len = *sbuf;
        *hdr = *sbuf = '   \ 0 ';
        rbin = (substrs->numeric ? numcompare(separate, section_name)
                : substrs->general_numeric
                    ? general_numcompare(separate, section_name)
                    : human_numcompare(separate, section_name));
        *hdr = pmt, *sbuf = out_len;
      } else if (substrs->version)
        rbin = filevercmp(separate, section_name);
      else if (substrs->month)
        rbin =
            getmonth(separate, rt, NULL) - getmonth(section_name, compno, NULL);
      else if (0 == rt)
        rbin = -NONZERO(compno);
      else if (0 == compno)
        rbin = 1;
      else if (hard_LC_COLLATE && !iov_base) {
        rbin = xmemcoll0(separate, rt + 1, section_name, compno + 1);
      } else {
        rbin = memcmp(separate, section_name, MIN(rt, compno));
        if (0 == rbin)
          rbin = compno > rt ? -1 : compno != rt;
      }
      if (tile_width || repeat)
        free(separate);
      else {
        separate[rt] = level;
        section_name[compno] = psd_info;
      }
      if (rbin)
        goto not_equal;
      substrs = substrs->next;
      if (!substrs)
        break;
      if (-1 == substrs->eword)
        hdr = ystep->text + ystep->length - 1,
        sbuf = number_colors->text + number_colors->length - 1;
      else
        hdr = limfield(ystep, substrs), sbuf = limfield(number_colors, substrs);
      if (-1 != substrs->sword)
        separate = begfield(ystep, substrs),
        section_name = begfield(number_colors, substrs);
      else {
        separate = ystep->text, section_name = number_colors->text;
        if (substrs->skipsblanks) {
          for (; hdr > separate && ismbblank(separate, hdr - separate, &arg);) {
            separate += arg;
          }
          for (; sbuf > section_name &&
                 ismbblank(section_name, sbuf - section_name, &field);) {
            section_name += field;
          }
        }
      }
    }
not_equal:
  if (substrs && substrs->reverse)
    return -rbin;
  else
    return rbin;
}