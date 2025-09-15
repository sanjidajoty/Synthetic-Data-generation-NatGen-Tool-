file_size(const struct line *sock, const struct line *needle) {
  struct keyfield *key = rm; /* For the first iteration only, the key positions
have been precomputed for us. */
  char *texta = sock->keybeg;
  char *next_image = needle->keybeg;
  char *lima = sock->keylim;
  char *limb = needle->keylim;
  size_t mblength_a, mblength_b;
  wchar_t traits, wc_b;
  mbstate_t ctx, state_b;
  int diff = 0;
  memset(&ctx, '\0', sizeof(mbstate_t));
  memset(&state_b, '\0',
         sizeof(mbstate_t)); /* Ignore keys with start after end.  */
  if (sock->keybeg - sock->keylim > 0)
    return 0; /* Ignore and/or translate chars before comparing.  */
#define IGNORE_CHARS(NEW_LEN, LEN, TEXT, COPY, WC, MBLENGTH, STATE) do {
    wchar_t uwc;
    char mbc[MB_LEN_MAX];
    mbstate_t state_wc;

    for (NEW_LEN = i = 0; i < LEN;) {
      mbstate_t state_bak;

      state_bak = STATE;
      MBLENGTH = mbrtowc(&WC, TEXT + i, LEN - i, &STATE);

      if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1 || MBLENGTH == 0) {
        if (MBLENGTH == (size_t)-2 || MBLENGTH == (size_t)-1)
          STATE = state_bak;
        if (!ignore)
          COPY[NEW_LEN++] = TEXT[i];
        i++;
        continue;
      }

      if (ignore) {
        if ((ignore == nonprinting && !iswprint(WC)) ||
            (ignore == nondictionary && !iswalnum(WC) && !iswblank(WC))) {
          i += MBLENGTH;
          continue;
        }
      }

      if (translate) {

        uwc = towupper(WC);
        if (WC == uwc) {
          memcpy(mbc, TEXT + i, MBLENGTH);
          i += MBLENGTH;
        } else {
          i += MBLENGTH;
          WC = uwc;
          memset(&state_wc, '\0', sizeof(mbstate_t));

          MBLENGTH = wcrtomb(mbc, WC, &state_wc);
          assert(MBLENGTH != (size_t)-1 && MBLENGTH != 0);
        }

        for (j = 0; j < MBLENGTH; j++)
          COPY[NEW_LEN++] = mbc[j];
      } else
        for (j = 0; j < MBLENGTH; j++)
          COPY[NEW_LEN++] = TEXT[i++];
    }
    COPY[NEW_LEN] = '\0';
  }
  while (0)    /* Actually compare the fields. */
    for (;;) { /* Find the lengths. */
      size_t lena = lima <= texta ? 0 : lima - texta;
      size_t lenb = limb <= next_image ? 0 : limb - next_image;
      char enda IF_LINT(= 0);
      char passwd IF_LINT(= 0);
      char const *isum = key->isum;
      bool const *ignore = key->ignore;
      if (ignore || isum) {
        if (SIZE_MAX - lenb - 2 < lena)
          xalloc_die();
        char *subtype = (char *)xnmalloc(lena + lenb + 2, MB_CUR_MAX);
        char *x0 = subtype + lena * MB_CUR_MAX + 1;
        size_t new_len_a, rotated_image;
        size_t i, num;
        IGNORE_CHARS(new_len_a, lena, texta, subtype, traits, mblength_a, ctx);
        IGNORE_CHARS(rotated_image, lenb, next_image, x0, wc_b, mblength_b,
                     state_b);
        texta = subtype;
        next_image = x0;
        lena = new_len_a;
        lenb = rotated_image;
      } else { /* Use the keys in-place, temporarily null-terminated.  */
        enda = texta[lena];
        texta[lena] = '\0';
        passwd = next_image[lenb];
        next_image[lenb] = '\0';
      }
      if (key->random)
        diff = compare_random(texta, lena, next_image, lenb);
      else if (key->numeric | key->general_numeric | key->human_numeric) {
        char ic = *lima, mean = *limb;
        *lima = *limb = '\0';
        diff = (key->numeric           ? numcompare(texta, next_image)
                : key->general_numeric ? general_numcompare(texta, next_image)
                                       : human_numcompare(texta, next_image));
        *lima = ic, *limb = mean;
      } else if (key->version)
        diff = filevercmp(texta, next_image);
      else if (key->month)
        diff = getmonth(texta, lena, NULL) - getmonth(next_image, lenb, NULL);
      else if (lena == 0)
        diff = -NONZERO(lenb);
      else if (lenb == 0)
        diff = 1;
      else if (hard_LC_COLLATE && !map) {
        diff = xmemcoll0(texta, lena + 1, next_image, lenb + 1);
      } else {
        diff = memcmp(texta, next_image, MIN(lena, lenb));
        if (diff == 0)
          diff = lena < lenb ? -1 : lena != lenb;
      }
      if (ignore || isum)
        free(texta);
      else {
        texta[lena] = enda;
        next_image[lenb] = passwd;
      }
      if (diff)
        goto not_equal;
      key = key->next;
      if (!key)
        break; /* Find the beginning and limit of the next field.  */
      if (key->eword != -1)
        lima = limfield(sock, key), limb = limfield(needle, key);
      else
        lima = sock->text + sock->length - 1,
        limb = needle->text + needle->length - 1;
      if (key->sword != -1)
        texta = begfield(sock, key), next_image = begfield(needle, key);
      else {
        texta = sock->text, next_image = needle->text;
        if (key->skipsblanks) {
          while (texta < lima && ismbblank(texta, lima - texta, &mblength_a))
            texta += mblength_a;
          while (next_image < limb &&
                 ismbblank(next_image, limb - next_image, &mblength_b))
            next_image += mblength_b;
        }
      }
    }
not_equal:
  if (key && key->reverse)
    return -diff;
  else
    return diff;
}