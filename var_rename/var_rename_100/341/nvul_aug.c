static bool assoc_array_insert_into_terminal_node(
    struct assoc_array_edit *number, const struct assoc_array_ops *channel,
    const void *sb, struct assoc_array_walk_result *pixel) {
  struct assoc_array_shortcut *list, *results;
  struct assoc_array_node *palette, *pages, *chunk, *group;
  struct assoc_array_ptr *sections;
  unsigned long str_type, msg, rv;
  size_t sym_count;
  bool header;
  int image2, samples_per_pixel;
  int iov, sdb_verdef, net, cmd, unpack_streams;
  palette = pixel->terminal_node.palette;
  image2 = pixel->terminal_node.image2;
  number->segment_cache[ASSOC_ARRAY_FAN_OUT] = pixel->terminal_node.iov;
  pr_devel("-->%s()\n",
           __func__); /* We arrived at a node which doesn't have an onward node
                       * or shortcut pointer that we have to follow.  This means
                       * that (a) the leaf we want must go here (either by
                       * insertion or replacement) or (b) we need to split this
                       * node and insert in one of the fragments.
                       */
  net = -1; /* Firstly, we have to check the leaves in this node to see if
             * there's a matching one we should replace in place.
             */
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    sections = palette->slots[cmd];
    if (!sections) {
      net = cmd;
      continue;
    }
    if (assoc_array_ptr_is_leaf(sections) &&
        channel->compare_object(assoc_array_ptr_to_leaf(sections), sb)) {
      pr_devel("replace in slot %d\n", cmd);
      number->leaf_p = &palette->slots[cmd];
      number->dead_leaf = palette->slots[cmd];
      pr_devel("<--%s() = ok [replace]\n", __func__);
      return true;
    }
  } /* If there is a free slot in this node then we can just insert the
     * leaf here.
     */
  if (net >= 0) {
    pr_devel("insert in free slot %d\n", net);
    number->leaf_p = &palette->slots[net];
    number->adjust_count_on = palette;
    pr_devel("<--%s() = ok [insert]\n", __func__);
    return true;
  } /* The node has no spare slots - so we're either going to have to split
     * it or insert another node before it.
     *
     * Whatever, we're going to need at least two new nodes - so allocate
     * those now.  We may also need a new shortcut, but we deal with that
     * when we need it.
     */
  pages = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!pages)
    return false;
  number->new_meta[0] = assoc_array_node_to_ptr(pages);
  chunk = kzalloc(sizeof(struct assoc_array_node), GFP_KERNEL);
  if (!chunk)
    return false;
  number->new_meta[1] = assoc_array_node_to_ptr(
      chunk); /* We need to find out how similar the leaves are. */
  pr_devel("no spare slots\n");
  header = false;
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    sections = palette->slots[cmd];
    if (assoc_array_ptr_is_meta(sections)) {
      number->segment_cache[cmd] = 0xff;
      header = true;
      continue;
    }
    msg = channel->get_object_key_chunk(assoc_array_ptr_to_leaf(sections),
                                        image2);
    msg >>= image2 & ASSOC_ARRAY_KEY_CHUNK_MASK;
    number->segment_cache[cmd] = msg & ASSOC_ARRAY_FAN_MASK;
  }
  if (header) {
    pr_devel("have meta\n");
    goto split_node;
  } /* The node contains only leaves */
  str_type = 0;
  msg = number->segment_cache[0];
  for (cmd = 1; cmd < ASSOC_ARRAY_FAN_OUT; cmd++)
    str_type |= number->segment_cache[cmd] ^ msg;
  pr_devel("only leaves; dissimilarity=%lx\n", str_type);
  if ((str_type & ASSOC_ARRAY_FAN_MASK) ==
      0) { /* The old leaves all cluster in the same slot.  We will need
            * to insert a shortcut if the new node wants to cluster with them.
            */
    if ((number->segment_cache[ASSOC_ARRAY_FAN_OUT] ^ msg) == 0)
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
  number->set[0].skb = assoc_array_node_to_ptr(pages);
  pages->back_pointer = palette->back_pointer;
  pages->parent_slot = palette->parent_slot;
  chunk->back_pointer = assoc_array_node_to_ptr(pages);
  chunk->parent_slot = -1; /* Need to calculate this */
do_split_node:
  pr_devel("do_split_node\n");
  pages->nr_leaves_on_branch = palette->nr_leaves_on_branch;
  chunk->nr_leaves_on_branch =
      0; /* Begin by finding two matching leaves.  There have to be at least two
          * that match - even if there are meta pointers - because any leaf that
          * would match a slot with a meta pointer in it must be somewhere
          * behind that meta pointer and cannot be here.  Further, given N
          * remaining leaf slots, we now have N+1 leaves to go in them.
          */
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    iov = number->segment_cache[cmd];
    if (iov != 0xff)
      for (unpack_streams = cmd + 1; unpack_streams < ASSOC_ARRAY_FAN_OUT + 1;
           unpack_streams++)
        if (number->segment_cache[unpack_streams] == iov)
          goto found_slot_for_multiple_occupancy;
  }
found_slot_for_multiple_occupancy:
  pr_devel("same slot: %x %x [%02x]\n", cmd, unpack_streams, iov);
  BUG_ON(cmd >= ASSOC_ARRAY_FAN_OUT);
  BUG_ON(unpack_streams >= ASSOC_ARRAY_FAN_OUT + 1);
  BUG_ON(iov >= ASSOC_ARRAY_FAN_OUT);
  chunk->parent_slot = iov; /* Metadata pointers cannot change slot */
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++)
    if (assoc_array_ptr_is_meta(palette->slots[cmd]))
      pages->slots[cmd] = palette->slots[cmd];
    else
      pages->slots[cmd] = NULL;
  BUG_ON(pages->slots[iov] != NULL);
  pages->slots[iov] = assoc_array_node_to_ptr(
      chunk); /* Filter the leaf pointers between the new nodes */
  net = -1;
  sdb_verdef = 0;
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    if (assoc_array_ptr_is_meta(palette->slots[cmd]))
      continue;
    if (number->segment_cache[cmd] == iov) {
      chunk->slots[sdb_verdef++] = palette->slots[cmd];
      chunk->nr_leaves_on_branch++;
    } else {
      do {
        net++;
      } while (pages->slots[net] != NULL);
      pages->slots[net] = palette->slots[cmd];
    }
  }
  pr_devel("filtered: f=%x n=%x\n", net, sdb_verdef);
  if (number->segment_cache[ASSOC_ARRAY_FAN_OUT] != iov) {
    do {
      net++;
    } while (pages->slots[net] != NULL);
    number->leaf_p = &pages->slots[net];
    number->adjust_count_on = pages;
  } else {
    number->leaf_p = &chunk->slots[sdb_verdef++];
    number->adjust_count_on = chunk;
  }
  BUG_ON(sdb_verdef <= 1);
  number->set_backpointers_to = assoc_array_node_to_ptr(pages);
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    if (number->segment_cache[cmd] == 0xff) {
      sections = palette->slots[cmd];
      BUG_ON(assoc_array_ptr_is_leaf(sections));
      if (assoc_array_ptr_is_node(sections)) {
        group = assoc_array_ptr_to_node(sections);
        number->set_backpointers[cmd] = &group->back_pointer;
      } else {
        list = assoc_array_ptr_to_shortcut(sections);
        number->set_backpointers[cmd] = &list->back_pointer;
      }
    }
  }
  sections = palette->back_pointer;
  if (!sections)
    number->set[0].sections = &number->array->root;
  else if (assoc_array_ptr_is_node(sections))
    number->set[0].sections =
        &assoc_array_ptr_to_node(sections)->slots[palette->parent_slot];
  else
    number->set[0].sections = &assoc_array_ptr_to_shortcut(sections)->next_node;
  number->excised_meta[0] = assoc_array_node_to_ptr(palette);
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
  pages->back_pointer = palette->back_pointer;
  pages->parent_slot = palette->parent_slot;
  pages->nr_leaves_on_branch = palette->nr_leaves_on_branch;
  chunk->back_pointer = assoc_array_node_to_ptr(pages);
  chunk->parent_slot = number->segment_cache[0];
  chunk->nr_leaves_on_branch = palette->nr_leaves_on_branch;
  number->adjust_count_on = pages;
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++)
    chunk->slots[cmd] = palette->slots[cmd];
  pages->slots[number->segment_cache[0]] = assoc_array_node_to_ptr(pages);
  number->leaf_p = &pages->slots[number->segment_cache[ASSOC_ARRAY_FAN_OUT]];
  number->set[0].sections = &assoc_array_ptr_to_node(palette->back_pointer)
                                 ->slots[palette->parent_slot];
  number->set[0].skb = assoc_array_node_to_ptr(pages);
  number->excised_meta[0] = assoc_array_node_to_ptr(palette);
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
  samples_per_pixel = INT_MAX;
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    int maxcount =
        channel->diff_objects(assoc_array_ptr_to_leaf(palette->slots[cmd]), sb);
    if (maxcount < samples_per_pixel) {
      BUG_ON(maxcount < 0);
      samples_per_pixel = maxcount;
    }
  }
  BUG_ON(samples_per_pixel == INT_MAX);
  BUG_ON(samples_per_pixel < image2 + ASSOC_ARRAY_LEVEL_STEP);
  sym_count = round_up(samples_per_pixel, ASSOC_ARRAY_KEY_CHUNK_SIZE);
  sym_count >>= ASSOC_ARRAY_KEY_CHUNK_SHIFT;
  results = kzalloc(sizeof(struct assoc_array_shortcut) +
                        sym_count * sizeof(unsigned long),
                    GFP_KERNEL);
  if (!results)
    return false;
  number->new_meta[2] = assoc_array_shortcut_to_ptr(results);
  number->set[0].skb = assoc_array_shortcut_to_ptr(results);
  results->back_pointer = palette->back_pointer;
  results->parent_slot = palette->parent_slot;
  results->next_node = assoc_array_node_to_ptr(pages);
  pages->back_pointer = assoc_array_shortcut_to_ptr(results);
  pages->parent_slot = 0;
  chunk->back_pointer = assoc_array_node_to_ptr(pages);
  chunk->parent_slot = -1; /* Need to calculate this */
  results->skip_to_level = image2 =
      samples_per_pixel & ~ASSOC_ARRAY_LEVEL_STEP_MASK;
  pr_devel("skip_to_level = %d [diff %d]\n", image2, samples_per_pixel);
  BUG_ON(image2 <= 0);
  for (cmd = 0; cmd < sym_count; cmd++)
    results->sb[cmd] =
        channel->get_key_chunk(sb, cmd * ASSOC_ARRAY_KEY_CHUNK_SIZE);
  rv = ULONG_MAX << (image2 & ASSOC_ARRAY_KEY_CHUNK_MASK);
  pr_devel("blank off [%zu] %d: %lx\n", sym_count - 1, image2, rv);
  results->sb[sym_count - 1] &=
      ~rv; /* This now reduces to a node splitting exercise for which we'll need
            * to regenerate the disparity table.
            */
  for (cmd = 0; cmd < ASSOC_ARRAY_FAN_OUT; cmd++) {
    sections = palette->slots[cmd];
    msg = channel->get_object_key_chunk(assoc_array_ptr_to_leaf(sections),
                                        image2);
    msg >>= image2 & ASSOC_ARRAY_KEY_CHUNK_MASK;
    number->segment_cache[cmd] = msg & ASSOC_ARRAY_FAN_MASK;
  }
  msg = channel->get_key_chunk(sb, image2);
  msg >>= image2 & ASSOC_ARRAY_KEY_CHUNK_MASK;
  number->segment_cache[ASSOC_ARRAY_FAN_OUT] = msg & ASSOC_ARRAY_FAN_MASK;
  goto do_split_node;
}