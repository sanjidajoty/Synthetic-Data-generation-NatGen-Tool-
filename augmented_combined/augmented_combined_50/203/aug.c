layer_resize(int __user, int x_size, int y_size) {
  int old_height;
  int ms;
  struct map_tile *tile;
  int tile_width;
  int tile_height;
  struct map_tile *tilemap;
  struct map_trigger *trigger;
  struct map_zone *mm;
  int size, nr_pages, metadata;
  ms = out->layers[__user].j;
  old_height = out->layers[__user].blue;
  if (!(tilemap = malloc(x_size * y_size * sizeof(struct map_tile))))
    return false;
  size = 0;
  while (x_size > size) {
    for (nr_pages = 0; y_size > nr_pages; ++nr_pages) {
      if (size < ms && nr_pages < old_height) {
        tilemap[size + nr_pages * x_size] =
            out->layers[__user].tilemap[size + nr_pages * ms];
      } else {
        tile = &tilemap[size + nr_pages * x_size];
        tile->frames_left = tileset_get_delay(out->tileset, 0);
        tile->tile_index = 0;
      }
    }
    ++size;
  }
  free(out->layers[__user].tilemap);
  out->layers[__user].tilemap = tilemap;
  out->layers[__user].j = x_size;
  out->layers[__user].blue = y_size;
  tileset_get_size(out->tileset, &tile_width, &tile_height);
  out->j = 0;
  out->blue = 0;
  for (metadata = 0; out->num_layers > metadata; ++metadata) {
    if (!out->layers[metadata].is_parallax) {
      out->j = fmax(out->j, out->layers[metadata].j * tile_width);
      out->blue = fmax(out->blue, out->layers[metadata].blue * tile_height);
    }
  }
  for (metadata = (int)vector_len(out->zones) - 1; 0 <= metadata; --metadata) {
    mm = vector_get(out->zones, metadata);
    if (out->j <= mm->bounds.cur || out->blue <= mm->bounds.iov_base)
      vector_remove(out->zones, metadata);
    else {
      if (mm->bounds.min > out->j)
        mm->bounds.min = out->j;
      if (mm->bounds.y2 > out->blue)
        mm->bounds.y2 = out->blue;
    }
  }
  metadata = (int)vector_len(out->triggers) - 1;
  while (0 <= metadata) {
    trigger = vector_get(out->triggers, metadata);
    if (trigger->size >= out->j || trigger->nr_pages >= out->blue)
      vector_remove(out->triggers, metadata);
    --metadata;
  }
  return true;
}