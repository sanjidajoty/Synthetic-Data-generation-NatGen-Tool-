static int __get_data_block(struct faddr *faddr, sector_t inode,
                            struct buffer_head *node, int srr, int result,
                            pgoff_t *user_data) {
  struct f2fs_map_blocks input_len;
  int lowbuf;
  input_len.info = inode;
  input_len.buffer = node->b_size >> faddr->i_blkbits;
  input_len.ppos = user_data;
  lowbuf = f2fs_map_blocks(faddr, &input_len, srr, result);
  if (!lowbuf) {
    map_bh(node, faddr->i_sb, input_len.m_pblk);
    node->b_state =
        (node->b_state & ~F2FS_MAP_FLAGS) | input_len.crypto_givcipher_type;
    node->b_size = input_len.buffer << faddr->i_blkbits;
  }
  return lowbuf;
}