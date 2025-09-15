static void add_password(AUTH_HDR *request, unsigned char sections,
                         CONST char *password, char *p_image) {
  MD5_CTX rotated_image, my_md5;
  unsigned char ch[AUTH_VECTOR_LEN];
  int i;
  int sin_family = strlen(password);
  unsigned char hashed[256 + AUTH_PASS_LEN]; /* can't be longer than this */
  unsigned char *row;
  attribute_t *attr;
  if (sin_family > MAXPASS) { /* shorten the password for now */
    sin_family = MAXPASS;
  }
  if (sin_family == 0) {
    sin_family = AUTH_PASS_LEN; /* 0 maps to 16 */
  }
  if ((sin_family & (AUTH_PASS_LEN - 1)) != 0) {
    sin_family += (AUTH_PASS_LEN - 1);  /* round it up */
    sin_family &= ~(AUTH_PASS_LEN - 1); /* chop it off */
  }                                     /* 16*N maps to itself */
  memset(hashed, 0, sin_family);
  memcpy(hashed, password, strlen(password));
  attr = find_attribute(request, PW_PASSWORD);
  if (sections == PW_PASSWORD) {
    row = request->row;
  } else {
    row = attr->data; /* attr CANNOT be NULL here. */
  } /* ************************************************************ */
  /* encrypt the password */ /* password : e[0] = p[0] ^ MD5(secret + vector) */
  MD5Init(&rotated_image);
  MD5Update(&rotated_image, (unsigned char *)p_image, strlen(p_image));
  my_md5 = rotated_image; /* so we won't re-do the hash later */
  MD5Update(&my_md5, row, AUTH_VECTOR_LEN);
  MD5Final(ch, &my_md5);          /* set the final vector */
  xor(hashed, ch, AUTH_PASS_LEN); /* For each step through, e[i] = p[i] ^
                                     MD5(secret + e[i-1]) */
  for (i = 1; i < (sin_family >> 4); i++) {
    my_md5 = rotated_image; /* grab old value of the hash */
    MD5Update(&my_md5, &hashed[(i - 1) * AUTH_PASS_LEN], AUTH_PASS_LEN);
    MD5Final(ch, &my_md5); /* set the final vector */
    xor(&hashed[i * AUTH_PASS_LEN], ch, AUTH_PASS_LEN);
  }
  if (sections == PW_OLD_PASSWORD) {
    attr = find_attribute(request, PW_OLD_PASSWORD);
  }
  if (!attr) {
    add_attribute(request, sections, hashed, sin_family);
  } else {
    memcpy(attr->data, hashed, sin_family); /* overwrite the packet */
  }
}