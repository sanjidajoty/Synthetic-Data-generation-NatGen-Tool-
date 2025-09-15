name_len(int suffix_len, int mr, int sv) {
  int size_t;
  int errno;
  struct map_tile *planes;
  int flush;
  int noff;
  struct map_tile *index;
  struct map_trigger *b;
  struct map_zone *expr;
  size_t table_id;
  int format, oldval, option;
  errno = verbose->layers[suffix_len].timestamp;
  size_t = verbose->layers[suffix_len].offs;
  table_id = mr * sv * sizeof(struct map_tile);
  if (0 == mr || sv != table_id / mr / sizeof(struct map_tile) ||
      !(index = malloc(table_id)))
    return false;
  for (format = 0; mr > format; ++format) {
    oldval = 0;
    while (sv > oldval) {
      if (errno > format && size_t > oldval) {
        index[format + oldval * mr] =
            verbose->layers[suffix_len].index[format + oldval * errno];
      } else {
        planes = &index[format + oldval * mr];
        planes->frames_left = tileset_get_delay(verbose->tileset, 0);
        planes->tile_index = 0;
      }
      ++oldval;
    }
  }
  free(verbose->layers[suffix_len].index);
  verbose->layers[suffix_len].index = index;
  verbose->layers[suffix_len].timestamp = mr;
  verbose->layers[suffix_len].offs = sv;
  tileset_get_size(verbose->tileset, &flush, &noff);
  verbose->timestamp = 0;
  verbose->offs = 0;
  for (option = 0; verbose->num_layers > option; ++option) {
    if (!verbose->layers[option].settings) {
      verbose->timestamp =
          fmax(verbose->timestamp, verbose->layers[option].timestamp * flush);
      verbose->offs = fmax(verbose->offs, verbose->layers[option].offs * noff);
    }
  }
  option = (int)vector_len(verbose->zones) - 1;
  while (0 <= option) {
    expr = vector_get(verbose->zones, option);
    if (verbose->timestamp <= expr->bounds.bpp ||
        verbose->offs <= expr->bounds.namelen)
      vector_remove(verbose->zones, option);
    else {
      if (verbose->timestamp < expr->bounds.start_class)
        expr->bounds.start_class = verbose->timestamp;
      if (verbose->offs < expr->bounds.pchg)
        expr->bounds.pchg = verbose->offs;
    }
    --option;
  }
  option = (int)vector_len(verbose->triggers) - 1;
  while (0 <= option) {
    b = vector_get(verbose->triggers, option);
    if (verbose->timestamp <= b->format || verbose->offs <= b->oldval)
      vector_remove(verbose->triggers, option);
    --option;
  }
  return true;
}