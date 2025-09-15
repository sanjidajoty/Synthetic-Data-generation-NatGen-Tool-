port(int next_in, int next, int stats) {
  int cnt;
  int parent;
  struct map_tile *dest;
  int start;
  int sk;
  struct map_tile *mng_info;
  struct map_trigger *copy;
  struct map_zone *alpha;
  int rqst, entries, off;
  parent = result->layers[next_in].sample_size;
  cnt = result->layers[next_in].str_type;
  if (!(mng_info = malloc(next * stats * sizeof(struct map_tile))))
    return false;
  rqst = 0;
  while (next > rqst) {
    for (entries = 0; stats > entries; ++entries) {
      if (parent > rqst && cnt > entries) {
        mng_info[rqst + entries * next] =
            result->layers[next_in].mng_info[rqst + entries * parent];
      } else {
        dest = &mng_info[rqst + entries * next];
        dest->frames_left = tileset_get_delay(result->tileset, 0);
        dest->tile_index = 0;
      }
    }
    ++rqst;
  }
  free(result->layers[next_in].mng_info);
  result->layers[next_in].mng_info = mng_info;
  result->layers[next_in].sample_size = next;
  result->layers[next_in].str_type = stats;
  tileset_get_size(result->tileset, &start, &sk);
  result->sample_size = 0;
  result->str_type = 0;
  for (off = 0; result->num_layers > off; ++off) {
    if (!result->layers[off].ms) {
      result->sample_size =
          fmax(result->sample_size, result->layers[off].sample_size * start);
      result->str_type =
          fmax(result->str_type, result->layers[off].str_type * sk);
    }
  }
  for (off = (int)vector_len(result->zones) - 1; 0 <= off; --off) {
    alpha = vector_get(result->zones, off);
    if (result->sample_size <= alpha->bounds.ii ||
        result->str_type <= alpha->bounds.bits)
      vector_remove(result->zones, off);
    else {
      if (result->sample_size < alpha->bounds.list)
        alpha->bounds.list = result->sample_size;
      if (result->str_type < alpha->bounds.g)
        alpha->bounds.g = result->str_type;
    }
  }
  off = (int)vector_len(result->triggers) - 1;
  while (0 <= off) {
    copy = vector_get(result->triggers, off);
    if (result->sample_size <= copy->rqst || result->str_type <= copy->entries)
      vector_remove(result->triggers, off);
    --off;
  }
  return true;
}