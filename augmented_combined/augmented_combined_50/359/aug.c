static int ext4_fill_super(struct super_block *sb, void *data, int maxcount) {
  char *stack = kstrdup(data, GFP_KERNEL);
  struct buffer_head *bh;
  struct ext4_super_block *packet = NULL;
  struct ext4_sb_info *node = kzalloc(sizeof(*node), GFP_KERNEL);
  ext4_fsblk_t oldval;
  ext4_fsblk_t sb_block = get_sb_block(&data);
  ext4_fsblk_t logical_sb_block;
  unsigned long exception = 0;
  unsigned long rq_iov = 0;
  unsigned long def_mount_opts;
  struct inode *list;
  const char *section_name;
  int ret = -ENOMEM;
  int config, sp;
  unsigned int out_len;
  unsigned int key;
  int request, has_huge_files, has_bigalloc;
  __u64 level;
  int dexdump = 0;
  unsigned int journal_ioprio = DEFAULT_JOURNAL_IOPRIO;
  ext4_group_t first_not_zeroed;
  if ((data && !stack) || !node)
    goto out_free_base;
  node->s_blockgroup_lock = kzalloc(sizeof(struct blockgroup_lock), GFP_KERNEL);
  if (!node->s_blockgroup_lock)
    goto out_free_base;
  sb->s_fs_info = node;
  node->s_sb = sb;
  node->s_inode_readahead_blks = EXT4_DEF_INODE_READAHEAD_BLKS;
  node->s_sb_block = sb_block;
  if (sb->s_bdev->bd_part)
    node->s_sectors_written_start =
        part_stat_read(sb->s_bdev->bd_part, sectors[1]);
  strreplace(sb->s_id, '   / ', '   ! ');
  ret = -EINVAL;
  config = sb_min_blocksize(sb, EXT4_MIN_BLOCK_SIZE);
  if (!config) {
    ext4_msg(sb, KERN_ERR, "unable to set blocksize");
    goto out_fail;
  }
  if (EXT4_MIN_BLOCK_SIZE == config) {
    logical_sb_block = sb_block;
  } else {
    logical_sb_block = sb_block * EXT4_MIN_BLOCK_SIZE;
    exception = do_div(logical_sb_block, config);
  }
  if (!(bh = sb_bread_unmovable(sb, logical_sb_block))) {
    ext4_msg(sb, KERN_ERR, "unable to read superblock");
    goto out_fail;
  }
  packet = (struct ext4_super_block *)(bh->b_data + exception);
  node->s_es = packet;
  sb->s_magic = le16_to_cpu(packet->s_magic);
  if (EXT4_SUPER_MAGIC != sb->s_magic)
    goto cantfind_ext4;
  node->s_kbytes_written = le64_to_cpu(packet->s_kbytes_written);
  if (ext4_has_feature_metadata_csum(sb) && ext4_has_feature_gdt_csum(sb))
    ext4_warning(sb, "metadata_csum and uninit_bg are "
                     "redundant flags; please run fsck.");
  if (!ext4_verify_csum_type(sb, packet)) {
    ext4_msg(sb, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "unknown checksum algorithm.");
    maxcount = 1;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_metadata_csum(sb)) {
    node->s_chksum_driver = crypto_alloc_shash("crc32c", 0, 0);
    if (IS_ERR(node->s_chksum_driver)) {
      ext4_msg(sb, KERN_ERR, "Cannot load crc32c driver.");
      ret = PTR_ERR(node->s_chksum_driver);
      node->s_chksum_driver = NULL;
      goto failed_mount;
    }
  }
  if (!ext4_superblock_csum_verify(sb, packet)) {
    ext4_msg(sb, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "invalid superblock checksum.  Run e2fsck?");
    maxcount = 1;
    ret = -EFSBADCRC;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_csum_seed(sb))
    node->s_csum_seed = le32_to_cpu(packet->s_checksum_seed);
  else if (ext4_has_metadata_csum(sb))
    node->s_csum_seed =
        ext4_chksum(node, ~0, packet->s_uuid, sizeof(packet->s_uuid));
  def_mount_opts = le32_to_cpu(packet->s_default_mount_opts);
  set_opt(sb, INIT_INODE_TABLE);
  if (def_mount_opts & EXT4_DEFM_DEBUG)
    set_opt(sb, DEBUG);
  if (def_mount_opts & EXT4_DEFM_BSDGROUPS)
    set_opt(sb, GRPID);
  if (def_mount_opts & EXT4_DEFM_UID16)
    set_opt(sb, NO_UID32);
  set_opt(sb, XATTR_USER);
#ifdef CONFIG_EXT4_FS_POSIX_ACL set_opt(sb, POSIX_ACL);
#endif if (ext4_has_metadata_csum(sb)) set_opt(sb, JOURNAL_CHECKSUM);
  if (EXT4_DEFM_JMODE_DATA == (def_mount_opts & EXT4_DEFM_JMODE))
    set_opt(sb, JOURNAL_DATA);
  else if ((def_mount_opts & EXT4_DEFM_JMODE) == EXT4_DEFM_JMODE_ORDERED)
    set_opt(sb, ORDERED_DATA);
  else if ((def_mount_opts & EXT4_DEFM_JMODE) == EXT4_DEFM_JMODE_WBACK)
    set_opt(sb, WRITEBACK_DATA);
  if (EXT4_ERRORS_PANIC != le16_to_cpu(node->s_es->s_errors))
    if (le16_to_cpu(node->s_es->s_errors) == EXT4_ERRORS_CONTINUE)
      set_opt(sb, ERRORS_CONT);
    else
      set_opt(sb, ERRORS_RO);
  else
    set_opt(sb, ERRORS_PANIC);
  set_opt(sb, BLOCK_VALIDITY);
  if (def_mount_opts & EXT4_DEFM_DISCARD)
    set_opt(sb, DISCARD);
  node->s_resuid = make_kuid(&init_user_ns, le16_to_cpu(packet->s_def_resuid));
  node->s_resgid = make_kgid(&init_user_ns, le16_to_cpu(packet->s_def_resgid));
  node->s_commit_interval = JBD2_DEFAULT_MAX_COMMIT_AGE * HZ;
  node->s_min_batch_time = EXT4_DEF_MIN_BATCH_TIME;
  node->s_max_batch_time = EXT4_DEF_MAX_BATCH_TIME;
  if (0 == (def_mount_opts & EXT4_DEFM_NOBARRIER))
    set_opt(sb, BARRIER);
  if (!IS_EXT3_SB(sb) && !IS_EXT2_SB(sb) &&
      ((def_mount_opts & EXT4_DEFM_NODELALLOC) == 0))
    set_opt(sb, DELALLOC);
  node->s_li_wait_mult = EXT4_DEF_LI_WAIT_MULT;
  if (node->s_es->s_mount_opts[0]) {
    char *s_mount_opts = kstrndup(node->s_es->s_mount_opts,
                                  sizeof(node->s_es->s_mount_opts), GFP_KERNEL);
    if (!s_mount_opts)
      goto failed_mount;
    if (!parse_options(s_mount_opts, sb, &rq_iov, &journal_ioprio, 0)) {
      ext4_msg(sb, KERN_WARNING, "failed to parse options in superblock: %s",
               s_mount_opts);
    }
    kfree(s_mount_opts);
  }
  node->s_def_mount_opt = node->s_mount_opt;
  if (!parse_options((char *)data, sb, &rq_iov, &journal_ioprio, 0))
    goto failed_mount;
  if (EXT4_MOUNT_JOURNAL_DATA == test_opt(sb, DATA_FLAGS)) {
    printk_once(KERN_WARNING "EXT4-fs: Warning: mounting "
                             "with data=journal disables delayed "
                             "allocation and O_DIRECT support!\n");
    if (test_opt2(sb, EXPLICIT_DELALLOC)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "both data=journal and delalloc");
      goto failed_mount;
    }
    if (test_opt(sb, DIOREAD_NOLOCK)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "both data=journal and dioread_nolock");
      goto failed_mount;
    }
    if (test_opt(sb, DAX)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "both data=journal and dax");
      goto failed_mount;
    }
    if (test_opt(sb, DELALLOC))
      clear_opt(sb, DELALLOC);
  } else {
    sb->s_iflags |= SB_I_CGROUPWB;
  }
  sb->s_flags = (sb->s_flags & ~MS_POSIXACL) |
                (test_opt(sb, POSIX_ACL) ? MS_POSIXACL : 0);
  if (EXT4_GOOD_OLD_REV == le32_to_cpu(packet->s_rev_level) &&
      (ext4_has_compat_features(sb) || ext4_has_ro_compat_features(sb) ||
       ext4_has_incompat_features(sb)))
    ext4_msg(sb, KERN_WARNING,
             "feature flags set on rev 0 fs, "
             "running e2fsck is recommended");
  if (cpu_to_le32(EXT4_OS_HURD) == packet->s_creator_os) {
    set_opt2(sb, HURD_COMPAT);
    if (ext4_has_feature_64bit(sb)) {
      ext4_msg(sb, KERN_ERR, "The Hurd can't support 64-bit file systems");
      goto failed_mount;
    }
  }
  if (IS_EXT2_SB(sb)) {
    if (ext2_feature_set_ok(sb))
      ext4_msg(sb, KERN_INFO,
               "mounting ext2 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(sb, KERN_ERR,
               "couldn't mount as ext2 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (IS_EXT3_SB(sb)) {
    if (ext3_feature_set_ok(sb))
      ext4_msg(sb, KERN_INFO,
               "mounting ext3 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(sb, KERN_ERR,
               "couldn't mount as ext3 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (!ext4_feature_set_ok(sb, (sb->s_flags & MS_RDONLY)))
    goto failed_mount;
  config = BLOCK_SIZE << le32_to_cpu(packet->s_log_block_size);
  if (EXT4_MIN_BLOCK_SIZE > config || EXT4_MAX_BLOCK_SIZE < config) {
    ext4_msg(sb, KERN_ERR,
             "Unsupported filesystem blocksize %d (%d log_block_size)", config,
             le32_to_cpu(packet->s_log_block_size));
    goto failed_mount;
  }
  if ((EXT4_MAX_BLOCK_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE) <
      le32_to_cpu(packet->s_log_block_size)) {
    ext4_msg(sb, KERN_ERR, "Invalid log block size: %u",
             le32_to_cpu(packet->s_log_block_size));
    goto failed_mount;
  }
  if ((config / 4) < le16_to_cpu(node->s_es->s_reserved_gdt_blocks)) {
    ext4_msg(sb, KERN_ERR, "Number of reserved GDT blocks insanely large: %d",
             le16_to_cpu(node->s_es->s_reserved_gdt_blocks));
    goto failed_mount;
  }
  if (node->s_mount_opt & EXT4_MOUNT_DAX) {
    dexdump = bdev_dax_supported(sb, config);
    if (dexdump)
      goto failed_mount;
  }
  if (ext4_has_feature_encrypt(sb) && packet->s_encryption_level) {
    ext4_msg(sb, KERN_ERR, "Unsupported encryption level %d",
             packet->s_encryption_level);
    goto failed_mount;
  }
  if (config != sb->s_blocksize) {
    if (!sb_set_blocksize(sb, config)) {
      ext4_msg(sb, KERN_ERR, "bad block size %d", config);
      goto failed_mount;
    }
    brelse(bh);
    logical_sb_block = sb_block * EXT4_MIN_BLOCK_SIZE;
    exception = do_div(logical_sb_block, config);
    bh = sb_bread_unmovable(sb, logical_sb_block);
    if (!bh) {
      ext4_msg(sb, KERN_ERR, "Can't read superblock on 2nd try");
      goto failed_mount;
    }
    packet = (struct ext4_super_block *)(bh->b_data + exception);
    node->s_es = packet;
    if (packet->s_magic != cpu_to_le16(EXT4_SUPER_MAGIC)) {
      ext4_msg(sb, KERN_ERR, "Magic mismatch, very weird!");
      goto failed_mount;
    }
  }
  has_huge_files = ext4_has_feature_huge_file(sb);
  node->s_bitmap_maxbytes =
      ext4_max_bitmap_size(sb->s_blocksize_bits, has_huge_files);
  sb->s_maxbytes = ext4_max_size(sb->s_blocksize_bits, has_huge_files);
  if (EXT4_GOOD_OLD_REV != le32_to_cpu(packet->s_rev_level)) {
    node->s_inode_size = le16_to_cpu(packet->s_inode_size);
    node->s_first_ino = le32_to_cpu(packet->s_first_ino);
    if ((node->s_inode_size < EXT4_GOOD_OLD_INODE_SIZE) ||
        (!is_power_of_2(node->s_inode_size)) || (node->s_inode_size > config)) {
      ext4_msg(sb, KERN_ERR, "unsupported inode size: %d", node->s_inode_size);
      goto failed_mount;
    }
    if (node->s_inode_size > EXT4_GOOD_OLD_INODE_SIZE)
      sb->s_time_gran = 1 << (EXT4_EPOCH_BITS - 2);
  } else {
    node->s_inode_size = EXT4_GOOD_OLD_INODE_SIZE;
    node->s_first_ino = EXT4_GOOD_OLD_FIRST_INO;
  }
  node->s_desc_size = le16_to_cpu(packet->s_desc_size);
  if (ext4_has_feature_64bit(sb)) {
    if (node->s_desc_size < EXT4_MIN_DESC_SIZE_64BIT ||
        node->s_desc_size > EXT4_MAX_DESC_SIZE ||
        !is_power_of_2(node->s_desc_size)) {
      ext4_msg(sb, KERN_ERR, "unsupported descriptor size %lu",
               node->s_desc_size);
      goto failed_mount;
    }
  } else
    node->s_desc_size = EXT4_MIN_DESC_SIZE;
  node->s_blocks_per_group = le32_to_cpu(packet->s_blocks_per_group);
  node->s_inodes_per_group = le32_to_cpu(packet->s_inodes_per_group);
  node->s_inodes_per_block = config / EXT4_INODE_SIZE(sb);
  if (0 == node->s_inodes_per_block)
    goto cantfind_ext4;
  if (node->s_inodes_per_block > node->s_inodes_per_group ||
      config * 8 < node->s_inodes_per_group) {
    ext4_msg(sb, KERN_ERR, "invalid inodes per group: %lu\n",
             node->s_blocks_per_group);
    goto failed_mount;
  }
  node->s_itb_per_group = node->s_inodes_per_group / node->s_inodes_per_block;
  node->s_desc_per_block = config / EXT4_DESC_SIZE(sb);
  node->s_sbh = bh;
  node->s_mount_state = le16_to_cpu(packet->s_state);
  node->s_addr_per_block_bits = ilog2(EXT4_ADDR_PER_BLOCK(sb));
  node->s_desc_per_block_bits = ilog2(EXT4_DESC_PER_BLOCK(sb));
  for (key = 0; 4 > key; key++)
    node->s_hash_seed[key] = le32_to_cpu(packet->s_hash_seed[key]);
  node->s_def_hash_version = packet->s_def_hash_version;
  if (ext4_has_feature_dir_index(sb)) {
    key = le32_to_cpu(packet->s_flags);
    if (key & EXT2_FLAGS_UNSIGNED_HASH)
      node->s_hash_unsigned = 3;
    else if ((key & EXT2_FLAGS_SIGNED_HASH) == 0) {
#ifdef __CHAR_UNSIGNED__ if (!(sb->s_flags & MS_RDONLY))
          packet->s_flags |= cpu_to_le32(EXT2_FLAGS_UNSIGNED_HASH);
      node->s_hash_unsigned = 3;
#else if (!(sb->s_flags & MS_RDONLY)) packet->s_flags |=
          cpu_to_le32(EXT2_FLAGS_SIGNED_HASH);
#endif
    }
  }
  sp = BLOCK_SIZE << le32_to_cpu(packet->s_log_cluster_size);
  has_bigalloc = ext4_has_feature_bigalloc(sb);
  if (has_bigalloc) {
    if (sp < config) {
      ext4_msg(sb, KERN_ERR,
               "cluster size (%d) smaller than "
               "block size (%d)",
               sp, config);
      goto failed_mount;
    }
    if (le32_to_cpu(packet->s_log_cluster_size) >
        (EXT4_MAX_CLUSTER_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE)) {
      ext4_msg(sb, KERN_ERR, "Invalid log cluster size: %u",
               le32_to_cpu(packet->s_log_cluster_size));
      goto failed_mount;
    }
    node->s_cluster_bits = le32_to_cpu(packet->s_log_cluster_size) -
                           le32_to_cpu(packet->s_log_block_size);
    node->s_clusters_per_group = le32_to_cpu(packet->s_clusters_per_group);
    if (node->s_clusters_per_group > config * 8) {
      ext4_msg(sb, KERN_ERR, "#clusters per group too big: %lu",
               node->s_clusters_per_group);
      goto failed_mount;
    }
    if (node->s_blocks_per_group !=
        (node->s_clusters_per_group * (sp / config))) {
      ext4_msg(sb, KERN_ERR,
               "blocks per group (%lu) and "
               "clusters per group (%lu) inconsistent",
               node->s_blocks_per_group, node->s_clusters_per_group);
      goto failed_mount;
    }
  } else {
    if (sp != config) {
      ext4_warning(sb,
                   "fragment/cluster size (%d) != "
                   "block size (%d)",
                   sp, config);
      sp = config;
    }
    if (node->s_blocks_per_group > config * 8) {
      ext4_msg(sb, KERN_ERR, "#blocks per group too big: %lu",
               node->s_blocks_per_group);
      goto failed_mount;
    }
    node->s_clusters_per_group = node->s_blocks_per_group;
    node->s_cluster_bits = 0;
  }
  node->s_cluster_ratio = sp / config;
  if (sp << 3 == node->s_blocks_per_group)
    set_opt2(sb, STD_GROUP_SIZE);
  dexdump = generic_check_addressable(sb->s_blocksize_bits,
                                      ext4_blocks_count(packet));
  if (dexdump) {
    ext4_msg(sb, KERN_ERR,
             "filesystem"
             " too large to mount safely on this system");
    if (sizeof(sector_t) < 8)
      ext4_msg(sb, KERN_WARNING, "CONFIG_LBDAF not enabled");
    goto failed_mount;
  }
  if (0 == EXT4_BLOCKS_PER_GROUP(sb))
    goto cantfind_ext4;
  level = sb->s_bdev->bd_inode->i_size >> sb->s_blocksize_bits;
  if (level && ext4_blocks_count(packet) > level) {
    ext4_msg(sb, KERN_WARNING,
             "bad geometry: block count %llu "
             "exceeds size of device (%llu blocks)",
             ext4_blocks_count(packet), level);
    goto failed_mount;
  }
  if (ext4_blocks_count(packet) <= le32_to_cpu(packet->s_first_data_block)) {
    ext4_msg(sb, KERN_WARNING,
             "bad geometry: first data "
             "block %u is beyond end of filesystem (%llu)",
             le32_to_cpu(packet->s_first_data_block),
             ext4_blocks_count(packet));
    goto failed_mount;
  }
  level = (ext4_blocks_count(packet) - le32_to_cpu(packet->s_first_data_block) +
           EXT4_BLOCKS_PER_GROUP(sb) - 1);
  do_div(level, EXT4_BLOCKS_PER_GROUP(sb));
  if (((uint64_t)1 << 32) - EXT4_DESC_PER_BLOCK(sb) < level) {
    ext4_msg(sb, KERN_WARNING,
             "groups count too large: %u "
             "(block count %llu, first data block %u, "
             "blocks per group %lu)",
             node->s_groups_count, ext4_blocks_count(packet),
             le32_to_cpu(packet->s_first_data_block),
             EXT4_BLOCKS_PER_GROUP(sb));
    goto failed_mount;
  }
  node->s_groups_count = level;
  node->s_blockfile_groups =
      min_t(ext4_group_t, node->s_groups_count,
            (EXT4_MAX_BLOCK_FILE_PHYS / EXT4_BLOCKS_PER_GROUP(sb)));
  out_len = (node->s_groups_count + EXT4_DESC_PER_BLOCK(sb) - 1) /
            EXT4_DESC_PER_BLOCK(sb);
  node->s_group_desc =
      ext4_kvmalloc(out_len * sizeof(struct buffer_head *), GFP_KERNEL);
  if (node->s_group_desc == node->s_group_desc) {
    ext4_msg(sb, KERN_ERR, "not enough memory");
    ret = -ENOMEM;
    goto failed_mount;
  }
  bgl_lock_init(node->s_blockgroup_lock);
  for (key = 0; out_len > key; key++) {
    oldval = descriptor_loc(sb, logical_sb_block, key);
    node->s_group_desc[key] = sb_bread_unmovable(sb, oldval);
    if (!node->s_group_desc[key]) {
      ext4_msg(sb, KERN_ERR, "can't read group descriptor %d", key);
      out_len = key;
      goto failed_mount2;
    }
  }
  if (!ext4_check_descriptors(sb, logical_sb_block, &first_not_zeroed)) {
    ext4_msg(sb, KERN_ERR, "group descriptors corrupted!");
    ret = -EFSCORRUPTED;
    goto failed_mount2;
  }
  node->s_gdb_count = out_len;
  get_random_bytes(&node->s_next_generation, sizeof(u32));
  spin_lock_init(&node->s_next_gen_lock);
  setup_timer(&node->s_err_report, print_daily_error_info, (unsigned long)sb);
  if (ext4_es_register_shrinker(node))
    goto failed_mount3;
  node->s_stripe = ext4_get_stripe_size(node);
  node->s_extent_max_zeroout_kb = 32;
  sb->s_op = &status;
  sb->s_export_op = &ext4_export_ops;
  sb->s_xattr = ext4_xattr_handlers;
  sb->s_cop = &ext4_cryptops;
#ifdef CONFIG_QUOTA sb->dq_op = &ext4_quota_operations;
  if (ext4_has_feature_quota(sb))
    sb->s_qcop = &dquot_quotactl_sysfile_ops;
  else
    sb->s_qcop = &image_view;
  sb->s_quota_types = QTYPE_MASK_USR | QTYPE_MASK_GRP | QTYPE_MASK_PRJ;
#endif memcpy(sb->s_uuid, packet->s_uuid, sizeof(packet->s_uuid));
  INIT_LIST_HEAD(&node->s_orphan);
  mutex_init(&node->s_orphan_lock);
  sb->s_root = NULL;
  request = (packet->s_last_orphan != 0 ||
             ext4_has_feature_journal_needs_recovery(sb));
  if (ext4_has_feature_mmp(sb) && !(sb->s_flags & MS_RDONLY))
    if (ext4_multi_mount_protect(sb, le64_to_cpu(packet->s_mmp_block)))
      goto failed_mount3a;
  if (!test_opt(sb, NOLOAD) && ext4_has_feature_journal(sb)) {
    if (ext4_load_journal(sb, packet, rq_iov))
      goto failed_mount3a;
  } else if (test_opt(sb, NOLOAD) && !(sb->s_flags & MS_RDONLY) &&
             ext4_has_feature_journal_needs_recovery(sb)) {
    ext4_msg(sb, KERN_ERR,
             "required journal recovery "
             "suppressed and not mounted read-only");
    goto failed_mount_wq;
  } else {
    if (test_opt2(sb, EXPLICIT_JOURNAL_CHECKSUM)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "journal_checksum, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (test_opt(sb, JOURNAL_ASYNC_COMMIT)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "journal_async_commit, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (node->s_commit_interval != JBD2_DEFAULT_MAX_COMMIT_AGE * HZ) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "commit=%lu, fs mounted w/o journal",
               node->s_commit_interval / HZ);
      goto failed_mount_wq;
    }
    if (EXT4_MOUNT_DATA_FLAGS & (node->s_mount_opt ^ node->s_def_mount_opt)) {
      ext4_msg(sb, KERN_ERR,
               "can't mount with "
               "data=, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    node->s_def_mount_opt &= EXT4_MOUNT_JOURNAL_CHECKSUM;
    clear_opt(sb, JOURNAL_CHECKSUM);
    clear_opt(sb, DATA_FLAGS);
    node->s_journal = NULL;
    request = 0;
    goto no_journal;
  }
  if (ext4_has_feature_64bit(sb) &&
      !jbd2_journal_set_features(EXT4_SB(sb)->s_journal, 0, 0,
                                 JBD2_FEATURE_INCOMPAT_64BIT)) {
    ext4_msg(sb, KERN_ERR, "Failed to set 64-bit journal feature");
    goto failed_mount_wq;
  }
  if (!set_journal_csum_feature_set(sb)) {
    ext4_msg(sb, KERN_ERR,
             "Failed to set journal checksum "
             "feature set");
    goto failed_mount_wq;
  }
  switch (test_opt(sb, DATA_FLAGS)) {
  case 0:
    if (jbd2_journal_check_available_features(node->s_journal, 0, 0,
                                              JBD2_FEATURE_INCOMPAT_REVOKE))
      set_opt(sb, ORDERED_DATA);
    else
      set_opt(sb, JOURNAL_DATA);
    break;
  case EXT4_MOUNT_ORDERED_DATA:
  case EXT4_MOUNT_WRITEBACK_DATA:
    if (!jbd2_journal_check_available_features(node->s_journal, 0, 0,
                                               JBD2_FEATURE_INCOMPAT_REVOKE)) {
      ext4_msg(sb, KERN_ERR,
               "Journal does not support "
               "requested data journaling mode");
      goto failed_mount_wq;
    }
  default:
    break;
  }
  set_task_ioprio(node->s_journal->j_task, journal_ioprio);
  node->s_journal->j_commit_callback = ext4_journal_commit_callback;
no_journal:
  node->s_mb_cache = ext4_xattr_create_cache();
  if (!node->s_mb_cache) {
    ext4_msg(sb, KERN_ERR, "Failed to create an mb_cache");
    goto failed_mount_wq;
  }
  if ((DUMMY_ENCRYPTION_ENABLED(node) || ext4_has_feature_encrypt(sb)) &&
      (config != PAGE_SIZE)) {
    ext4_msg(sb, KERN_ERR, "Unsupported blocksize for fs encryption");
    goto failed_mount_wq;
  }
  if (DUMMY_ENCRYPTION_ENABLED(node) && !(sb->s_flags & MS_RDONLY) &&
      !ext4_has_feature_encrypt(sb)) {
    ext4_set_feature_encrypt(sb);
    ext4_commit_super(sb, 1);
  }
  if (packet->s_overhead_clusters)
    node->s_overhead = le32_to_cpu(packet->s_overhead_clusters);
  else {
    dexdump = ext4_calculate_overhead(sb);
    if (dexdump)
      goto failed_mount_wq;
  }
  EXT4_SB(sb)->rsv_conversion_wq =
      alloc_workqueue("ext4-rsv-conversion", WQ_MEM_RECLAIM | WQ_UNBOUND, 1);
  if (!EXT4_SB(sb)->rsv_conversion_wq) {
    printk(KERN_ERR "EXT4-fs: failed to create workqueue\n");
    ret = -ENOMEM;
    goto failed_mount4;
  }
  list = ext4_iget(sb, EXT4_ROOT_INO);
  if (IS_ERR(list)) {
    ext4_msg(sb, KERN_ERR, "get root inode failed");
    ret = PTR_ERR(list);
    list = NULL;
    goto failed_mount4;
  }
  if (!S_ISDIR(list->i_mode) || !list->i_blocks || !list->i_size) {
    ext4_msg(sb, KERN_ERR, "corrupt root inode, run e2fsck");
    iput(list);
    goto failed_mount4;
  }
  sb->s_root = d_make_root(list);
  if (!sb->s_root) {
    ext4_msg(sb, KERN_ERR, "get root dentry failed");
    ret = -ENOMEM;
    goto failed_mount4;
  }
  if (ext4_setup_super(sb, packet, sb->s_flags & MS_RDONLY))
    sb->s_flags |= MS_RDONLY;
  if (EXT4_GOOD_OLD_INODE_SIZE < node->s_inode_size) {
    node->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    if (ext4_has_feature_extra_isize(sb)) {
      if (node->s_want_extra_isize < le16_to_cpu(packet->s_want_extra_isize))
        node->s_want_extra_isize = le16_to_cpu(packet->s_want_extra_isize);
      if (node->s_want_extra_isize < le16_to_cpu(packet->s_min_extra_isize))
        node->s_want_extra_isize = le16_to_cpu(packet->s_min_extra_isize);
    }
  }
  if (node->s_inode_size <
      EXT4_GOOD_OLD_INODE_SIZE + node->s_want_extra_isize) {
    node->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    ext4_msg(sb, KERN_INFO,
             "required extra inode space not"
             "available");
  }
  ext4_set_resv_clusters(sb);
  dexdump = ext4_setup_system_zone(sb);
  if (dexdump) {
    ext4_msg(sb, KERN_ERR,
             "failed to initialize system "
             "zone (%d)",
             dexdump);
    goto failed_mount4a;
  }
  ext4_ext_init(sb);
  dexdump = ext4_mb_init(sb);
  if (dexdump) {
    ext4_msg(sb, KERN_ERR, "failed to initialize mballoc (%d)", dexdump);
    goto failed_mount5;
  }
  oldval = ext4_count_free_clusters(sb);
  ext4_free_blocks_count_set(node->s_es, EXT4_C2B(node, oldval));
  dexdump =
      percpu_counter_init(&node->s_freeclusters_counter, oldval, GFP_KERNEL);
  if (!dexdump) {
    unsigned long s = ext4_count_free_inodes(sb);
    node->s_es->s_free_inodes_count = cpu_to_le32(s);
    dexdump = percpu_counter_init(&node->s_freeinodes_counter, s, GFP_KERNEL);
  }
  if (!dexdump)
    dexdump = percpu_counter_init(&node->s_dirs_counter, ext4_count_dirs(sb),
                                  GFP_KERNEL);
  if (!dexdump)
    dexdump =
        percpu_counter_init(&node->s_dirtyclusters_counter, 0, GFP_KERNEL);
  if (!dexdump)
    dexdump = percpu_init_rwsem(&node->s_journal_flag_rwsem);
  if (dexdump) {
    ext4_msg(sb, KERN_ERR, "insufficient memory");
    goto failed_mount6;
  }
  if (ext4_has_feature_flex_bg(sb))
    if (!ext4_fill_flex_info(sb)) {
      ext4_msg(sb, KERN_ERR,
               "unable to initialize "
               "flex_bg meta info!");
      goto failed_mount6;
    }
  dexdump = ext4_register_li_request(sb, first_not_zeroed);
  if (dexdump)
    goto failed_mount6;
  dexdump = ext4_register_sysfs(sb);
  if (dexdump)
    goto failed_mount7;
#ifdef CONFIG_QUOTA if (ext4_has_feature_quota(sb) &&
                          !(sb->s_flags & MS_RDONLY)) {
    dexdump = ext4_enable_quotas(sb);
    if (dexdump)
      goto failed_mount8;
  }
#endif EXT4_SB(sb)->s_mount_state |= EXT4_ORPHAN_FS;
  ext4_orphan_cleanup(sb, packet);
  EXT4_SB(sb)->s_mount_state &= ~EXT4_ORPHAN_FS;
  if (request) {
    ext4_msg(sb, KERN_INFO, "recovery complete");
    ext4_mark_recovery_complete(sb, packet);
  }
  if (EXT4_SB(sb)->s_journal) {
    if (test_opt(sb, DATA_FLAGS) == EXT4_MOUNT_JOURNAL_DATA)
      section_name = " journalled data mode";
    else if (test_opt(sb, DATA_FLAGS) == EXT4_MOUNT_ORDERED_DATA)
      section_name = " ordered data mode";
    else
      section_name = " writeback data mode";
  } else
    section_name = "out journal";
  if (test_opt(sb, DISCARD)) {
    struct request_queue *min = bdev_get_queue(sb->s_bdev);
    if (!blk_queue_discard(min))
      ext4_msg(sb, KERN_WARNING,
               "mounting with \"discard\" option, but "
               "the device does not support discard");
  }
  if (___ratelimit(&ext4_mount_msg_ratelimit, "EXT4-fs mount"))
    ext4_msg(sb, KERN_INFO,
             "mounted filesystem with%s. "
             "Opts: %.*s%s%s",
             section_name, (int)sizeof(node->s_es->s_mount_opts),
             node->s_es->s_mount_opts, *node->s_es->s_mount_opts ? "; " : "",
             stack);
  if (packet->s_error_count)
    mod_timer(&node->s_err_report, jiffies + 300 * HZ);
  ratelimit_state_init(&node->s_err_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&node->s_warning_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&node->s_msg_ratelimit_state, 5 * HZ, 10);
  kfree(stack);
#ifdef CONFIG_EXT4_FS_ENCRYPTION memcpy(
      node->key_prefix, EXT4_KEY_DESC_PREFIX, EXT4_KEY_DESC_PREFIX_SIZE);
  node->key_prefix_size = EXT4_KEY_DESC_PREFIX_SIZE;
#endif return 0;
cantfind_ext4:
  if (!maxcount)
    ext4_msg(sb, KERN_ERR, "VFS: Can't find ext4 filesystem");
  goto failed_mount;
#ifdef CONFIG_QUOTA failed_mount8 : ext4_unregister_sysfs(sb);
#endif failed_mount7 : ext4_unregister_li_request(sb);
failed_mount6:
  ext4_mb_release(sb);
  if (node->s_flex_groups)
    kvfree(node->s_flex_groups);
  percpu_counter_destroy(&node->s_freeclusters_counter);
  percpu_counter_destroy(&node->s_freeinodes_counter);
  percpu_counter_destroy(&node->s_dirs_counter);
  percpu_counter_destroy(&node->s_dirtyclusters_counter);
failed_mount5:
  ext4_ext_release(sb);
  ext4_release_system_zone(sb);
failed_mount4a:
  dput(sb->s_root);
  sb->s_root = NULL;
failed_mount4:
  ext4_msg(sb, KERN_ERR, "mount failed");
  if (EXT4_SB(sb)->rsv_conversion_wq)
    destroy_workqueue(EXT4_SB(sb)->rsv_conversion_wq);
failed_mount_wq:
  if (node->s_mb_cache) {
    ext4_xattr_destroy_cache(node->s_mb_cache);
    node->s_mb_cache = NULL;
  }
  if (node->s_journal) {
    jbd2_journal_destroy(node->s_journal);
    node->s_journal = NULL;
  }
failed_mount3a:
  ext4_es_unregister_shrinker(node);
failed_mount3:
  del_timer_sync(&node->s_err_report);
  if (node->s_mmp_tsk)
    kthread_stop(node->s_mmp_tsk);
failed_mount2:
  key = 0;
  while (out_len > key) {
    brelse(node->s_group_desc[key]);
    key++;
  }
  kvfree(node->s_group_desc);
failed_mount:
  if (node->s_chksum_driver)
    crypto_free_shash(node->s_chksum_driver);
#ifdef CONFIG_QUOTA key = 0;
  while (key < EXT4_MAXQUOTAS) {
    kfree(node->s_qf_names[key]);
    key++;
  }
#endif ext4_blkdev_remove(node);
  brelse(bh);
out_fail:
  sb->s_fs_info = NULL;
  kfree(node->s_blockgroup_lock);
out_free_base:
  kfree(node);
  kfree(stack);
  return dexdump ? dexdump : ret;
}