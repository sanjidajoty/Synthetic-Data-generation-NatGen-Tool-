static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *tv_sec, const struct assoc_array_ops *pb,
    const void *owner, struct assoc_array_walk_result *ssl) {
  struct assoc_array_shortcut *shortcut, *port;
  struct assoc_array_node *node, *output_len, *new_n1, *pos;
  struct assoc_array_ptr *number_colors;
  unsigned long dissimilarity, base_seg, blank;
  size_t keylen;
  bool tag_value;
  int level, address;
  int length, next_slot, free_slot, cid, j;
  node = ssl->terminal_node.node;
  level = ssl->terminal_node.level;
  tv_sec->segment_cache[ASSOC_ARRAY_FAN_OUT] = ssl->terminal_node.length;
  pr_devel("-->%s()\n",
           __func__); /* We arrived at a node which doesn't have an onward node
                       * or shortcut pointer that we have to follow.  This means
                       * that (a) the leaf we want must go here (either by
                       * insertion or replacement) or (b) we need to split this
                       * node and insert in one of the fragments.
                       */
  free_slot = -1; /* Firstly, we have to check the leaves in this node to see if
                   * there's a matching one we should replace in place.
                   */
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    number_colors = node->slots[cid];
    if (!number_colors) {
      free_slot = cid;
      continue;
    }
    if (pb->compare_object(assoc_array_ptr_to_leaf(number_colors), owner)) {
      pr_devel("replace in slot %d\n", cid);
      tv_sec->leaf_p = &node->slots[cid];
      tv_sec->dead_leaf = node->slots[cid];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  } /* If there is a free slot in this node then we can just insert the
     * leaf here.
     */
  if (free_slot >= 0) {
    pr_devel("insert in free slot %d\n", free_slot);
    tv_sec->leaf_p = &node->slots[free_slot];
    tv_sec->adjust_count_on = node;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  } /* The node has no spare slots - so we're either going to have to split
     * it or insert another node before it.
     *
     * Whatever, we're going to need at least two new nodes - so allocate
     * those now.  We may also need a new shortcut, but we deal with that
     * when we need it.
     */
  output_len = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!output_len)
    return false;
  tv_sec->new_meta[0] = assoc_array_node_to_ptr(output_len);
  new_n1 = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!new_n1)
    return false;
  tv_sec->new_meta[1] = assoc_array_node_to_ptr(
      new_n1); /* We need to find out how similar the leaves are. */
  pr_devel("no spare slots\n");
  tag_value = false;
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    number_colors = node->slots[cid];
    if (assoc_array_ptr_is_meta(number_colors)) {
      tv_sec->segment_cache[cid] = 0xff;
      tag_value = true;
      continue;
    }
    base_seg =
        pb->get_object_key_chunk(assoc_array_ptr_to_leaf(number_colors), level);
    base_seg >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    tv_sec->segment_cache[cid] = base_seg & ASSOC_ARRAY_FAN_MASK;
  }
  if (tag_value) {
    pr_devel("have meta\n");
    goto split_node;
  } /* The node contains only leaves */
  dissimilarity = 0;
  base_seg = tv_sec->segment_cache[0];
  for (cid = 1; cid < ASSOC_ARRAY_FAN_OUT; cid++)
    dissimilarity |= tv_sec->segment_cache[cid] ^ base_seg;
  pr_devel("only leaves; dissimilarity=%lx\n", dissimilarity);
  if ((dissimilarity & ASSOC_ARRAY_FAN_MASK) ==
      0) { /* The old leaves all cluster in the same slot.  We will need
            * to insert a shortcut if the new node wants to cluster with them.
            */
    if ((tv_sec->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ base_seg) == 0)
      goto all_leaves_cluster_together; /* Otherwise we can just insert a new
                                         * node ahead of the old one.
                                         */
    goto present_leaves_cluster_but_not_new_leaf;
  }
split_node:
  pr_devel(
      "split node\n"); /* We need to split the current node; we know that the
                        * node doesn't simply contain a full set of leaves that
                        * cluster together (it contains meta pointers and/or
                        * non-clustering leaves).
                        *
                        * We need to expel at least two leaves out of a set
                        * consisting of the leaves in the node and the new leaf.
                        *
                        * We need a new node (n0) to replace the current one and
                        * a new node to take the expelled nodes (n1).
                        */
  tv_sec->set[0].off = assoc_array_node_to_ptr(output_len);
  output_len->back_pointer = node->back_pointer;
  output_len->parent_slot = node->parent_slot;
  new_n1->back_pointer = assoc_array_node_to_ptr(output_len);
  new_n1->parent_slot = -1; /* Need to calculate this */
do_split_node:
  pr_devel("do_split_node\n");
  output_len->nr_leaves_on_branch = node->nr_leaves_on_branch;
  new_n1->nr_leaves_on_branch =
      0; /* Begin by finding two matching leaves.  There have to be at least two
          * that match - even if there are meta pointers - because any leaf that
          * would match a slot with a meta pointer in it must be somewhere
          * behind that meta pointer and cannot be here.  Further, given N
          * remaining leaf slots, we now have N+1 leaves to go in them.
          */
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    length = tv_sec->segment_cache[cid];
    if (length != 0xff)
      for (j = cid + 1; j < ASSOC_ARRAY_FAN_OUT + 1; j++)
        if (tv_sec->segment_cache[j] == length)
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", cid, j, length);
  BUG_ON(cid >= ASSOC_ARRAY_FAN_OUT);
  BUG_ON(j >= ASSOC_ARRAY_FAN_OUT + 1);
  BUG_ON(length >= ASSOC_ARRAY_FAN_OUT);
  new_n1->parent_slot = length; /* Metadata pointers cannot change slot */
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++)
    if (assoc_array_ptr_is_meta(node->slots[cid]))
      output_len->slots[cid] = node->slots[cid];
    else
      output_len->slots[cid] = NULL;
  BUG_ON(output_len->slots[length] != NULL);
  output_len->slots[length] = assoc_array_node_to_ptr(
      new_n1); /* Filter the leaf pointers between the new nodes */
  free_slot = -1;
  next_slot = 0;
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    if (assoc_array_ptr_is_meta(node->slots[cid]))
      continue;
    if (tv_sec->segment_cache[cid] == length) {
      new_n1->slots[next_slot++] = node->slots[cid];
      new_n1->nr_leaves_on_branch++;
    } else {
      do {
        free_slot++;
      } while (output_len->slots[free_slot] != NULL);
      output_len->slots[free_slot] = node->slots[cid];
    }
  }
  pr_devel("filtered: f=%x n=%x\n", free_slot, next_slot);
  if (tv_sec->segment_cache[ASSOC_ARRAY_FAN_OUT] != length) {
    do {
      free_slot++;
    } while (output_len->slots[free_slot] != NULL);
    tv_sec->leaf_p = &output_len->slots[free_slot];
    tv_sec->adjust_count_on = output_len;
  } else {
    tv_sec->leaf_p = &new_n1->slots[next_slot++];
    tv_sec->adjust_count_on = new_n1;
  }
  BUG_ON(next_slot <= 1);
  tv_sec->set_backpointers_to = assoc_array_node_to_ptr(output_len);
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    if (tv_sec->segment_cache[cid] == 0xff) {
      number_colors = node->slots[cid];
      BUG_ON(assoc_array_ptr_is_leaf(number_colors));
      if (assoc_array_ptr_is_node(number_colors)) {
        pos = assoc_array_ptr_to_node(number_colors);
        tv_sec->set_backpointers[cid] = &pos->back_pointer;
      } else {
        shortcut = assoc_array_ptr_to_shortcut(number_colors);
        tv_sec->set_backpointers[cid] = &shortcut->back_pointer;
      }
    }
  }
  number_colors = node->back_pointer;
  if (!number_colors)
    tv_sec->set[0].number_colors = &tv_sec->array->root;
  else if (assoc_array_ptr_is_node(number_colors))
    tv_sec->set[0].number_colors =
        &assoc_array_ptr_to_node(number_colors)->slots[node->parent_slot];
  else
    tv_sec->set[0].number_colors =
        &assoc_array_ptr_to_shortcut(number_colors)->next_node;
  tv_sec->excised_meta[0] = assoc_array_node_to_ptr(node);
  pr_devel("<--%s() = ok [split node]\n", __func__);
  return true;
present_leaves_cluster_but_not_new_leaf: /* All the old leaves cluster in the
                                          * same slot, but the new leaf wants to
                                          * go into a different slot, so we
                                          * create a new node to hold the new
                                          * leaf and a pointer to a new node
                                          * holding all the old leaves.
                                          */
  pr_devel("present leaves cluster but not new leaf\n");
  output_len->back_pointer = node->back_pointer;
  output_len->parent_slot = node->parent_slot;
  output_len->nr_leaves_on_branch = node->nr_leaves_on_branch;
  new_n1->back_pointer = assoc_array_node_to_ptr(output_len);
  new_n1->parent_slot = tv_sec->segment_cache[0];
  new_n1->nr_leaves_on_branch = node->nr_leaves_on_branch;
  tv_sec->adjust_count_on = output_len;
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++)
    new_n1->slots[cid] = node->slots[cid];
  output_len->slots[tv_sec->segment_cache[0]] =
      assoc_array_node_to_ptr(output_len);
  tv_sec->leaf_p =
      &output_len->slots[tv_sec->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  tv_sec->set[0].number_colors =
      &assoc_array_ptr_to_node(node->back_pointer)->slots[node->parent_slot];
  tv_sec->set[0].off = assoc_array_node_to_ptr(output_len);
  tv_sec->excised_meta[0] = assoc_array_node_to_ptr(node);
  pr_devel("<--%s() = ok [insert node before]\n", __func__);
  return true;
all_leaves_cluster_together: /* All the leaves, new and old, want to cluster
                              * together in this node in the same slot, so we
                              * have to replace this node with a shortcut to
                              * skip over the identical parts of the key and
                              * then place a pair of nodes, one inside the
                              * other, at the end of the shortcut and distribute
                              * the keys between them.
                              *
                              * Firstly we need to work out where the leaves
                              * start diverging as a bit position into their
                              * keys so that we know how big the shortcut needs
                              * to be.
                              *
                              * We only need to make a single pass of N of the
                              * N+1 leaves because if any keys differ between
                              * themselves at bit X then at least one of them
                              * must also differ with the base key at bit X or
                              * before.
                              */
  pr_devel("all leaves cluster together\n");
  address = INT_MAX;
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    int x = pb->diff_objects(assoc_array_ptr_to_leaf(node->slots[cid]), owner);
    if (x < address) {
      BUG_ON(x < 0);
      address = x;
    }
  }
  BUG_ON(address == INT_MAX);
  BUG_ON(address < level + ASSOC_ARRAY_LEVEL_STEP);
  keylen = round_up(address, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  keylen >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  port = kzalloc(sizeof(struct assoc_array_shortcut) +
                     keylen * sizeof(unsigned long),
                 GFP_KERNEL);
  if (!port)
    return false;
  tv_sec->new_meta[2] = assoc_array_shortcut_to_ptr(port);
  tv_sec->set[0].off = assoc_array_shortcut_to_ptr(port);
  port->back_pointer = node->back_pointer;
  port->parent_slot = node->parent_slot;
  port->next_node = assoc_array_node_to_ptr(output_len);
  output_len->back_pointer = assoc_array_shortcut_to_ptr(port);
  output_len->parent_slot = 0;
  new_n1->back_pointer = assoc_array_node_to_ptr(output_len);
  new_n1->parent_slot = -1; /* Need to calculate this */
  port->skip_to_level = level = address & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", level, address);
  BUG_ON(level <= 0);
  for (cid = 0; cid < keylen; cid++)
    port->owner[cid] =
        pb->get_key_chunk(owner, cid * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  blank = ULONG_MAX << (level & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", keylen - 1, level, blank);
  port->owner[keylen - 1] &=
      ~blank; /* This now reduces to a node splitting exercise for which we'll
               * need to regenerate the disparity table.
               */
  for (cid = 0; cid < ASSOC_ARRAY_FAN_OUT; cid++) {
    number_colors = node->slots[cid];
    base_seg =
        pb->get_object_key_chunk(assoc_array_ptr_to_leaf(number_colors), level);
    base_seg >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    tv_sec->segment_cache[cid] = base_seg & ASSOC_ARRAY_FAN_MASK;
  }
  base_seg = pb->get_key_chunk(owner, level);
  base_seg >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
  tv_sec->segment_cache[ASSOC_ARRAY_FAN_OUT] = base_seg & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}