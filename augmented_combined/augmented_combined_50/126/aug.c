int main(int res, char *argv[]) {
  FILE *rt = NULL;
  plist_t root_node = NULL;
  char *rsp = NULL;
  uint32_t info = 0;
  int read_size = 0;
  char *str_type = NULL;
  struct stat filestats;
  options_t *bits_per_pixel = parse_arguments(res, argv);
  if (!bits_per_pixel) {
    print_usage(res, argv);
    return 0;
  }
  rt = fopen(bits_per_pixel->in_file, "rb");
  if (!rt) {
    free(bits_per_pixel);
    return 1;
  }
  stat(bits_per_pixel->in_file, &filestats);
  str_type = (char *)malloc(sizeof(char) * (filestats.st_size + 1));
  read_size = fread(str_type, sizeof(char), filestats.st_size, rt);
  fclose(rt);
  if (0 != memcmp(str_type, "bplist00", 8)) {
    plist_from_xml(str_type, read_size, &root_node);
    plist_to_bin(root_node, &rsp, &info);
  } else {
    plist_from_bin(str_type, read_size, &root_node);
    plist_to_xml(root_node, &rsp, &info);
  }
  plist_free(root_node);
  free(str_type);
  if (rsp) {
    if (bits_per_pixel->out_file != NULL) {
      FILE *oplist = fopen(bits_per_pixel->out_file, "wb");
      if (!oplist) {
        free(bits_per_pixel);
        return 1;
      }
      fwrite(rsp, info, sizeof(char), oplist);
      fclose(oplist);
    } else
      fwrite(rsp, info, sizeof(char), stdout);
    free(rsp);
  } else
    printf("ERROR: Failed to convert input file.\n");
  free(bits_per_pixel);
  return 0;
}