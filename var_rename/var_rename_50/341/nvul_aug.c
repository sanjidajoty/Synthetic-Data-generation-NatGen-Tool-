static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *value, const struct assoc_array_ops *ops,
    const void *index_key, struct assoc_array_walk_result *env) {
  struct assoc_array_shortcut *shortcut, *port;
  struct assoc_array_node *node, *ci, *new_n1, *side;
  struct assoc_array_ptr *ptr;
  unsigned long dissimilarity, scene, blank;
  size_t argv;
  bool blue_primary;
  int level, diff;
  int repeat, namelen, error, rm, j;
  node = env->terminal_node.node;
  level = env->terminal_node.level;
  value->segment_cache[ASSOC_ARRAY_FAN_OUT] = env->terminal_node.repeat;
  pr_devel("-->%s()\n",
           __func__); /* We arrived at a node which doesn't have an onward node
                       * or shortcut pointer that we have to follow.  This means
                       * that (a) the leaf we want must go here (either by
                       * insertion or replacement) or (b) we need to split this
                       * node and insert in one of the fragments.
                       */
  error = -1; /* Firstly, we have to check the leaves in this node to see if
               * there's a matching one we should replace in place.
               */
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    ptr = node->slots[rm];
    if (!ptr) {
      error = rm;
      continue;
    }
    if (assoc_array_ptr_is_leaf(ptr) &&
        ops->compare_object(assoc_array_ptr_to_leaf(ptr), index_key)) {
      pr_devel("replace in slot %d\n", rm);
      value->leaf_p = &node->slots[rm];
      value->dead_leaf = node->slots[rm];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  } /* If there is a free slot in this node then we can just insert the
     * leaf here.
     */
  if (error >= 0) {
    pr_devel("insert in free slot %d\n", error);
    value->leaf_p = &node->slots[error];
    value->adjust_count_on = node;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  } /* The node has no spare slots - so we're either going to have to split
     * it or insert another node before it.
     *
     * Whatever, we're going to need at least two new nodes - so allocate
     * those now.  We may also need a new shortcut, but we deal with that
     * when we need it.
     */
  ci = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!ci)
    return false;
  value->new_meta[0] = assoc_array_node_to_ptr(ci);
  new_n1 = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!new_n1)
    return false;
  value->new_meta[1] = assoc_array_node_to_ptr(
      new_n1); /* We need to find out how similar the leaves are. */
  pr_devel("no spare slots\n");
  blue_primary = false;
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    ptr = node->slots[rm];
    if (assoc_array_ptr_is_meta(ptr)) {
      value->segment_cache[rm] = 0xff;
      blue_primary = true;
      continue;
    }
    scene = ops->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    scene >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    value->segment_cache[rm] = scene & ASSOC_ARRAY_FAN_MASK;
  }
  if (blue_primary) {
    pr_devel("have meta\n");
    goto split_node;
  } /* The node contains only leaves */
  dissimilarity = 0;
  scene = value->segment_cache[0];
  for (rm = 1; rm < ASSOC_ARRAY_FAN_OUT; rm++)
    dissimilarity |= value->segment_cache[rm] ^ scene;
  pr_devel("only leaves; dissimilarity=%lx\n", dissimilarity);
  if ((dissimilarity & ASSOC_ARRAY_FAN_MASK) ==
      0) { /* The old leaves all cluster in the same slot.  We will need
            * to insert a shortcut if the new node wants to cluster with them.
            */
    if ((value->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ scene) == 0)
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
  value->set[0].sbuf = assoc_array_node_to_ptr(ci);
  ci->back_pointer = node->back_pointer;
  ci->parent_slot = node->parent_slot;
  new_n1->back_pointer = assoc_array_node_to_ptr(ci);
  new_n1->parent_slot = -1; /* Need to calculate this */
do_split_node:
  pr_devel("do_split_node\n");
  ci->nr_leaves_on_branch = node->nr_leaves_on_branch;
  new_n1->nr_leaves_on_branch =
      0; /* Begin by finding two matching leaves.  There have to be at least two
          * that match - even if there are meta pointers - because any leaf that
          * would match a slot with a meta pointer in it must be somewhere
          * behind that meta pointer and cannot be here.  Further, given N
          * remaining leaf slots, we now have N+1 leaves to go in them.
          */
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    repeat = value->segment_cache[rm];
    if (repeat != 0xff)
      for (j = rm + 1; j < ASSOC_ARRAY_FAN_OUT + 1; j++)
        if (value->segment_cache[j] == repeat)
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", rm, j, repeat);
  BUG_ON(rm >= ASSOC_ARRAY_FAN_OUT);
  BUG_ON(j >= ASSOC_ARRAY_FAN_OUT + 1);
  BUG_ON(repeat >= ASSOC_ARRAY_FAN_OUT);
  new_n1->parent_slot = repeat; /* Metadata pointers cannot change slot */
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++)
    if (assoc_array_ptr_is_meta(node->slots[rm]))
      ci->slots[rm] = node->slots[rm];
    else
      ci->slots[rm] = NULL;
  BUG_ON(ci->slots[repeat] != NULL);
  ci->slots[repeat] = assoc_array_node_to_ptr(
      new_n1); /* Filter the leaf pointers between the new nodes */
  error = -1;
  namelen = 0;
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    if (assoc_array_ptr_is_meta(node->slots[rm]))
      continue;
    if (value->segment_cache[rm] == repeat) {
      new_n1->slots[namelen++] = node->slots[rm];
      new_n1->nr_leaves_on_branch++;
    } else {
      do {
        error++;
      } while (ci->slots[error] != NULL);
      ci->slots[error] = node->slots[rm];
    }
  }
  pr_devel("filtered: f=%x n=%x\n", error, namelen);
  if (value->segment_cache[ASSOC_ARRAY_FAN_OUT] != repeat) {
    do {
      error++;
    } while (ci->slots[error] != NULL);
    value->leaf_p = &ci->slots[error];
    value->adjust_count_on = ci;
  } else {
    value->leaf_p = &new_n1->slots[namelen++];
    value->adjust_count_on = new_n1;
  }
  BUG_ON(namelen <= 1);
  value->set_backpointers_to = assoc_array_node_to_ptr(ci);
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    if (value->segment_cache[rm] == 0xff) {
      ptr = node->slots[rm];
      BUG_ON(assoc_array_ptr_is_leaf(ptr));
      if (assoc_array_ptr_is_node(ptr)) {
        side = assoc_array_ptr_to_node(ptr);
        value->set_backpointers[rm] = &side->back_pointer;
      } else {
        shortcut = assoc_array_ptr_to_shortcut(ptr);
        value->set_backpointers[rm] = &shortcut->back_pointer;
      }
    }
  }
  ptr = node->back_pointer;
  if (!ptr)
    value->set[0].ptr = &value->array->root;
  else if (assoc_array_ptr_is_node(ptr))
    value->set[0].ptr = &assoc_array_ptr_to_node(ptr)->slots[node->parent_slot];
  else
    value->set[0].ptr = &assoc_array_ptr_to_shortcut(ptr)->next_node;
  value->excised_meta[0] = assoc_array_node_to_ptr(node);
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
  ci->back_pointer = node->back_pointer;
  ci->parent_slot = node->parent_slot;
  ci->nr_leaves_on_branch = node->nr_leaves_on_branch;
  new_n1->back_pointer = assoc_array_node_to_ptr(ci);
  new_n1->parent_slot = value->segment_cache[0];
  new_n1->nr_leaves_on_branch = node->nr_leaves_on_branch;
  value->adjust_count_on = ci;
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++)
    new_n1->slots[rm] = node->slots[rm];
  ci->slots[value->segment_cache[0]] = assoc_array_node_to_ptr(ci);
  value->leaf_p = &ci->slots[value->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  value->set[0].ptr =
      &assoc_array_ptr_to_node(node->back_pointer)->slots[node->parent_slot];
  value->set[0].sbuf = assoc_array_node_to_ptr(ci);
  value->excised_meta[0] = assoc_array_node_to_ptr(node);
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
  diff = INT_MAX;
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    int b =
        ops->diff_objects(assoc_array_ptr_to_leaf(node->slots[rm]), index_key);
    if (b < diff) {
      BUG_ON(b < 0);
      diff = b;
    }
  }
  BUG_ON(diff == INT_MAX);
  BUG_ON(diff < level + ASSOC_ARRAY_LEVEL_STEP);
  argv = round_up(diff, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  argv >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  port = kzalloc(sizeof(struct assoc_array_shortcut) +
                     argv * sizeof(unsigned long),
                 GFP_KERNEL);
  if (!port)
    return false;
  value->new_meta[2] = assoc_array_shortcut_to_ptr(port);
  value->set[0].sbuf = assoc_array_shortcut_to_ptr(port);
  port->back_pointer = node->back_pointer;
  port->parent_slot = node->parent_slot;
  port->next_node = assoc_array_node_to_ptr(ci);
  ci->back_pointer = assoc_array_shortcut_to_ptr(port);
  ci->parent_slot = 0;
  new_n1->back_pointer = assoc_array_node_to_ptr(ci);
  new_n1->parent_slot = -1; /* Need to calculate this */
  port->skip_to_level = level = diff & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", level, diff);
  BUG_ON(level <= 0);
  for (rm = 0; rm < argv; rm++)
    port->index_key[rm] =
        ops->get_key_chunk(index_key, rm * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  blank = ULONG_MAX << (level & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", argv - 1, level, blank);
  port->index_key[argv - 1] &=
      ~blank; /* This now reduces to a node splitting exercise for which we'll
               * need to regenerate the disparity table.
               */
  for (rm = 0; rm < ASSOC_ARRAY_FAN_OUT; rm++) {
    ptr = node->slots[rm];
    scene = ops->get_object_key_chunk(assoc_array_ptr_to_leaf(ptr), level);
    scene >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
    value->segment_cache[rm] = scene & ASSOC_ARRAY_FAN_MASK;
  }
  scene = ops->get_key_chunk(index_key, level);
  scene >>= level & ASSOC_ARRAY_KEY_CHUNK_MASK;
  value->segment_cache[ASSOC_ARRAY_FAN_OUT] = scene & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}