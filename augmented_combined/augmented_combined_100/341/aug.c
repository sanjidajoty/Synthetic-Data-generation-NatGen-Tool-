static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *maxval, const struct assoc_array_ops *ldblk,
    const void *xid, struct assoc_array_walk_result *sdb_verdef) {
  struct assoc_array_shortcut *scan, *source;
  struct assoc_array_node *threshold_image, *properties, *in, *pair;
  struct assoc_array_ptr *stride;
  unsigned long scale, klinux_errno, dev;
  size_t verbose;
  bool desc;
  int test, success;
  int timestamp, samples_per_pixel, bpp, buf_len, old;
  threshold_image = sdb_verdef->terminal_node.threshold_image;
  test = sdb_verdef->terminal_node.test;
  maxval->segment_cache[ASSOC_ARRAY_FAN_OUT] =
      sdb_verdef->terminal_node.timestamp;
  pr_devel("-->%s()\n", __func__);
  bpp = -1;
  buf_len = 0;
  while (ASSOC_ARRAY_FAN_OUT > buf_len) {
    stride = threshold_image->slots[buf_len];
    if (!stride) {
      bpp = buf_len;
      continue;
    }
    if (ldblk->compare_object(assoc_array_ptr_to_leaf(stride), xid)) {
      pr_devel("replace in slot %d\n", buf_len);
      maxval->leaf_p = &threshold_image->slots[buf_len];
      maxval->dead_leaf = threshold_image->slots[buf_len];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
    buf_len++;
  }
  if (0 <= bpp) {
    pr_devel("insert in free slot %d\n", bpp);
    maxval->leaf_p = &threshold_image->slots[bpp];
    maxval->adjust_count_on = threshold_image;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  }
  properties = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!properties)
    return false;
  maxval->new_meta[0] = assoc_array_node_to_ptr(properties);
  in = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!in)
    return false;
  maxval->new_meta[1] = assoc_array_node_to_ptr(in);
  pr_devel("no spare slots\n");
  desc = false;
  for (buf_len = 0; ASSOC_ARRAY_FAN_OUT > buf_len; buf_len++) {
    stride = threshold_image->slots[buf_len];
    if (assoc_array_ptr_is_meta(stride)) {
      maxval->segment_cache[buf_len] = 0xff;
      desc = true;
      continue;
    }
    klinux_errno =
        ldblk->get_object_key_chunk(assoc_array_ptr_to_leaf(stride), test);
    klinux_errno >>= test & ASSOC_ARRAY_KEY_CHUNK_MASK;
    maxval->segment_cache[buf_len] = klinux_errno & ASSOC_ARRAY_FAN_MASK;
  }
  if (desc) {
    pr_devel("have meta\n");
    goto split_node;
  }
  scale = 0;
  klinux_errno = maxval->segment_cache[0];
  for (buf_len = 1; ASSOC_ARRAY_FAN_OUT > buf_len; buf_len++)
    scale |= maxval->segment_cache[buf_len] ^ klinux_errno;
  pr_devel("only leaves; dissimilarity=%lx\n", scale);
  if (0 == (scale & ASSOC_ARRAY_FAN_MASK)) {
    if (0 == (maxval->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ klinux_errno))
      goto all_leaves_cluster_together;
    goto present_leaves_cluster_but_not_new_leaf;
  }
split_node:
  pr_devel("split node\n");
  maxval->set[0].str = assoc_array_node_to_ptr(properties);
  properties->back_pointer = threshold_image->back_pointer;
  properties->parent_slot = threshold_image->parent_slot;
  in->back_pointer = assoc_array_node_to_ptr(properties);
  in->parent_slot = -1;
do_split_node:
  pr_devel("do_split_node\n");
  properties->nr_leaves_on_branch = threshold_image->nr_leaves_on_branch;
  in->nr_leaves_on_branch = 0;
  for (buf_len = 0; ASSOC_ARRAY_FAN_OUT > buf_len; buf_len++) {
    timestamp = maxval->segment_cache[buf_len];
    if (0xff != timestamp)
      for (old = buf_len + 1; ASSOC_ARRAY_FAN_OUT + 1 > old; old++)
        if (timestamp == maxval->segment_cache[old])
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", buf_len, old, timestamp);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= buf_len);
  BUG_ON(ASSOC_ARRAY_FAN_OUT + 1 <= old);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= timestamp);
  in->parent_slot = timestamp;
  buf_len = 0;
  while (ASSOC_ARRAY_FAN_OUT > buf_len) {
    if (assoc_array_ptr_is_meta(threshold_image->slots[buf_len]))
      properties->slots[buf_len] = threshold_image->slots[buf_len];
    else
      properties->slots[buf_len] = NULL;
    buf_len++;
  }
  BUG_ON(properties->slots[timestamp] != properties->slots[timestamp]);
  properties->slots[timestamp] = assoc_array_node_to_ptr(in);
  bpp = -1;
  samples_per_pixel = 0;
  for (buf_len = 0; ASSOC_ARRAY_FAN_OUT > buf_len; buf_len++) {
    if (assoc_array_ptr_is_meta(threshold_image->slots[buf_len]))
      continue;
    if (timestamp != maxval->segment_cache[buf_len]) {
      do {
        bpp++;
      } while (properties->slots[bpp] != properties->slots[bpp]);
      properties->slots[bpp] = threshold_image->slots[buf_len];
    } else {
      in->slots[samples_per_pixel++] = threshold_image->slots[buf_len];
      in->nr_leaves_on_branch++;
    }
  }
  pr_devel("filtered: f=%x n=%x\n", bpp, samples_per_pixel);
  if (timestamp == maxval->segment_cache[ASSOC_ARRAY_FAN_OUT]) {
    maxval->leaf_p = &in->slots[samples_per_pixel++];
    maxval->adjust_count_on = in;
  } else {
    do {
      bpp++;
    } while (properties->slots[bpp] != properties->slots[bpp]);
    maxval->leaf_p = &properties->slots[bpp];
    maxval->adjust_count_on = properties;
  }
  BUG_ON(1 >= samples_per_pixel);
  maxval->set_backpointers_to = assoc_array_node_to_ptr(properties);
  buf_len = 0;
  while (ASSOC_ARRAY_FAN_OUT > buf_len) {
    if (0xff == maxval->segment_cache[buf_len]) {
      stride = threshold_image->slots[buf_len];
      BUG_ON(assoc_array_ptr_is_leaf(stride));
      if (assoc_array_ptr_is_node(stride)) {
        pair = assoc_array_ptr_to_node(stride);
        maxval->set_backpointers[buf_len] = &pair->back_pointer;
      } else {
        scan = assoc_array_ptr_to_shortcut(stride);
        maxval->set_backpointers[buf_len] = &scan->back_pointer;
      }
    }
    buf_len++;
  }
  stride = threshold_image->back_pointer;
  if (!stride)
    maxval->set[0].stride = &maxval->array->root;
  else if (assoc_array_ptr_is_node(stride))
    maxval->set[0].stride =
        &assoc_array_ptr_to_node(stride)->slots[threshold_image->parent_slot];
  else
    maxval->set[0].stride = &assoc_array_ptr_to_shortcut(stride)->next_node;
  maxval->excised_meta[0] = assoc_array_node_to_ptr(threshold_image);
  pr_devel("<--%s() = ok [split node]\n", __func__);
  return true;
present_leaves_cluster_but_not_new_leaf:
  pr_devel("present leaves cluster but not new leaf\n");
  properties->back_pointer = threshold_image->back_pointer;
  properties->parent_slot = threshold_image->parent_slot;
  properties->nr_leaves_on_branch = threshold_image->nr_leaves_on_branch;
  in->back_pointer = assoc_array_node_to_ptr(properties);
  in->parent_slot = maxval->segment_cache[0];
  in->nr_leaves_on_branch = threshold_image->nr_leaves_on_branch;
  maxval->adjust_count_on = properties;
  buf_len = 0;
  while (ASSOC_ARRAY_FAN_OUT > buf_len) {
    in->slots[buf_len] = threshold_image->slots[buf_len];
    buf_len++;
  }
  properties->slots[maxval->segment_cache[0]] =
      assoc_array_node_to_ptr(properties);
  maxval->leaf_p =
      &properties->slots[maxval->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  maxval->set[0].stride =
      &assoc_array_ptr_to_node(threshold_image->back_pointer)
           ->slots[threshold_image->parent_slot];
  maxval->set[0].str = assoc_array_node_to_ptr(properties);
  maxval->excised_meta[0] = assoc_array_node_to_ptr(threshold_image);
  pr_devel("<--%s() = ok [insert node before]\n", __func__);
  return true;
all_leaves_cluster_together:
  pr_devel("all leaves cluster together\n");
  success = INT_MAX;
  for (buf_len = 0; ASSOC_ARRAY_FAN_OUT > buf_len; buf_len++) {
    int entries = ldblk->diff_objects(
        assoc_array_ptr_to_leaf(threshold_image->slots[buf_len]), xid);
    if (success > entries) {
      BUG_ON(0 > entries);
      success = entries;
    }
  }
  BUG_ON(INT_MAX == success);
  BUG_ON(test + ASSOC_ARRAY_LEVEL_STEP > success);
  verbose = round_up(success, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  verbose >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  source = kzalloc(sizeof(struct assoc_array_shortcut) +
                       verbose * sizeof(unsigned long),
                   GFP_KERNEL);
  if (!source)
    return false;
  maxval->new_meta[2] = assoc_array_shortcut_to_ptr(source);
  maxval->set[0].str = assoc_array_shortcut_to_ptr(source);
  source->back_pointer = threshold_image->back_pointer;
  source->parent_slot = threshold_image->parent_slot;
  source->next_node = assoc_array_node_to_ptr(properties);
  properties->back_pointer = assoc_array_shortcut_to_ptr(source);
  properties->parent_slot = 0;
  in->back_pointer = assoc_array_node_to_ptr(properties);
  in->parent_slot = -1;
  source->skip_to_level = test = success & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", test, success);
  BUG_ON(0 >= test);
  buf_len = 0;
  while (verbose > buf_len) {
    source->xid[buf_len] =
        ldblk->get_key_chunk(xid, buf_len * ASSOC_ARRAY_KEY_CHUNK_SIZE);
    buf_len++;
  }
  dev = ULONG_MAX << (test & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", verbose - 1, test, dev);
  source->xid[verbose - 1] &= ~dev;
  buf_len = 0;
  while (ASSOC_ARRAY_FAN_OUT > buf_len) {
    stride = threshold_image->slots[buf_len];
    klinux_errno =
        ldblk->get_object_key_chunk(assoc_array_ptr_to_leaf(stride), test);
    klinux_errno >>= test & ASSOC_ARRAY_KEY_CHUNK_MASK;
    maxval->segment_cache[buf_len] = klinux_errno & ASSOC_ARRAY_FAN_MASK;
    buf_len++;
  }
  klinux_errno = ldblk->get_key_chunk(xid, test);
  klinux_errno >>= test & ASSOC_ARRAY_KEY_CHUNK_MASK;
  maxval->segment_cache[ASSOC_ARRAY_FAN_OUT] =
      klinux_errno & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}