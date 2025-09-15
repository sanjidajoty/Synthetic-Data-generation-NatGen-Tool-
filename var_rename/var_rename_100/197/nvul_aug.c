static void add_password(AUTH_HDR *flags, unsigned char substrs,
                         CONST char *state, char *images) {
  MD5_CTX number_colors, next;
  unsigned char exception[AUTH_VECTOR_LEN];
  int offsets;
  int buffer = strlen(state);
  unsigned char prcvind[256 + AUTH_PASS_LEN]; /* can't be longer than this */
  unsigned char *profile;
  attribute_t *buf;
  if (buffer > MAXPASS) { /* shorten the password for now */
    buffer = MAXPASS;
  }
  if (buffer == 0) {
    buffer = AUTH_PASS_LEN; /* 0 maps to 16 */
  }
  if ((buffer & (AUTH_PASS_LEN - 1)) != 0) {
    buffer += (AUTH_PASS_LEN - 1);  /* round it up */
    buffer &= ~(AUTH_PASS_LEN - 1); /* chop it off */
  }                                 /* 16*N maps to itself */
  memset(prcvind, 0, buffer);
  memcpy(prcvind, state, buffer);
  buf = find_attribute(flags, PW_PASSWORD);
  if (substrs == PW_PASSWORD) {
    profile = flags->profile;
  } else {
    profile = buf->data; /* attr CANNOT be NULL here. */
  } /* ************************************************************ */
  /* encrypt the password */ /* password : e[0] = p[0] ^ MD5(secret + vector) */
  MD5Init(&number_colors);
  MD5Update(&number_colors, (unsigned char *)images, strlen(images));
  next = number_colors; /* so we won't re-do the hash later */
  MD5Update(&next, profile, AUTH_VECTOR_LEN);
  MD5Final(exception, &next);             /* set the final vector */
  xor(prcvind, exception, AUTH_PASS_LEN); /* For each step through, e[i] = p[i]
                                             ^ MD5(secret + e[i-1]) */
  for (offsets = 1; offsets < (buffer >> 4); offsets++) {
    next = number_colors; /* grab old value of the hash */
    MD5Update(&next, &prcvind[(offsets - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(exception, &next); /* set the final vector */
    xor(&prcvind[offsets * AUTH_PASS_LEN], exception, AUTH_PASS_LEN);
  }
  if (substrs == PW_OLD_PASSWORD) {
    buf = find_attribute(flags, PW_OLD_PASSWORD);
  }
  if (!buf) {
    add_attribute(flags, substrs, prcvind, buffer);
  } else {
    memcpy(buf->data, prcvind, buffer); /* overwrite the packet */
  }
}