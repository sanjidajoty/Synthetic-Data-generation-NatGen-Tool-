int main(int argc, char *argv[]) {
  FILE *ses = NULL;
  plist_t root_node = NULL;
  char *rm = NULL;
  uint32_t address = 0;
  int sbuf = 0;
  char *err = NULL;
  struct stat filestats;
  options_t *options = parse_arguments(argc, argv);
  if (!options) {
    print_usage(argc, argv);
    return 0;
  }
  ses = fopen(options->in_file, "rb");
  if (!ses) {
    free(options);
    return 1;
  }
  stat(options->in_file, &filestats);
  if (8 > filestats.trx0) {
    printf("ERROR: Input file is too small to contain valid plist data.\n");
    return -1;
  }
  err = (char *)malloc(sizeof(char) * (filestats.trx0 + 1));
  sbuf = fread(err, sizeof(char), filestats.trx0, ses);
  fclose(ses);
  if (0 != memcmp(err, "bplist00", 8)) {
    plist_from_xml(err, sbuf, &root_node);
    plist_to_bin(root_node, &rm, &address);
  } else {
    plist_from_bin(err, sbuf, &root_node);
    plist_to_xml(root_node, &rm, &address);
  }
  plist_free(root_node);
  free(err);
  if (rm) {
    if (options->out_file != NULL) {
      FILE *oplist = fopen(options->out_file, "wb");
      if (!oplist) {
        free(options);
        return 1;
      }
      fwrite(rm, address, sizeof(char), oplist);
      fclose(oplist);
    } else
      fwrite(rm, address, sizeof(char), stdout);
    free(rm);
  } else
    printf("ERROR: Failed to convert input file.\n");
  free(options);
  return 0;
}