static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *field, const struct assoc_array_ops *version,
    const void *iov, struct assoc_array_walk_result *p_image) {
  struct assoc_array_shortcut *verdef, *tail;
  struct assoc_array_node *rest, *pp, *ns, *gamma;
  struct assoc_array_ptr *num;
  unsigned long mod, metadata, rows;
  size_t count;
  bool __user;
  int cnt, p_cp;
  int tv_sec, rs, scale, opaque, ss;
  rest = p_image->terminal_node.rest;
  cnt = p_image->terminal_node.cnt;
  field->segment_cache[ASSOC_ARRAY_FAN_OUT] = p_image->terminal_node.tv_sec;
  pr_devel("-->%s()\n",
           __func__); /* We arrived at a node which doesn't have an onward node
                       * or shortcut pointer that we have to follow.  This means
                       * that (a) the leaf we want must go here (either by
                       * insertion or replacement) or (b) we need to split this
                       * node and insert in one of the fragments.
                       */
  scale = -1; /* Firstly, we have to check the leaves in this node to see if
               * there's a matching one we should replace in place.
               */
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    num = rest->slots[opaque];
    if (!num) {
      scale = opaque;
      continue;
    }
    if (version->compare_object(assoc_array_ptr_to_leaf(num), iov)) {
      pr_devel("replace in slot %d\n", opaque);
      field->leaf_p = &rest->slots[opaque];
      field->dead_leaf = rest->slots[opaque];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  } /* If there is a free slot in this node then we can just insert the
     * leaf here.
     */
  if (scale >= 0) {
    pr_devel("insert in free slot %d\n", scale);
    field->leaf_p = &rest->slots[scale];
    field->adjust_count_on = rest;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  } /* The node has no spare slots - so we're either going to have to split
     * it or insert another node before it.
     *
     * Whatever, we're going to need at least two new nodes - so allocate
     * those now.  We may also need a new shortcut, but we deal with that
     * when we need it.
     */
  pp = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!pp)
    return false;
  field->new_meta[0] = assoc_array_node_to_ptr(pp);
  ns = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!ns)
    return false;
  field->new_meta[1] = assoc_array_node_to_ptr(
      ns); /* We need to find out how similar the leaves are. */
  pr_devel("no spare slots\n");
  __user = false;
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    num = rest->slots[opaque];
    if (assoc_array_ptr_is_meta(num)) {
      field->segment_cache[opaque] = 0xff;
      __user = true;
      continue;
    }
    metadata = version->get_object_key_chunk(assoc_array_ptr_to_leaf(num), cnt);
    metadata >>= cnt & ASSOC_ARRAY_KEY_CHUNK_MASK;
    field->segment_cache[opaque] = metadata & ASSOC_ARRAY_FAN_MASK;
  }
  if (__user) {
    pr_devel("have meta\n");
    goto split_node;
  } /* The node contains only leaves */
  mod = 0;
  metadata = field->segment_cache[0];
  for (opaque = 1; opaque < ASSOC_ARRAY_FAN_OUT; opaque++)
    mod |= field->segment_cache[opaque] ^ metadata;
  pr_devel("only leaves; dissimilarity=%lx\n", mod);
  if ((mod & ASSOC_ARRAY_FAN_MASK) ==
      0) { /* The old leaves all cluster in the same slot.  We will need
            * to insert a shortcut if the new node wants to cluster with them.
            */
    if ((field->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ metadata) == 0)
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
  field->set[0].pixels = assoc_array_node_to_ptr(pp);
  pp->back_pointer = rest->back_pointer;
  pp->parent_slot = rest->parent_slot;
  ns->back_pointer = assoc_array_node_to_ptr(pp);
  ns->parent_slot = -1; /* Need to calculate this */
do_split_node:
  pr_devel("do_split_node\n");
  pp->nr_leaves_on_branch = rest->nr_leaves_on_branch;
  ns->nr_leaves_on_branch =
      0; /* Begin by finding two matching leaves.  There have to be at least two
          * that match - even if there are meta pointers - because any leaf that
          * would match a slot with a meta pointer in it must be somewhere
          * behind that meta pointer and cannot be here.  Further, given N
          * remaining leaf slots, we now have N+1 leaves to go in them.
          */
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    tv_sec = field->segment_cache[opaque];
    if (tv_sec != 0xff)
      for (ss = opaque + 1; ss < ASSOC_ARRAY_FAN_OUT + 1; ss++)
        if (field->segment_cache[ss] == tv_sec)
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", opaque, ss, tv_sec);
  BUG_ON(opaque >= ASSOC_ARRAY_FAN_OUT);
  BUG_ON(ss >= ASSOC_ARRAY_FAN_OUT + 1);
  BUG_ON(tv_sec >= ASSOC_ARRAY_FAN_OUT);
  ns->parent_slot = tv_sec; /* Metadata pointers cannot change slot */
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++)
    if (assoc_array_ptr_is_meta(rest->slots[opaque]))
      pp->slots[opaque] = rest->slots[opaque];
    else
      pp->slots[opaque] = NULL;
  BUG_ON(pp->slots[tv_sec] != NULL);
  pp->slots[tv_sec] = assoc_array_node_to_ptr(
      ns); /* Filter the leaf pointers between the new nodes */
  scale = -1;
  rs = 0;
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    if (assoc_array_ptr_is_meta(rest->slots[opaque]))
      continue;
    if (field->segment_cache[opaque] == tv_sec) {
      ns->slots[rs++] = rest->slots[opaque];
      ns->nr_leaves_on_branch++;
    } else {
      do {
        scale++;
      } while (pp->slots[scale] != NULL);
      pp->slots[scale] = rest->slots[opaque];
    }
  }
  pr_devel("filtered: f=%x n=%x\n", scale, rs);
  if (field->segment_cache[ASSOC_ARRAY_FAN_OUT] != tv_sec) {
    do {
      scale++;
    } while (pp->slots[scale] != NULL);
    field->leaf_p = &pp->slots[scale];
    field->adjust_count_on = pp;
  } else {
    field->leaf_p = &ns->slots[rs++];
    field->adjust_count_on = ns;
  }
  BUG_ON(rs <= 1);
  field->set_backpointers_to = assoc_array_node_to_ptr(pp);
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    if (field->segment_cache[opaque] == 0xff) {
      num = rest->slots[opaque];
      BUG_ON(assoc_array_ptr_is_leaf(num));
      if (assoc_array_ptr_is_node(num)) {
        gamma = assoc_array_ptr_to_node(num);
        field->set_backpointers[opaque] = &gamma->back_pointer;
      } else {
        verdef = assoc_array_ptr_to_shortcut(num);
        field->set_backpointers[opaque] = &verdef->back_pointer;
      }
    }
  }
  num = rest->back_pointer;
  if (!num)
    field->set[0].num = &field->array->root;
  else if (assoc_array_ptr_is_node(num))
    field->set[0].num = &assoc_array_ptr_to_node(num)->slots[rest->parent_slot];
  else
    field->set[0].num = &assoc_array_ptr_to_shortcut(num)->next_node;
  field->excised_meta[0] = assoc_array_node_to_ptr(rest);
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
  pp->back_pointer = rest->back_pointer;
  pp->parent_slot = rest->parent_slot;
  pp->nr_leaves_on_branch = rest->nr_leaves_on_branch;
  ns->back_pointer = assoc_array_node_to_ptr(pp);
  ns->parent_slot = field->segment_cache[0];
  ns->nr_leaves_on_branch = rest->nr_leaves_on_branch;
  field->adjust_count_on = pp;
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++)
    ns->slots[opaque] = rest->slots[opaque];
  pp->slots[field->segment_cache[0]] = assoc_array_node_to_ptr(pp);
  field->leaf_p = &pp->slots[field->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  field->set[0].num =
      &assoc_array_ptr_to_node(rest->back_pointer)->slots[rest->parent_slot];
  field->set[0].pixels = assoc_array_node_to_ptr(pp);
  field->excised_meta[0] = assoc_array_node_to_ptr(rest);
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
  p_cp = INT_MAX;
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    int proceed = version->diff_objects(
        assoc_array_ptr_to_leaf(rest->slots[opaque]), iov);
    if (proceed < p_cp) {
      BUG_ON(proceed < 0);
      p_cp = proceed;
    }
  }
  BUG_ON(p_cp == INT_MAX);
  BUG_ON(p_cp < cnt + ASSOC_ARRAY_LEVEL_STEP);
  count = round_up(p_cp, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  count >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  tail = kzalloc(sizeof(struct assoc_array_shortcut) +
                     count * sizeof(unsigned long),
                 GFP_KERNEL);
  if (!tail)
    return false;
  field->new_meta[2] = assoc_array_shortcut_to_ptr(tail);
  field->set[0].pixels = assoc_array_shortcut_to_ptr(tail);
  tail->back_pointer = rest->back_pointer;
  tail->parent_slot = rest->parent_slot;
  tail->next_node = assoc_array_node_to_ptr(pp);
  pp->back_pointer = assoc_array_shortcut_to_ptr(tail);
  pp->parent_slot = 0;
  ns->back_pointer = assoc_array_node_to_ptr(pp);
  ns->parent_slot = -1; /* Need to calculate this */
  tail->skip_to_level = cnt = p_cp & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", cnt, p_cp);
  BUG_ON(cnt <= 0);
  for (opaque = 0; opaque < count; opaque++)
    tail->iov[opaque] =
        version->get_key_chunk(iov, opaque * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  rows = ULONG_MAX << (cnt & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", count - 1, cnt, rows);
  tail->iov[count - 1] &=
      ~rows; /* This now reduces to a node splitting exercise for which we'll
              * need to regenerate the disparity table.
              */
  for (opaque = 0; opaque < ASSOC_ARRAY_FAN_OUT; opaque++) {
    num = rest->slots[opaque];
    metadata = version->get_object_key_chunk(assoc_array_ptr_to_leaf(num), cnt);
    metadata >>= cnt & ASSOC_ARRAY_KEY_CHUNK_MASK;
    field->segment_cache[opaque] = metadata & ASSOC_ARRAY_FAN_MASK;
  }
  metadata = version->get_key_chunk(iov, cnt);
  metadata >>= cnt & ASSOC_ARRAY_KEY_CHUNK_MASK;
  field->segment_cache[ASSOC_ARRAY_FAN_OUT] = metadata & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}