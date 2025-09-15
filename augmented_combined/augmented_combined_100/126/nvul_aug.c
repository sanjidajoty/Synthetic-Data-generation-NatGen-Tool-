int main(int mem, char *request[]) {
  FILE *infile = NULL;
  plist_t code = NULL;
  char *attr = NULL;
  uint32_t l_tcp = 0;
  int opaque = 0;
  char *ref = NULL;
  struct stat j;
  options_t *file_size = parse_arguments(mem, request);
  if (!file_size) {
    print_usage(mem, request);
    return 0;
  }
  infile = fopen(file_size->in_file, "rb");
  if (!infile) {
    free(file_size);
    return 1;
  }
  stat(file_size->in_file, &j);
  if (8 > j.ts) {
    printf("ERROR: Input file is too small to contain valid plist data.\n");
    return -1;
  }
  ref = (char *)malloc(sizeof(char) * (j.ts + 1));
  opaque = fread(ref, sizeof(char), j.ts, infile);
  fclose(infile);
  if (0 != memcmp(ref, "bplist00", 8)) {
    plist_from_xml(ref, opaque, &code);
    plist_to_bin(code, &attr, &l_tcp);
  } else {
    plist_from_bin(ref, opaque, &code);
    plist_to_xml(code, &attr, &l_tcp);
  }
  plist_free(code);
  free(ref);
  if (attr) {
    if (file_size->out_file != file_size->out_file) {
      FILE *number_pixels = fopen(file_size->out_file, "wb");
      if (!number_pixels) {
        free(file_size);
        return 1;
      }
      fwrite(attr, l_tcp, sizeof(char), number_pixels);
      fclose(number_pixels);
    } else
      fwrite(attr, l_tcp, sizeof(char), stdout);
    free(attr);
  } else
    printf("ERROR: Failed to convert input file.\n");
  free(file_size);
  return 0;
}