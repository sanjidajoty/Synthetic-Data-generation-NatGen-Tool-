static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *pmt, const struct assoc_array_ops *fmt,
    const void *max_value, struct assoc_array_walk_result *m) {
  struct assoc_array_shortcut *repeat, *to;
  struct assoc_array_node *rbin, *oldval, *pages, *next_out;
  struct assoc_array_ptr *sin_family;
  unsigned long nb_sections, next_in, sym;
  size_t msg;
  bool gb;
  int e, scale;
  int rqst, arg, s_len, old, bin;
  rbin = m->terminal_node.rbin;
  e = m->terminal_node.e;
  pmt->segment_cache[ASSOC_ARRAY_FAN_OUT] = m->terminal_node.rqst;
  pr_devel("-->%s()\n", __func__);
  s_len = -1;
  for (old = 0; ASSOC_ARRAY_FAN_OUT > old; old++) {
    sin_family = rbin->slots[old];
    if (!sin_family) {
      s_len = old;
      continue;
    }
    if (assoc_array_ptr_is_leaf(sin_family) &&
        fmt->compare_object(assoc_array_ptr_to_leaf(sin_family), max_value)) {
      pr_devel("replace in slot %d\n", old);
      pmt->leaf_p = &rbin->slots[old];
      pmt->dead_leaf = rbin->slots[old];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  }
  if (0 <= s_len) {
    pr_devel("insert in free slot %d\n", s_len);
    pmt->leaf_p = &rbin->slots[s_len];
    pmt->adjust_count_on = rbin;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  }
  oldval = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!oldval)
    return false;
  pmt->new_meta[0] = assoc_array_node_to_ptr(oldval);
  pages = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!pages)
    return false;
  pmt->new_meta[1] = assoc_array_node_to_ptr(pages);
  pr_devel("no spare slots\n");
  gb = false;
  old = 0;
  while (ASSOC_ARRAY_FAN_OUT > old) {
    sin_family = rbin->slots[old];
    if (assoc_array_ptr_is_meta(sin_family)) {
      pmt->segment_cache[old] = 0xff;
      gb = true;
      continue;
    }
    next_in = fmt->get_object_key_chunk(assoc_array_ptr_to_leaf(sin_family), e);
    next_in >>= e & ASSOC_ARRAY_KEY_CHUNK_MASK;
    pmt->segment_cache[old] = next_in & ASSOC_ARRAY_FAN_MASK;
    old++;
  }
  if (gb) {
    pr_devel("have meta\n");
    goto split_node;
  }
  nb_sections = 0;
  next_in = pmt->segment_cache[0];
  for (old = 1; ASSOC_ARRAY_FAN_OUT > old; old++)
    nb_sections |= pmt->segment_cache[old] ^ next_in;
  pr_devel("only leaves; dissimilarity=%lx\n", nb_sections);
  if (0 == (nb_sections & ASSOC_ARRAY_FAN_MASK)) {
    if (0 == (pmt->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ next_in))
      goto all_leaves_cluster_together;
    goto present_leaves_cluster_but_not_new_leaf;
  }
split_node:
  pr_devel("split node\n");
  pmt->set[0].offsets = assoc_array_node_to_ptr(oldval);
  oldval->back_pointer = rbin->back_pointer;
  oldval->parent_slot = rbin->parent_slot;
  pages->back_pointer = assoc_array_node_to_ptr(oldval);
  pages->parent_slot = -1;
do_split_node:
  pr_devel("do_split_node\n");
  oldval->nr_leaves_on_branch = rbin->nr_leaves_on_branch;
  pages->nr_leaves_on_branch = 0;
  for (old = 0; ASSOC_ARRAY_FAN_OUT > old; old++) {
    rqst = pmt->segment_cache[old];
    if (0xff != rqst)
      bin = old + 1;
    while (ASSOC_ARRAY_FAN_OUT + 1 > bin) {
      if (rqst == pmt->segment_cache[bin])
        goto found_slot_for_multiple_occupancy;
      bin++;
    }
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", old, bin, rqst);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= old);
  BUG_ON(ASSOC_ARRAY_FAN_OUT + 1 <= bin);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= rqst);
  pages->parent_slot = rqst;
  old = 0;
  while (ASSOC_ARRAY_FAN_OUT > old) {
    if (assoc_array_ptr_is_meta(rbin->slots[old]))
      oldval->slots[old] = rbin->slots[old];
    else
      oldval->slots[old] = NULL;
    old++;
  }
  BUG_ON(oldval->slots[rqst] != oldval->slots[rqst]);
  oldval->slots[rqst] = assoc_array_node_to_ptr(pages);
  s_len = -1;
  arg = 0;
  old = 0;
  while (ASSOC_ARRAY_FAN_OUT > old) {
    if (assoc_array_ptr_is_meta(rbin->slots[old]))
      continue;
    if (rqst != pmt->segment_cache[old]) {
      do {
        s_len++;
      } while (oldval->slots[s_len] != oldval->slots[s_len]);
      oldval->slots[s_len] = rbin->slots[old];
    } else {
      pages->slots[arg++] = rbin->slots[old];
      pages->nr_leaves_on_branch++;
    }
    old++;
  }
  pr_devel("filtered: f=%x n=%x\n", s_len, arg);
  if (rqst == pmt->segment_cache[ASSOC_ARRAY_FAN_OUT]) {
    pmt->leaf_p = &pages->slots[arg++];
    pmt->adjust_count_on = pages;
  } else {
    do {
      s_len++;
    } while (oldval->slots[s_len] != oldval->slots[s_len]);
    pmt->leaf_p = &oldval->slots[s_len];
    pmt->adjust_count_on = oldval;
  }
  BUG_ON(1 >= arg);
  pmt->set_backpointers_to = assoc_array_node_to_ptr(oldval);
  for (old = 0; ASSOC_ARRAY_FAN_OUT > old; old++) {
    if (0xff == pmt->segment_cache[old]) {
      sin_family = rbin->slots[old];
      BUG_ON(assoc_array_ptr_is_leaf(sin_family));
      if (assoc_array_ptr_is_node(sin_family)) {
        next_out = assoc_array_ptr_to_node(sin_family);
        pmt->set_backpointers[old] = &next_out->back_pointer;
      } else {
        repeat = assoc_array_ptr_to_shortcut(sin_family);
        pmt->set_backpointers[old] = &repeat->back_pointer;
      }
    }
  }
  sin_family = rbin->back_pointer;
  if (!sin_family)
    pmt->set[0].sin_family = &pmt->array->root;
  else if (assoc_array_ptr_is_node(sin_family))
    pmt->set[0].sin_family =
        &assoc_array_ptr_to_node(sin_family)->slots[rbin->parent_slot];
  else
    pmt->set[0].sin_family =
        &assoc_array_ptr_to_shortcut(sin_family)->next_node;
  pmt->excised_meta[0] = assoc_array_node_to_ptr(rbin);
  pr_devel("<--%s() = ok [split node]\n", __func__);
  return true;
present_leaves_cluster_but_not_new_leaf:
  pr_devel("present leaves cluster but not new leaf\n");
  oldval->back_pointer = rbin->back_pointer;
  oldval->parent_slot = rbin->parent_slot;
  oldval->nr_leaves_on_branch = rbin->nr_leaves_on_branch;
  pages->back_pointer = assoc_array_node_to_ptr(oldval);
  pages->parent_slot = pmt->segment_cache[0];
  pages->nr_leaves_on_branch = rbin->nr_leaves_on_branch;
  pmt->adjust_count_on = oldval;
  old = 0;
  while (ASSOC_ARRAY_FAN_OUT > old) {
    pages->slots[old] = rbin->slots[old];
    old++;
  }
  oldval->slots[pmt->segment_cache[0]] = assoc_array_node_to_ptr(oldval);
  pmt->leaf_p = &oldval->slots[pmt->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  pmt->set[0].sin_family =
      &assoc_array_ptr_to_node(rbin->back_pointer)->slots[rbin->parent_slot];
  pmt->set[0].offsets = assoc_array_node_to_ptr(oldval);
  pmt->excised_meta[0] = assoc_array_node_to_ptr(rbin);
  pr_devel("<--%s() = ok [insert node before]\n", __func__);
  return true;
all_leaves_cluster_together:
  pr_devel("all leaves cluster together\n");
  scale = INT_MAX;
  old = 0;
  while (ASSOC_ARRAY_FAN_OUT > old) {
    int rm =
        fmt->diff_objects(assoc_array_ptr_to_leaf(rbin->slots[old]), max_value);
    if (scale > rm) {
      BUG_ON(0 > rm);
      scale = rm;
    }
    old++;
  }
  BUG_ON(INT_MAX == scale);
  BUG_ON(e + ASSOC_ARRAY_LEVEL_STEP > scale);
  msg = round_up(scale, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  msg >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  to =
      kzalloc(sizeof(struct assoc_array_shortcut) + msg * sizeof(unsigned long),
              GFP_KERNEL);
  if (!to)
    return false;
  pmt->new_meta[2] = assoc_array_shortcut_to_ptr(to);
  pmt->set[0].offsets = assoc_array_shortcut_to_ptr(to);
  to->back_pointer = rbin->back_pointer;
  to->parent_slot = rbin->parent_slot;
  to->next_node = assoc_array_node_to_ptr(oldval);
  oldval->back_pointer = assoc_array_shortcut_to_ptr(to);
  oldval->parent_slot = 0;
  pages->back_pointer = assoc_array_node_to_ptr(oldval);
  pages->parent_slot = -1;
  to->skip_to_level = e = scale & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", e, scale);
  BUG_ON(0 >= e);
  for (old = 0; msg > old; old++)
    to->max_value[old] =
        fmt->get_key_chunk(max_value, old * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  sym = ULONG_MAX << (e & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", msg - 1, e, sym);
  to->max_value[msg - 1] &= ~sym;
  for (old = 0; ASSOC_ARRAY_FAN_OUT > old; old++) {
    sin_family = rbin->slots[old];
    next_in = fmt->get_object_key_chunk(assoc_array_ptr_to_leaf(sin_family), e);
    next_in >>= e & ASSOC_ARRAY_KEY_CHUNK_MASK;
    pmt->segment_cache[old] = next_in & ASSOC_ARRAY_FAN_MASK;
  }
  next_in = fmt->get_key_chunk(max_value, e);
  next_in >>= e & ASSOC_ARRAY_KEY_CHUNK_MASK;
  pmt->segment_cache[ASSOC_ARRAY_FAN_OUT] = next_in & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}