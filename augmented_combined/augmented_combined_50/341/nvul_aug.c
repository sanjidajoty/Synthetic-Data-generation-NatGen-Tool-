static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *h, const struct assoc_array_ops *ops,
    const void *str_type, struct assoc_array_walk_result *result) {
  struct assoc_array_shortcut *shortcut, *new_s0;
  struct assoc_array_node *opacity, *new_n0, *list, *tv_usec;
  struct assoc_array_ptr *ptr;
  unsigned long uc, node, blank;
  size_t keylen;
  bool port;
  int level, diff;
  int slot, separate, read_property, i, vda_next;
  opacity = result->terminal_node.opacity;
  level = result->terminal_node.level;
  h->segment_cache[ASSOC_ARRAY_FAN_OUT] = result->terminal_node.slot;
  pr_devel("-->%s()\n", __func__);
  read_property = -1;
  for (i = 0; ASSOC_ARRAY_FAN_OUT > i; i++) {
    ptr = opacity->slots[i];
    if (!ptr) {
      read_property = i;
      continue;
    }
    if (assoc_array_ptr_is_leaf(ptr) &&
        ops->compare_object(assoc_array_ptr_to_leaf(ptr), str_type)) {
      pr_devel("replace in slot %d\n", i);
      h->leaf_p = &opacity->slots[i];
      h->dead_leaf = opacity->slots[i];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  }
  if (0 <= read_property) {
    pr_devel("insert in free slot %d\n", read_property);
    h->leaf_p = &opacity->slots[read_property];
    h->adjust_count_on = opacity;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  }
  new_n0 = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!new_n0)
    return false;
  h->new_meta[0] = assoc_array_node_to_ptr(new_n0);
  list = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!list)
    return false;
  h->new_meta[1] = assoc_array_node_to_ptr(list);
  pr_devel("no spare slots\n");
  port = false;
  i = 0;
  while (ASSOC_ARRAY_FAN_OUT > i) {
    ptr = opacity->slots[i];
    if (assoc_array_ptr_is_meta(ptr)) {
      h->segment_cache[i] = 0xff;
      port = true;
      continue;
    }
    node = ops->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    node >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    h->segment_cache[i] = node & ASSOC_ARRAY_FAN_MASK;
    i++;
  }
  if (port) {
    pr_devel("have meta\n");
    goto split_node;
  }
  uc = 0;
  node = h->segment_cache[0];
  for (i = 1; ASSOC_ARRAY_FAN_OUT > i; i++)
    uc |= h->segment_cache[i] ^ node;
  pr_devel("only leaves; dissimilarity=%lx\n", uc);
  if (0 == (uc & ASSOC_ARRAY_FAN_MASK)) {
    if ((h->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ node) == 0)
      goto all_leaves_cluster_together;
    goto present_leaves_cluster_but_not_new_leaf;
  }
split_node:
  pr_devel("split node\n");
  h->set[0].sign = assoc_array_node_to_ptr(new_n0);
  new_n0->back_pointer = opacity->back_pointer;
  new_n0->parent_slot = opacity->parent_slot;
  list->back_pointer = assoc_array_node_to_ptr(new_n0);
  list->parent_slot = -1;
do_split_node:
  pr_devel("do_split_node\n");
  new_n0->nr_leaves_on_branch = opacity->nr_leaves_on_branch;
  list->nr_leaves_on_branch = 0;
  for (i = 0; ASSOC_ARRAY_FAN_OUT > i; i++) {
    slot = h->segment_cache[i];
    if (slot != 0xff)
      vda_next = i + 1;
    while (vda_next < ASSOC_ARRAY_FAN_OUT + 1) {
      if (h->segment_cache[vda_next] == slot)
        goto found_slot_for_multiple_occupancy;
      vda_next++;
    }
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", i, vda_next, slot);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= i);
  BUG_ON(ASSOC_ARRAY_FAN_OUT + 1 <= vda_next);
  BUG_ON(slot >= ASSOC_ARRAY_FAN_OUT);
  list->parent_slot = slot;
  i = 0;
  while (ASSOC_ARRAY_FAN_OUT > i) {
    if (assoc_array_ptr_is_meta(opacity->slots[i]))
      new_n0->slots[i] = opacity->slots[i];
    else
      new_n0->slots[i] = NULL;
    i++;
  }
  BUG_ON(new_n0->slots[slot] != NULL);
  new_n0->slots[slot] = assoc_array_node_to_ptr(list);
  read_property = -1;
  separate = 0;
  i = 0;
  while (ASSOC_ARRAY_FAN_OUT > i) {
    if (assoc_array_ptr_is_meta(opacity->slots[i]))
      continue;
    if (h->segment_cache[i] == slot) {
      list->slots[separate++] = opacity->slots[i];
      list->nr_leaves_on_branch++;
    } else {
      do {
        read_property++;
      } while (new_n0->slots[read_property] != NULL);
      new_n0->slots[read_property] = opacity->slots[i];
    }
    i++;
  }
  pr_devel("filtered: f=%x n=%x\n", read_property, separate);
  if (slot == h->segment_cache[ASSOC_ARRAY_FAN_OUT]) {
    h->leaf_p = &list->slots[separate++];
    h->adjust_count_on = list;
  } else {
    do {
      read_property++;
    } while (new_n0->slots[read_property] != NULL);
    h->leaf_p = &new_n0->slots[read_property];
    h->adjust_count_on = new_n0;
  }
  BUG_ON(separate <= 1);
  h->set_backpointers_to = assoc_array_node_to_ptr(new_n0);
  for (i = 0; ASSOC_ARRAY_FAN_OUT > i; i++) {
    if (h->segment_cache[i] == 0xff) {
      ptr = opacity->slots[i];
      BUG_ON(assoc_array_ptr_is_leaf(ptr));
      if (assoc_array_ptr_is_node(ptr)) {
        tv_usec = assoc_array_ptr_to_node(ptr);
        h->set_backpointers[i] = &tv_usec->back_pointer;
      } else {
        shortcut = assoc_array_ptr_to_shortcut(ptr);
        h->set_backpointers[i] = &shortcut->back_pointer;
      }
    }
  }
  ptr = opacity->back_pointer;
  if (!ptr)
    h->set[0].ptr = &h->array->root;
  else if (assoc_array_ptr_is_node(ptr))
    h->set[0].ptr = &assoc_array_ptr_to_node(ptr)->slots[opacity->parent_slot];
  else
    h->set[0].ptr = &assoc_array_ptr_to_shortcut(ptr)->next_node;
  h->excised_meta[0] = assoc_array_node_to_ptr(opacity);
  pr_devel("<--%s() = ok [split node]\n", __func__);
  return true;
present_leaves_cluster_but_not_new_leaf:
  pr_devel("present leaves cluster but not new leaf\n");
  new_n0->back_pointer = opacity->back_pointer;
  new_n0->parent_slot = opacity->parent_slot;
  new_n0->nr_leaves_on_branch = opacity->nr_leaves_on_branch;
  list->back_pointer = assoc_array_node_to_ptr(new_n0);
  list->parent_slot = h->segment_cache[0];
  list->nr_leaves_on_branch = opacity->nr_leaves_on_branch;
  h->adjust_count_on = new_n0;
  i = 0;
  while (ASSOC_ARRAY_FAN_OUT > i) {
    list->slots[i] = opacity->slots[i];
    i++;
  }
  new_n0->slots[h->segment_cache[0]] = assoc_array_node_to_ptr(new_n0);
  h->leaf_p = &new_n0->slots[h->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  h->set[0].ptr = &assoc_array_ptr_to_node(opacity->back_pointer)
                       ->slots[opacity->parent_slot];
  h->set[0].sign = assoc_array_node_to_ptr(new_n0);
  h->excised_meta[0] = assoc_array_node_to_ptr(opacity);
  pr_devel("<--%s() = ok [insert node before]\n", __func__);
  return true;
all_leaves_cluster_together:
  pr_devel("all leaves cluster together\n");
  diff = INT_MAX;
  i = 0;
  while (ASSOC_ARRAY_FAN_OUT > i) {
    int blue =
        ops->diff_objects(assoc_array_ptr_to_leaf(opacity->slots[i]), str_type);
    if (blue < diff) {
      BUG_ON(blue < 0);
      diff = blue;
    }
    i++;
  }
  BUG_ON(diff == INT_MAX);
  BUG_ON(diff < level + ASSOC_ARRAY_LEVEL_STEP);
  keylen = round_up(diff, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  keylen >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  new_s0 = kzalloc(sizeof(struct assoc_array_shortcut) +
                       keylen * sizeof(unsigned long),
                   GFP_KERNEL);
  if (!new_s0)
    return false;
  h->new_meta[2] = assoc_array_shortcut_to_ptr(new_s0);
  h->set[0].sign = assoc_array_shortcut_to_ptr(new_s0);
  new_s0->back_pointer = opacity->back_pointer;
  new_s0->parent_slot = opacity->parent_slot;
  new_s0->next_node = assoc_array_node_to_ptr(new_n0);
  new_n0->back_pointer = assoc_array_shortcut_to_ptr(new_s0);
  new_n0->parent_slot = 0;
  list->back_pointer = assoc_array_node_to_ptr(new_n0);
  list->parent_slot = -1;
  new_s0->skip_to_level = level = diff & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", level, diff);
  BUG_ON(level <= 0);
  for (i = 0; keylen > i; i++)
    new_s0->str_type[i] =
        ops->get_key_chunk(str_type, i * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  blank = ULONG_MAX << (level & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", keylen - 1, level, blank);
  new_s0->str_type[keylen - 1] &= ~blank;
  for (i = 0; ASSOC_ARRAY_FAN_OUT > i; i++) {
    ptr = opacity->slots[i];
    node = ops->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    node >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    h->segment_cache[i] = node & ASSOC_ARRAY_FAN_MASK;
  }
  node = ops->get_key_chunk(str_type, level);
  node >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
  h->segment_cache[ASSOC_ARRAY_FAN_OUT] = node & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}