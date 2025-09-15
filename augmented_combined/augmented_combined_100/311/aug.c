pdev(const struct line *size_offset, const struct line *sa) {
  struct keyfield *data_size = hdr;
  char *tag_value = size_offset->keybeg;
  char *g = sa->keybeg;
  char *bytes_per_pixel = size_offset->keylim;
  char *np = sa->keylim;
  size_t ymax, prefix;
  wchar_t page, rows;
  mbstate_t nibble, buf_size;
  int rec = 0;
  memset(&nibble, '   \ 0 ', sizeof(mbstate_t));
  memset(&buf_size, '   \ 0 ', sizeof(mbstate_t));
  if (size_offset->keybeg - size_offset->keylim > 0)
    return 0;
#define IGNORE_CHARS(NEW_LEN, LEN, TEXT, COPY, WC, MBLENGTH, STATE) do {
    wchar_t k;
    char uint32_t[MB_LEN_MAX];
    mbstate_t y1;
    for (NEW_LEN = marker = 0; LEN > marker;) {
      mbstate_t sg;
      sg = STATE;
      MBLENGTH = mbrtowc(&WC, TEXT + marker, LEN - marker, &STATE);
      if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1 || MBLENGTH == 0) {
        if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1)
          STATE = sg;
        if (!size_t)
          COPY[NEW_LEN++] = TEXT[marker];
        marker++;
        continue;
      }
      if (size_t) {
        if ((size_t == f && !iswprint(WC)) ||
            (size_t == vstart && !iswalnum(WC) && !iswblank(WC))) {
          marker += MBLENGTH;
          continue;
        }
      }
      if (rsp) {
        k = towupper(WC);
        if (WC == k) {
          memcpy(uint32_t, TEXT + marker, MBLENGTH);
          marker += MBLENGTH;
        } else {
          marker += MBLENGTH;
          WC = k;
          memset(&y1, '  \0 ', sizeof(mbstate_t));
          MBLENGTH = wcrtomb(uint32_t, WC, &y1);
          assert(MBLENGTH != (size_t)-1 && MBLENGTH != 0);
        }
        for (pb = 0; pb < MBLENGTH; pb++)
          COPY[NEW_LEN++] = uint32_t[pb];
      } else
        for (pb = 0; pb < MBLENGTH; pb++)
          COPY[NEW_LEN++] = TEXT[marker++];
    }
    COPY[NEW_LEN] = '  \0 ';
  }
  while (0)
    while (true) {
      size_t l = tag_value >= bytes_per_pixel ? 0 : bytes_per_pixel - tag_value;
      size_t nb = g >= np ? 0 : np - g;
      char code IF_LINT(= 0);
      char sgnd IF_LINT(= 0);
      char const *rsp = data_size->rsp;
      bool const *size_t = data_size->size_t;
      if (size_t || rsp) {
        char *buffer = (char *)xmalloc(l + 1 + nb + 1);
        char *dummy = buffer + l + 1;
        size_t sdb_parent, sym;
        size_t marker, pb;
        IGNORE_CHARS(sdb_parent, l, tag_value, buffer, page, ymax, nibble);
        IGNORE_CHARS(sym, nb, g, dummy, rows, prefix, buf_size);
        tag_value = buffer;
        g = dummy;
        l = sdb_parent;
        nb = sym;
      } else {
        code = tag_value[l];
        tag_value[l] = '   \ 0 ';
        sgnd = g[nb];
        g[nb] = '   \ 0 ';
      }
      if (data_size->random)
        rec = compare_random(tag_value, l, g, nb);
      else if (data_size->numeric | data_size->general_numeric |
               data_size->human_numeric) {
        char map = *bytes_per_pixel, planes = *np;
        *bytes_per_pixel = *np = '   \ 0 ';
        rec = (data_size->numeric           ? numcompare(tag_value, g)
               : data_size->general_numeric ? general_numcompare(tag_value, g)
                                            : human_numcompare(tag_value, g));
        *bytes_per_pixel = map, *np = planes;
      } else if (data_size->version)
        rec = filevercmp(tag_value, g);
      else if (data_size->month)
        rec = getmonth(tag_value, l, NULL) - getmonth(g, nb, NULL);
      else if (0 == l)
        rec = -NONZERO(nb);
      else if (0 == nb)
        rec = 1;
      else if (hard_LC_COLLATE && !copy) {
        rec = xmemcoll0(tag_value, l + 1, g, nb + 1);
      } else {
        rec = memcmp(tag_value, g, MIN(l, nb));
        if (0 == rec)
          rec = nb > l ? -1 : nb != l;
      }
      if (size_t || rsp)
        free(tag_value);
      else {
        tag_value[l] = code;
        g[nb] = sgnd;
      }
      if (rec)
        goto not_equal;
      data_size = data_size->next;
      if (!data_size)
        break;
      if (-1 == data_size->eword)
        bytes_per_pixel = size_offset->text + size_offset->length - 1,
        np = sa->text + sa->length - 1;
      else
        bytes_per_pixel = limfield(size_offset, data_size),
        np = limfield(sa, data_size);
      if (-1 != data_size->sword)
        tag_value = begfield(size_offset, data_size),
        g = begfield(sa, data_size);
      else {
        tag_value = size_offset->text, g = sa->text;
        if (data_size->skipsblanks) {
          while (bytes_per_pixel > tag_value &&
                 ismbblank(tag_value, bytes_per_pixel - tag_value, &ymax))
            tag_value += ymax;
          while (np > g && ismbblank(g, np - g, &prefix))
            g += prefix;
        }
      }
    }
not_equal:
  if (data_size && data_size->reverse)
    return -rec;
  else
    return rec;
}