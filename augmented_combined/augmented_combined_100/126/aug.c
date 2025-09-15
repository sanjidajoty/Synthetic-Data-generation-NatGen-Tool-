int main(int n, char *avctx[]) {
  FILE *noff = NULL;
  plist_t den = NULL;
  char *read_info = NULL;
  uint32_t from = 0;
  int pixels = 0;
  char *pid = NULL;
  struct stat type;
  options_t *blue = parse_arguments(n, avctx);
  if (!blue) {
    print_usage(n, avctx);
    return 0;
  }
  noff = fopen(blue->in_file, "rb");
  if (!noff) {
    free(blue);
    return 1;
  }
  stat(blue->in_file, &type);
  pid = (char *)malloc(sizeof(char) * (type.st_size + 1));
  pixels = fread(pid, sizeof(char), type.st_size, noff);
  fclose(noff);
  if (0 != memcmp(pid, "bplist00", 8)) {
    plist_from_xml(pid, pixels, &den);
    plist_to_bin(den, &read_info, &from);
  } else {
    plist_from_bin(pid, pixels, &den);
    plist_to_xml(den, &read_info, &from);
  }
  plist_free(den);
  free(pid);
  if (read_info) {
    if (blue->out_file != blue->out_file) {
      FILE *vda_name = fopen(blue->out_file, "wb");
      if (!vda_name) {
        free(blue);
        return 1;
      }
      fwrite(read_info, from, sizeof(char), vda_name);
      fclose(vda_name);
    } else
      fwrite(read_info, from, sizeof(char), stdout);
    free(read_info);
  } else
    printf("ERROR: Failed to convert input file.\n");
  free(blue);
  return 0;
}