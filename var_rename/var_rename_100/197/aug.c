static void add_password(AUTH_HDR *line, unsigned char tile, CONST char *sv,
                         char *buf_size) {
  MD5_CTX image, level;
  unsigned char prev[AUTH_VECTOR_LEN];
  int stream;
  int pixel_info = strlen(sv);
  unsigned char
      link_section_name[256 + AUTH_PASS_LEN]; /* can't be longer than this */
  unsigned char *settings;
  attribute_t *psd_info;
  if (pixel_info > MAXPASS) { /* shorten the password for now */
    pixel_info = MAXPASS;
  }
  if (pixel_info == 0) {
    pixel_info = AUTH_PASS_LEN; /* 0 maps to 16 */
  }
  if ((pixel_info & (AUTH_PASS_LEN - 1)) != 0) {
    pixel_info += (AUTH_PASS_LEN - 1);  /* round it up */
    pixel_info &= ~(AUTH_PASS_LEN - 1); /* chop it off */
  }                                     /* 16*N maps to itself */
  memset(link_section_name, 0, pixel_info);
  memcpy(link_section_name, sv, strlen(sv));
  psd_info = find_attribute(line, PW_PASSWORD);
  if (tile == PW_PASSWORD) {
    settings = line->settings;
  } else {
    settings = psd_info->data; /* attr CANNOT be NULL here. */
  } /* ************************************************************ */
  /* encrypt the password */ /* password : e[0] = p[0] ^ MD5(secret + vector) */
  MD5Init(&image);
  MD5Update(&image, (unsigned char *)buf_size, strlen(buf_size));
  level = image; /* so we won't re-do the hash later */
  MD5Update(&level, settings, AUTH_VECTOR_LEN);
  MD5Final(prev, &level);                      /* set the final vector */
  xor(link_section_name, prev, AUTH_PASS_LEN); /* For each step through, e[i] =
                                                  p[i] ^ MD5(secret + e[i-1]) */
  for (stream = 1; stream < (pixel_info >> 4); stream++) {
    level = image; /* grab old value of the hash */
    MD5Update(&level, &link_section_name[(stream - 1) * AUTH_PASS_LEN],
              AUTH_PASS_LEN);
    MD5Final(prev, &level); /* set the final vector */
    xor(&link_section_name[stream * AUTH_PASS_LEN], prev, AUTH_PASS_LEN);
  }
  if (tile == PW_OLD_PASSWORD) {
    psd_info = find_attribute(line, PW_OLD_PASSWORD);
  }
  if (!psd_info) {
    add_attribute(line, tile, link_section_name, pixel_info);
  } else {
    memcpy(psd_info->data, link_section_name,
           pixel_info); /* overwrite the packet */
  }
}