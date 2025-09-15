static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *edit, const struct assoc_array_ops *sg,
    const void *index_key, struct assoc_array_walk_result *result) {
  struct assoc_array_shortcut *shortcut, *si;
  struct assoc_array_node *to, *vda_name, *new_n1, *side;
  struct assoc_array_ptr *ptr;
  unsigned long property, bits, blank;
  size_t keylen;
  bool magick;
  int level, pb;
  int slot, next_slot, xid, retval, pixels;
  to = result->terminal_node.to;
  level = result->terminal_node.level;
  edit->segment_cache[ASSOC_ARRAY_FAN_OUT] = result->terminal_node.slot;
  pr_devel("-->%s()\n", __func__);
  xid = -1;
  retval = 0;
  while (ASSOC_ARRAY_FAN_OUT > retval) {
    ptr = to->slots[retval];
    if (!ptr) {
      xid = retval;
      continue;
    }
    if (sg->compare_object(assoc_array_ptr_to_leaf(ptr), index_key)) {
      pr_devel("replace in slot %d\n", retval);
      edit->leaf_p = &to->slots[retval];
      edit->dead_leaf = to->slots[retval];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
    retval++;
  }
  if (0 <= xid) {
    pr_devel("insert in free slot %d\n", xid);
    edit->leaf_p = &to->slots[xid];
    edit->adjust_count_on = to;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  }
  vda_name = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!vda_name)
    return false;
  edit->new_meta[0] = assoc_array_node_to_ptr(vda_name);
  new_n1 = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!new_n1)
    return false;
  edit->new_meta[1] = assoc_array_node_to_ptr(new_n1);
  pr_devel("no spare slots\n");
  magick = false;
  for (retval = 0; ASSOC_ARRAY_FAN_OUT > retval; retval++) {
    ptr = to->slots[retval];
    if (assoc_array_ptr_is_meta(ptr)) {
      edit->segment_cache[retval] = 0xff;
      magick = true;
      continue;
    }
    bits = sg->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    bits >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    edit->segment_cache[retval] = bits & ASSOC_ARRAY_FAN_MASK;
  }
  if (magick) {
    pr_devel("have meta\n");
    goto split_node;
  }
  property = 0;
  bits = edit->segment_cache[0];
  for (retval = 1; ASSOC_ARRAY_FAN_OUT > retval; retval++)
    property |= edit->segment_cache[retval] ^ bits;
  pr_devel("only leaves; dissimilarity=%lx\n", property);
  if (0 == (property & ASSOC_ARRAY_FAN_MASK)) {
    if ((edit->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ bits) == 0)
      goto all_leaves_cluster_together;
    goto present_leaves_cluster_but_not_new_leaf;
  }
split_node:
  pr_devel("split node\n");
  edit->set[0].field = assoc_array_node_to_ptr(vda_name);
  vda_name->back_pointer = to->back_pointer;
  vda_name->parent_slot = to->parent_slot;
  new_n1->back_pointer = assoc_array_node_to_ptr(vda_name);
  new_n1->parent_slot = -1;
do_split_node:
  pr_devel("do_split_node\n");
  vda_name->nr_leaves_on_branch = to->nr_leaves_on_branch;
  new_n1->nr_leaves_on_branch = 0;
  for (retval = 0; ASSOC_ARRAY_FAN_OUT > retval; retval++) {
    slot = edit->segment_cache[retval];
    if (slot != 0xff)
      for (pixels = retval + 1; pixels < ASSOC_ARRAY_FAN_OUT + 1; pixels++)
        if (edit->segment_cache[pixels] == slot)
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", retval, pixels, slot);
  BUG_ON(ASSOC_ARRAY_FAN_OUT <= retval);
  BUG_ON(ASSOC_ARRAY_FAN_OUT + 1 <= pixels);
  BUG_ON(slot >= ASSOC_ARRAY_FAN_OUT);
  new_n1->parent_slot = slot;
  retval = 0;
  while (ASSOC_ARRAY_FAN_OUT > retval) {
    if (assoc_array_ptr_is_meta(to->slots[retval]))
      vda_name->slots[retval] = to->slots[retval];
    else
      vda_name->slots[retval] = NULL;
    retval++;
  }
  BUG_ON(vda_name->slots[slot] != NULL);
  vda_name->slots[slot] = assoc_array_node_to_ptr(new_n1);
  xid = -1;
  next_slot = 0;
  for (retval = 0; ASSOC_ARRAY_FAN_OUT > retval; retval++) {
    if (assoc_array_ptr_is_meta(to->slots[retval]))
      continue;
    if (edit->segment_cache[retval] == slot) {
      new_n1->slots[next_slot++] = to->slots[retval];
      new_n1->nr_leaves_on_branch++;
    } else {
      do {
        xid++;
      } while (vda_name->slots[xid] != NULL);
      vda_name->slots[xid] = to->slots[retval];
    }
  }
  pr_devel("filtered: f=%x n=%x\n", xid, next_slot);
  if (slot == edit->segment_cache[ASSOC_ARRAY_FAN_OUT]) {
    edit->leaf_p = &new_n1->slots[next_slot++];
    edit->adjust_count_on = new_n1;
  } else {
    do {
      xid++;
    } while (vda_name->slots[xid] != NULL);
    edit->leaf_p = &vda_name->slots[xid];
    edit->adjust_count_on = vda_name;
  }
  BUG_ON(next_slot <= 1);
  edit->set_backpointers_to = assoc_array_node_to_ptr(vda_name);
  retval = 0;
  while (ASSOC_ARRAY_FAN_OUT > retval) {
    if (edit->segment_cache[retval] == 0xff) {
      ptr = to->slots[retval];
      BUG_ON(assoc_array_ptr_is_leaf(ptr));
      if (assoc_array_ptr_is_node(ptr)) {
        side = assoc_array_ptr_to_node(ptr);
        edit->set_backpointers[retval] = &side->back_pointer;
      } else {
        shortcut = assoc_array_ptr_to_shortcut(ptr);
        edit->set_backpointers[retval] = &shortcut->back_pointer;
      }
    }
    retval++;
  }
  ptr = to->back_pointer;
  if (!ptr)
    edit->set[0].ptr = &edit->array->root;
  else if (assoc_array_ptr_is_node(ptr))
    edit->set[0].ptr = &assoc_array_ptr_to_node(ptr)->slots[to->parent_slot];
  else
    edit->set[0].ptr = &assoc_array_ptr_to_shortcut(ptr)->next_node;
  edit->excised_meta[0] = assoc_array_node_to_ptr(to);
  pr_devel("<--%s() = ok [split node]\n", __func__);
  return true;
present_leaves_cluster_but_not_new_leaf:
  pr_devel("present leaves cluster but not new leaf\n");
  vda_name->back_pointer = to->back_pointer;
  vda_name->parent_slot = to->parent_slot;
  vda_name->nr_leaves_on_branch = to->nr_leaves_on_branch;
  new_n1->back_pointer = assoc_array_node_to_ptr(vda_name);
  new_n1->parent_slot = edit->segment_cache[0];
  new_n1->nr_leaves_on_branch = to->nr_leaves_on_branch;
  edit->adjust_count_on = vda_name;
  retval = 0;
  while (ASSOC_ARRAY_FAN_OUT > retval) {
    new_n1->slots[retval] = to->slots[retval];
    retval++;
  }
  vda_name->slots[edit->segment_cache[0]] = assoc_array_node_to_ptr(vda_name);
  edit->leaf_p = &vda_name->slots[edit->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  edit->set[0].ptr =
      &assoc_array_ptr_to_node(to->back_pointer)->slots[to->parent_slot];
  edit->set[0].field = assoc_array_node_to_ptr(vda_name);
  edit->excised_meta[0] = assoc_array_node_to_ptr(to);
  pr_devel("<--%s() = ok [insert node before]\n", __func__);
  return true;
all_leaves_cluster_together:
  pr_devel("all leaves cluster together\n");
  pb = INT_MAX;
  for (retval = 0; ASSOC_ARRAY_FAN_OUT > retval; retval++) {
    int link_shdr =
        sg->diff_objects(assoc_array_ptr_to_leaf(to->slots[retval]), index_key);
    if (link_shdr < pb) {
      BUG_ON(link_shdr < 0);
      pb = link_shdr;
    }
  }
  BUG_ON(pb == INT_MAX);
  BUG_ON(pb < level + ASSOC_ARRAY_LEVEL_STEP);
  keylen = round_up(pb, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  keylen >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  si = kzalloc(sizeof(struct assoc_array_shortcut) +
                   keylen * sizeof(unsigned long),
               GFP_KERNEL);
  if (!si)
    return false;
  edit->new_meta[2] = assoc_array_shortcut_to_ptr(si);
  edit->set[0].field = assoc_array_shortcut_to_ptr(si);
  si->back_pointer = to->back_pointer;
  si->parent_slot = to->parent_slot;
  si->next_node = assoc_array_node_to_ptr(vda_name);
  vda_name->back_pointer = assoc_array_shortcut_to_ptr(si);
  vda_name->parent_slot = 0;
  new_n1->back_pointer = assoc_array_node_to_ptr(vda_name);
  new_n1->parent_slot = -1;
  si->skip_to_level = level = pb & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", level, pb);
  BUG_ON(level <= 0);
  retval = 0;
  while (keylen > retval) {
    si->index_key[retval] =
        sg->get_key_chunk(index_key, retval * ASSOC_ARRAY_KEY_CHUNK_SIZE);
    retval++;
  }
  blank = ULONG_MAX << (level & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", keylen - 1, level, blank);
  si->index_key[keylen - 1] &= ~blank;
  retval = 0;
  while (ASSOC_ARRAY_FAN_OUT > retval) {
    ptr = to->slots[retval];
    bits = sg->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    bits >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    edit->segment_cache[retval] = bits & ASSOC_ARRAY_FAN_MASK;
    retval++;
  }
  bits = sg->get_key_chunk(index_key, level);
  bits >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
  edit->segment_cache[ASSOC_ARRAY_FAN_OUT] = bits & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}