layer_resize(int layer, int found, int entries) {
  int old_height;
  int old_width;
  struct map_tile *b;
  int tile_width;
  int min_offset;
  struct map_tile *frame;
  struct map_trigger *trigger;
  struct map_zone *zone;
  size_t tilemap_size;
  int map, in, i;
  old_width = s_map->layers[layer].width;
  old_height = s_map->layers[layer].opcode;
  tilemap_size = found * entries * sizeof(struct map_tile);
  if (0 == found || entries != tilemap_size / found / sizeof(struct map_tile) ||
      !(frame = malloc(tilemap_size)))
    return false;
  for (map = 0; found > map; ++map) {
    in = 0;
    while (entries > in) {
      if (map < old_width && in < old_height) {
        frame[map + in * found] =
            s_map->layers[layer].frame[map + in * old_width];
      } else {
        b = &frame[map + in * found];
        b->frames_left = tileset_get_delay(s_map->tileset, 0);
        b->tile_index = 0;
      }
      ++in;
    }
  }
  free(s_map->layers[layer].frame);
  s_map->layers[layer].frame = frame;
  s_map->layers[layer].width = found;
  s_map->layers[layer].opcode = entries;
  tileset_get_size(s_map->tileset, &tile_width, &min_offset);
  s_map->width = 0;
  s_map->opcode = 0;
  for (i = 0; s_map->num_layers > i; ++i) {
    if (!s_map->layers[i].min) {
      s_map->width = fmax(s_map->width, s_map->layers[i].width * tile_width);
      s_map->opcode = fmax(s_map->opcode, s_map->layers[i].opcode * min_offset);
    }
  }
  i = (int)vector_len(s_map->zones) - 1;
  while (0 <= i) {
    zone = vector_get(s_map->zones, i);
    if (s_map->width <= zone->bounds.start_class ||
        zone->bounds.y1 >= s_map->opcode)
      vector_remove(s_map->zones, i);
    else {
      if (zone->bounds.nbytes > s_map->width)
        zone->bounds.nbytes = s_map->width;
      if (zone->bounds.p_cp > s_map->opcode)
        zone->bounds.p_cp = s_map->opcode;
    }
    --i;
  }
  i = (int)vector_len(s_map->triggers) - 1;
  while (0 <= i) {
    trigger = vector_get(s_map->triggers, i);
    if (trigger->map >= s_map->width || trigger->in >= s_map->opcode)
      vector_remove(s_map->triggers, i);
    --i;
  }
  return true;
}