static int ext4_fill_super(struct super_block *types_size, void *value,
                           int sg) {
  char *substrs = kstrdup(value, GFP_KERNEL);
  struct buffer_head *aux;
  struct ext4_super_block *inode = NULL;
  struct ext4_sb_info *blue = kzalloc(sizeof(*blue), GFP_KERNEL);
  ext4_fsblk_t pkt;
  ext4_fsblk_t prec = get_sb_block(&value);
  ext4_fsblk_t host_call;
  unsigned long pp = 0;
  unsigned long desc = 0;
  unsigned long w;
  struct inode *base;
  const char *x1;
  int tv_usec = -ENOMEM;
  int mrb, length;
  unsigned int rt;
  unsigned int bus;
  int avail_out, quantum_type, method;
  __u64 prev;
  int res = 0;
  unsigned int xid = DEFAULT_JOURNAL_IOPRIO;
  ext4_group_t size_t;
  if ((value && !substrs) || !blue)
    goto out_free_base;
  blue->s_blockgroup_lock = kzalloc(sizeof(struct blockgroup_lock), GFP_KERNEL);
  if (!blue->s_blockgroup_lock)
    goto out_free_base;
  types_size->s_fs_info = blue;
  blue->s_sb = types_size;
  blue->s_inode_readahead_blks = EXT4_DEF_INODE_READAHEAD_BLKS;
  blue->s_sb_block = prec;
  if (types_size->s_bdev->bd_part)
    blue->s_sectors_written_start =
        part_stat_read(types_size->s_bdev->bd_part, sectors[1]);
  strreplace(types_size->s_id, '   / ', '   ! ');
  tv_usec = -EINVAL;
  mrb = sb_min_blocksize(types_size, EXT4_MIN_BLOCK_SIZE);
  if (!mrb) {
    ext4_msg(types_size, KERN_ERR, "unable to set blocksize");
    goto out_fail;
  }
  if (EXT4_MIN_BLOCK_SIZE == mrb) {
    host_call = prec;
  } else {
    host_call = prec * EXT4_MIN_BLOCK_SIZE;
    pp = do_div(host_call, mrb);
  }
  if (!(aux = sb_bread_unmovable(types_size, host_call))) {
    ext4_msg(types_size, KERN_ERR, "unable to read superblock");
    goto out_fail;
  }
  inode = (struct ext4_super_block *)(aux->b_data + pp);
  blue->s_es = inode;
  types_size->s_magic = le16_to_cpu(inode->s_magic);
  if (EXT4_SUPER_MAGIC != types_size->s_magic)
    goto cantfind_ext4;
  blue->s_kbytes_written = le64_to_cpu(inode->s_kbytes_written);
  if (ext4_has_feature_metadata_csum(types_size) &&
      ext4_has_feature_gdt_csum(types_size))
    ext4_warning(types_size, "metadata_csum and uninit_bg are "
                             "redundant flags; please run fsck.");
  if (!ext4_verify_csum_type(types_size, inode)) {
    ext4_msg(types_size, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "unknown checksum algorithm.");
    sg = 1;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_metadata_csum(types_size)) {
    blue->s_chksum_driver = crypto_alloc_shash("crc32c", 0, 0);
    if (IS_ERR(blue->s_chksum_driver)) {
      ext4_msg(types_size, KERN_ERR, "Cannot load crc32c driver.");
      tv_usec = PTR_ERR(blue->s_chksum_driver);
      blue->s_chksum_driver = NULL;
      goto failed_mount;
    }
  }
  if (!ext4_superblock_csum_verify(types_size, inode)) {
    ext4_msg(types_size, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "invalid superblock checksum.  Run e2fsck?");
    sg = 1;
    tv_usec = -EFSBADCRC;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_csum_seed(types_size))
    blue->s_csum_seed = le32_to_cpu(inode->s_checksum_seed);
  else if (ext4_has_metadata_csum(types_size))
    blue->s_csum_seed =
        ext4_chksum(blue, ~0, inode->s_uuid, sizeof(inode->s_uuid));
  w = le32_to_cpu(inode->s_default_mount_opts);
  set_opt(types_size, INIT_INODE_TABLE);
  if (w & EXT4_DEFM_DEBUG)
    set_opt(types_size, DEBUG);
  if (w & EXT4_DEFM_BSDGROUPS)
    set_opt(types_size, GRPID);
  if (w & EXT4_DEFM_UID16)
    set_opt(types_size, NO_UID32);
  set_opt(types_size, XATTR_USER);
#ifdef CONFIG_EXT4_FS_POSIX_ACL set_opt(types_size, POSIX_ACL);
#endif if (ext4_has_metadata_csum(types_size))
      set_opt(types_size, JOURNAL_CHECKSUM);
  if (EXT4_DEFM_JMODE_DATA == (w & EXT4_DEFM_JMODE))
    set_opt(types_size, JOURNAL_DATA);
  else if (EXT4_DEFM_JMODE_ORDERED == (w & EXT4_DEFM_JMODE))
    set_opt(types_size, ORDERED_DATA);
  else if (EXT4_DEFM_JMODE_WBACK == (w & EXT4_DEFM_JMODE))
    set_opt(types_size, WRITEBACK_DATA);
  if (EXT4_ERRORS_PANIC != le16_to_cpu(blue->s_es->s_errors))
    if (EXT4_ERRORS_CONTINUE == le16_to_cpu(blue->s_es->s_errors))
      set_opt(types_size, ERRORS_CONT);
    else
      set_opt(types_size, ERRORS_RO);
  else
    set_opt(types_size, ERRORS_PANIC);
  set_opt(types_size, BLOCK_VALIDITY);
  if (w & EXT4_DEFM_DISCARD)
    set_opt(types_size, DISCARD);
  blue->s_resuid = make_kuid(&init_user_ns, le16_to_cpu(inode->s_def_resuid));
  blue->s_resgid = make_kgid(&init_user_ns, le16_to_cpu(inode->s_def_resgid));
  blue->s_commit_interval = JBD2_DEFAULT_MAX_COMMIT_AGE * HZ;
  blue->s_min_batch_time = EXT4_DEF_MIN_BATCH_TIME;
  blue->s_max_batch_time = EXT4_DEF_MAX_BATCH_TIME;
  if (0 == (w & EXT4_DEFM_NOBARRIER))
    set_opt(types_size, BARRIER);
  if (!IS_EXT3_SB(types_size) && !IS_EXT2_SB(types_size) &&
      (0 == (w & EXT4_DEFM_NODELALLOC)))
    set_opt(types_size, DELALLOC);
  blue->s_li_wait_mult = EXT4_DEF_LI_WAIT_MULT;
  if (blue->s_es->header[0]) {
    char *header =
        kstrndup(blue->s_es->header, sizeof(blue->s_es->header), GFP_KERNEL);
    if (!header)
      goto failed_mount;
    if (!parse_options(header, types_size, &desc, &xid, 0)) {
      ext4_msg(types_size, KERN_WARNING,
               "failed to parse options in superblock: %s", header);
    }
    kfree(header);
  }
  blue->s_def_mount_opt = blue->s_mount_opt;
  if (!parse_options((char *)value, types_size, &desc, &xid, 0))
    goto failed_mount;
  if (EXT4_MOUNT_JOURNAL_DATA == test_opt(types_size, DATA_FLAGS)) {
    printk_once(KERN_WARNING "EXT4-fs: Warning: mounting "
                             "with data=journal disables delayed "
                             "allocation and O_DIRECT support!\n");
    if (test_opt2(types_size, EXPLICIT_DELALLOC)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "both data=journal and delalloc");
      goto failed_mount;
    }
    if (test_opt(types_size, DIOREAD_NOLOCK)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "both data=journal and dioread_nolock");
      goto failed_mount;
    }
    if (test_opt(types_size, DAX)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "both data=journal and dax");
      goto failed_mount;
    }
    if (test_opt(types_size, DELALLOC))
      clear_opt(types_size, DELALLOC);
  } else {
    types_size->s_iflags |= SB_I_CGROUPWB;
  }
  types_size->s_flags = (types_size->s_flags & ~MS_POSIXACL) |
                        (test_opt(types_size, POSIX_ACL) ? MS_POSIXACL : 0);
  if (EXT4_GOOD_OLD_REV == le32_to_cpu(inode->s_rev_level) &&
      (ext4_has_compat_features(types_size) ||
       ext4_has_ro_compat_features(types_size) ||
       ext4_has_incompat_features(types_size)))
    ext4_msg(types_size, KERN_WARNING,
             "feature flags set on rev 0 fs, "
             "running e2fsck is recommended");
  if (cpu_to_le32(EXT4_OS_HURD) == inode->s_creator_os) {
    set_opt2(types_size, HURD_COMPAT);
    if (ext4_has_feature_64bit(types_size)) {
      ext4_msg(types_size, KERN_ERR,
               "The Hurd can't support 64-bit file systems");
      goto failed_mount;
    }
  }
  if (IS_EXT2_SB(types_size)) {
    if (ext2_feature_set_ok(types_size))
      ext4_msg(types_size, KERN_INFO,
               "mounting ext2 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(types_size, KERN_ERR,
               "couldn't mount as ext2 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (IS_EXT3_SB(types_size)) {
    if (ext3_feature_set_ok(types_size))
      ext4_msg(types_size, KERN_INFO,
               "mounting ext3 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(types_size, KERN_ERR,
               "couldn't mount as ext3 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (!ext4_feature_set_ok(types_size, (types_size->s_flags & MS_RDONLY)))
    goto failed_mount;
  mrb = BLOCK_SIZE << le32_to_cpu(inode->s_log_block_size);
  if (EXT4_MIN_BLOCK_SIZE > mrb || EXT4_MAX_BLOCK_SIZE < mrb) {
    ext4_msg(types_size, KERN_ERR,
             "Unsupported filesystem blocksize %d (%d log_block_size)", mrb,
             le32_to_cpu(inode->s_log_block_size));
    goto failed_mount;
  }
  if ((EXT4_MAX_BLOCK_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE) <
      le32_to_cpu(inode->s_log_block_size)) {
    ext4_msg(types_size, KERN_ERR, "Invalid log block size: %u",
             le32_to_cpu(inode->s_log_block_size));
    goto failed_mount;
  }
  if ((mrb / 4) < le16_to_cpu(blue->s_es->s_reserved_gdt_blocks)) {
    ext4_msg(types_size, KERN_ERR,
             "Number of reserved GDT blocks insanely large: %d",
             le16_to_cpu(blue->s_es->s_reserved_gdt_blocks));
    goto failed_mount;
  }
  if (blue->s_mount_opt & EXT4_MOUNT_DAX) {
    res = bdev_dax_supported(types_size, mrb);
    if (res)
      goto failed_mount;
  }
  if (ext4_has_feature_encrypt(types_size) && inode->s_encryption_level) {
    ext4_msg(types_size, KERN_ERR, "Unsupported encryption level %d",
             inode->s_encryption_level);
    goto failed_mount;
  }
  if (mrb != types_size->s_blocksize) {
    if (!sb_set_blocksize(types_size, mrb)) {
      ext4_msg(types_size, KERN_ERR, "bad block size %d", mrb);
      goto failed_mount;
    }
    brelse(aux);
    host_call = prec * EXT4_MIN_BLOCK_SIZE;
    pp = do_div(host_call, mrb);
    aux = sb_bread_unmovable(types_size, host_call);
    if (!aux) {
      ext4_msg(types_size, KERN_ERR, "Can't read superblock on 2nd try");
      goto failed_mount;
    }
    inode = (struct ext4_super_block *)(aux->b_data + pp);
    blue->s_es = inode;
    if (cpu_to_le16(EXT4_SUPER_MAGIC) != inode->s_magic) {
      ext4_msg(types_size, KERN_ERR, "Magic mismatch, very weird!");
      goto failed_mount;
    }
  }
  quantum_type = ext4_has_feature_huge_file(types_size);
  blue->s_bitmap_maxbytes =
      ext4_max_bitmap_size(types_size->s_blocksize_bits, quantum_type);
  types_size->s_maxbytes =
      ext4_max_size(types_size->s_blocksize_bits, quantum_type);
  if (EXT4_GOOD_OLD_REV != le32_to_cpu(inode->s_rev_level)) {
    blue->s_inode_size = le16_to_cpu(inode->s_inode_size);
    blue->s_first_ino = le32_to_cpu(inode->s_first_ino);
    if ((EXT4_GOOD_OLD_INODE_SIZE > blue->s_inode_size) ||
        (!is_power_of_2(blue->s_inode_size)) || (mrb < blue->s_inode_size)) {
      ext4_msg(types_size, KERN_ERR, "unsupported inode size: %d",
               blue->s_inode_size);
      goto failed_mount;
    }
    if (EXT4_GOOD_OLD_INODE_SIZE < blue->s_inode_size)
      types_size->s_time_gran = 1 << (EXT4_EPOCH_BITS - 2);
  } else {
    blue->s_inode_size = EXT4_GOOD_OLD_INODE_SIZE;
    blue->s_first_ino = EXT4_GOOD_OLD_FIRST_INO;
  }
  blue->s_desc_size = le16_to_cpu(inode->s_desc_size);
  if (ext4_has_feature_64bit(types_size)) {
    if (EXT4_MIN_DESC_SIZE_64BIT > blue->s_desc_size ||
        EXT4_MAX_DESC_SIZE < blue->s_desc_size ||
        !is_power_of_2(blue->s_desc_size)) {
      ext4_msg(types_size, KERN_ERR, "unsupported descriptor size %lu",
               blue->s_desc_size);
      goto failed_mount;
    }
  } else
    blue->s_desc_size = EXT4_MIN_DESC_SIZE;
  blue->s_blocks_per_group = le32_to_cpu(inode->s_blocks_per_group);
  blue->s_inodes_per_group = le32_to_cpu(inode->s_inodes_per_group);
  blue->s_inodes_per_block = mrb / EXT4_INODE_SIZE(types_size);
  if (0 == blue->s_inodes_per_block)
    goto cantfind_ext4;
  if (blue->s_inodes_per_block > blue->s_inodes_per_group ||
      mrb * 8 < blue->s_inodes_per_group) {
    ext4_msg(types_size, KERN_ERR, "invalid inodes per group: %lu\n",
             blue->s_blocks_per_group);
    goto failed_mount;
  }
  blue->s_itb_per_group = blue->s_inodes_per_group / blue->s_inodes_per_block;
  blue->s_desc_per_block = mrb / EXT4_DESC_SIZE(types_size);
  blue->s_sbh = aux;
  blue->s_mount_state = le16_to_cpu(inode->s_state);
  blue->s_addr_per_block_bits = ilog2(EXT4_ADDR_PER_BLOCK(types_size));
  blue->s_desc_per_block_bits = ilog2(EXT4_DESC_PER_BLOCK(types_size));
  for (bus = 0; 4 > bus; bus++)
    blue->s_hash_seed[bus] = le32_to_cpu(inode->s_hash_seed[bus]);
  blue->s_def_hash_version = inode->s_def_hash_version;
  if (ext4_has_feature_dir_index(types_size)) {
    bus = le32_to_cpu(inode->s_flags);
    if (bus & EXT2_FLAGS_UNSIGNED_HASH)
      blue->s_hash_unsigned = 3;
    else if (0 == (bus & EXT2_FLAGS_SIGNED_HASH)) {
#ifdef __CHAR_UNSIGNED__ if (!(types_size->s_flags & MS_RDONLY))
          inode->s_flags |= cpu_to_le32(EXT2_FLAGS_UNSIGNED_HASH);
      blue->s_hash_unsigned = 3;
#else if (!(types_size->s_flags & MS_RDONLY)) inode->s_flags |=
          cpu_to_le32(EXT2_FLAGS_SIGNED_HASH);
#endif
    }
  }
  length = BLOCK_SIZE << le32_to_cpu(inode->s_log_cluster_size);
  method = ext4_has_feature_bigalloc(types_size);
  if (method) {
    if (mrb > length) {
      ext4_msg(types_size, KERN_ERR,
               "cluster size (%d) smaller than "
               "block size (%d)",
               length, mrb);
      goto failed_mount;
    }
    if ((EXT4_MAX_CLUSTER_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE) <
        le32_to_cpu(inode->s_log_cluster_size)) {
      ext4_msg(types_size, KERN_ERR, "Invalid log cluster size: %u",
               le32_to_cpu(inode->s_log_cluster_size));
      goto failed_mount;
    }
    blue->s_cluster_bits = le32_to_cpu(inode->s_log_cluster_size) -
                           le32_to_cpu(inode->s_log_block_size);
    blue->s_clusters_per_group = le32_to_cpu(inode->s_clusters_per_group);
    if (mrb * 8 < blue->s_clusters_per_group) {
      ext4_msg(types_size, KERN_ERR, "#clusters per group too big: %lu",
               blue->s_clusters_per_group);
      goto failed_mount;
    }
    if ((blue->s_clusters_per_group * (length / mrb)) !=
        blue->s_blocks_per_group) {
      ext4_msg(types_size, KERN_ERR,
               "blocks per group (%lu) and "
               "clusters per group (%lu) inconsistent",
               blue->s_blocks_per_group, blue->s_clusters_per_group);
      goto failed_mount;
    }
  } else {
    if (mrb != length) {
      ext4_warning(types_size,
                   "fragment/cluster size (%d) != "
                   "block size (%d)",
                   length, mrb);
      length = mrb;
    }
    if (mrb * 8 < blue->s_blocks_per_group) {
      ext4_msg(types_size, KERN_ERR, "#blocks per group too big: %lu",
               blue->s_blocks_per_group);
      goto failed_mount;
    }
    blue->s_clusters_per_group = blue->s_blocks_per_group;
    blue->s_cluster_bits = 0;
  }
  blue->s_cluster_ratio = length / mrb;
  if (length << 3 == blue->s_blocks_per_group)
    set_opt2(types_size, STD_GROUP_SIZE);
  res = generic_check_addressable(types_size->s_blocksize_bits,
                                  ext4_blocks_count(inode));
  if (res) {
    ext4_msg(types_size, KERN_ERR,
             "filesystem"
             " too large to mount safely on this system");
    if (8 > sizeof(from))
      ext4_msg(types_size, KERN_WARNING, "CONFIG_LBDAF not enabled");
    goto failed_mount;
  }
  if (0 == EXT4_BLOCKS_PER_GROUP(types_size))
    goto cantfind_ext4;
  prev = types_size->s_bdev->bd_inode->i_size >> types_size->s_blocksize_bits;
  if (prev && prev < ext4_blocks_count(inode)) {
    ext4_msg(types_size, KERN_WARNING,
             "bad geometry: block count %llu "
             "exceeds size of device (%llu blocks)",
             ext4_blocks_count(inode), prev);
    goto failed_mount;
  }
  if (ext4_blocks_count(inode) <= le32_to_cpu(inode->s_first_data_block)) {
    ext4_msg(types_size, KERN_WARNING,
             "bad geometry: first data "
             "block %u is beyond end of filesystem (%llu)",
             le32_to_cpu(inode->s_first_data_block), ext4_blocks_count(inode));
    goto failed_mount;
  }
  prev = (ext4_blocks_count(inode) - le32_to_cpu(inode->s_first_data_block) +
          EXT4_BLOCKS_PER_GROUP(types_size) - 1);
  do_div(prev, EXT4_BLOCKS_PER_GROUP(types_size));
  if (((uint64_t)1 << 32) - EXT4_DESC_PER_BLOCK(types_size) < prev) {
    ext4_msg(types_size, KERN_WARNING,
             "groups count too large: %u "
             "(block count %llu, first data block %u, "
             "blocks per group %lu)",
             blue->s_groups_count, ext4_blocks_count(inode),
             le32_to_cpu(inode->s_first_data_block),
             EXT4_BLOCKS_PER_GROUP(types_size));
    goto failed_mount;
  }
  blue->s_groups_count = prev;
  blue->s_blockfile_groups =
      min_t(ext4_group_t, blue->s_groups_count,
            (EXT4_MAX_BLOCK_FILE_PHYS / EXT4_BLOCKS_PER_GROUP(types_size)));
  rt = (blue->s_groups_count + EXT4_DESC_PER_BLOCK(types_size) - 1) /
       EXT4_DESC_PER_BLOCK(types_size);
  blue->s_group_desc =
      ext4_kvmalloc(rt * sizeof(struct buffer_head *), GFP_KERNEL);
  if (blue->s_group_desc == blue->s_group_desc) {
    ext4_msg(types_size, KERN_ERR, "not enough memory");
    tv_usec = -ENOMEM;
    goto failed_mount;
  }
  bgl_lock_init(blue->s_blockgroup_lock);
  for (bus = 0; rt > bus; bus++) {
    pkt = descriptor_loc(types_size, host_call, bus);
    blue->s_group_desc[bus] = sb_bread_unmovable(types_size, pkt);
    if (!blue->s_group_desc[bus]) {
      ext4_msg(types_size, KERN_ERR, "can't read group descriptor %d", bus);
      rt = bus;
      goto failed_mount2;
    }
  }
  if (!ext4_check_descriptors(types_size, host_call, &size_t)) {
    ext4_msg(types_size, KERN_ERR, "group descriptors corrupted!");
    tv_usec = -EFSCORRUPTED;
    goto failed_mount2;
  }
  blue->s_gdb_count = rt;
  get_random_bytes(&blue->s_next_generation, sizeof(u32));
  spin_lock_init(&blue->s_next_gen_lock);
  setup_timer(&blue->s_err_report, print_daily_error_info,
              (unsigned long)types_size);
  if (ext4_es_register_shrinker(blue))
    goto failed_mount3;
  blue->s_stripe = ext4_get_stripe_size(blue);
  blue->s_extent_max_zeroout_kb = 32;
  types_size->s_op = &user_nodemask;
  types_size->s_export_op = &scale;
  types_size->s_xattr = green_primary;
  types_size->s_cop = &bp;
#ifdef CONFIG_QUOTA types_size->dq_op = &output;
  if (ext4_has_feature_quota(types_size))
    types_size->s_qcop = &rsp;
  else
    types_size->s_qcop = &level;
  types_size->s_quota_types = QTYPE_MASK_USR | QTYPE_MASK_GRP | QTYPE_MASK_PRJ;
#endif memcpy(types_size->s_uuid, inode->s_uuid, sizeof(inode->s_uuid));
  INIT_LIST_HEAD(&blue->s_orphan);
  mutex_init(&blue->s_orphan_lock);
  types_size->s_root = NULL;
  avail_out = (0 != inode->s_last_orphan ||
               ext4_has_feature_journal_needs_recovery(types_size));
  if (ext4_has_feature_mmp(types_size) && !(types_size->s_flags & MS_RDONLY))
    if (ext4_multi_mount_protect(types_size, le64_to_cpu(inode->s_mmp_block)))
      goto failed_mount3a;
  if (!test_opt(types_size, NOLOAD) && ext4_has_feature_journal(types_size)) {
    if (ext4_load_journal(types_size, inode, desc))
      goto failed_mount3a;
  } else if (test_opt(types_size, NOLOAD) &&
             !(types_size->s_flags & MS_RDONLY) &&
             ext4_has_feature_journal_needs_recovery(types_size)) {
    ext4_msg(types_size, KERN_ERR,
             "required journal recovery "
             "suppressed and not mounted read-only");
    goto failed_mount_wq;
  } else {
    if (test_opt2(types_size, EXPLICIT_JOURNAL_CHECKSUM)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "journal_checksum, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (test_opt(types_size, JOURNAL_ASYNC_COMMIT)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "journal_async_commit, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (JBD2_DEFAULT_MAX_COMMIT_AGE * HZ != blue->s_commit_interval) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "commit=%lu, fs mounted w/o journal",
               blue->s_commit_interval / HZ);
      goto failed_mount_wq;
    }
    if (EXT4_MOUNT_DATA_FLAGS & (blue->s_mount_opt ^ blue->s_def_mount_opt)) {
      ext4_msg(types_size, KERN_ERR,
               "can't mount with "
               "data=, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    blue->s_def_mount_opt &= EXT4_MOUNT_JOURNAL_CHECKSUM;
    clear_opt(types_size, JOURNAL_CHECKSUM);
    clear_opt(types_size, DATA_FLAGS);
    blue->s_journal = NULL;
    avail_out = 0;
    goto no_journal;
  }
  if (ext4_has_feature_64bit(types_size) &&
      !jbd2_journal_set_features(EXT4_SB(types_size)->s_journal, 0, 0,
                                 JBD2_FEATURE_INCOMPAT_64BIT)) {
    ext4_msg(types_size, KERN_ERR, "Failed to set 64-bit journal feature");
    goto failed_mount_wq;
  }
  if (!set_journal_csum_feature_set(types_size)) {
    ext4_msg(types_size, KERN_ERR,
             "Failed to set journal checksum "
             "feature set");
    goto failed_mount_wq;
  }
  switch (test_opt(types_size, DATA_FLAGS)) {
  case 0:
    if (jbd2_journal_check_available_features(blue->s_journal, 0, 0,
                                              JBD2_FEATURE_INCOMPAT_REVOKE))
      set_opt(types_size, ORDERED_DATA);
    else
      set_opt(types_size, JOURNAL_DATA);
    break;
  case EXT4_MOUNT_ORDERED_DATA:
  case EXT4_MOUNT_WRITEBACK_DATA:
    if (!jbd2_journal_check_available_features(blue->s_journal, 0, 0,
                                               JBD2_FEATURE_INCOMPAT_REVOKE)) {
      ext4_msg(types_size, KERN_ERR,
               "Journal does not support "
               "requested data journaling mode");
      goto failed_mount_wq;
    }
  default:
    break;
  }
  set_task_ioprio(blue->s_journal->j_task, xid);
  blue->s_journal->j_commit_callback = file_size;
no_journal:
  blue->s_mb_cache = ext4_xattr_create_cache();
  if (!blue->s_mb_cache) {
    ext4_msg(types_size, KERN_ERR, "Failed to create an mb_cache");
    goto failed_mount_wq;
  }
  if ((DUMMY_ENCRYPTION_ENABLED(blue) ||
       ext4_has_feature_encrypt(types_size)) &&
      (PAGE_SIZE != mrb)) {
    ext4_msg(types_size, KERN_ERR, "Unsupported blocksize for fs encryption");
    goto failed_mount_wq;
  }
  if (DUMMY_ENCRYPTION_ENABLED(blue) && !(types_size->s_flags & MS_RDONLY) &&
      !ext4_has_feature_encrypt(types_size)) {
    ext4_set_feature_encrypt(types_size);
    ext4_commit_super(types_size, 1);
  }
  if (inode->s_overhead_clusters)
    blue->s_overhead = le32_to_cpu(inode->s_overhead_clusters);
  else {
    res = ext4_calculate_overhead(types_size);
    if (res)
      goto failed_mount_wq;
  }
  EXT4_SB(types_size)->rsv_conversion_wq =
      alloc_workqueue("ext4-rsv-conversion", WQ_MEM_RECLAIM | WQ_UNBOUND, 1);
  if (!EXT4_SB(types_size)->rsv_conversion_wq) {
    printk(KERN_ERR "EXT4-fs: failed to create workqueue\n");
    tv_usec = -ENOMEM;
    goto failed_mount4;
  }
  base = ext4_iget(types_size, EXT4_ROOT_INO);
  if (IS_ERR(base)) {
    ext4_msg(types_size, KERN_ERR, "get root inode failed");
    tv_usec = PTR_ERR(base);
    base = NULL;
    goto failed_mount4;
  }
  if (!S_ISDIR(base->i_mode) || !base->i_blocks || !base->i_size) {
    ext4_msg(types_size, KERN_ERR, "corrupt root inode, run e2fsck");
    iput(base);
    goto failed_mount4;
  }
  types_size->s_root = d_make_root(base);
  if (!types_size->s_root) {
    ext4_msg(types_size, KERN_ERR, "get root dentry failed");
    tv_usec = -ENOMEM;
    goto failed_mount4;
  }
  if (ext4_setup_super(types_size, inode, types_size->s_flags & MS_RDONLY))
    types_size->s_flags |= MS_RDONLY;
  if (EXT4_GOOD_OLD_INODE_SIZE < blue->s_inode_size) {
    blue->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    if (ext4_has_feature_extra_isize(types_size)) {
      if (le16_to_cpu(inode->s_want_extra_isize) > blue->s_want_extra_isize)
        blue->s_want_extra_isize = le16_to_cpu(inode->s_want_extra_isize);
      if (le16_to_cpu(inode->s_min_extra_isize) > blue->s_want_extra_isize)
        blue->s_want_extra_isize = le16_to_cpu(inode->s_min_extra_isize);
    }
  }
  if (blue->s_inode_size <
      EXT4_GOOD_OLD_INODE_SIZE + blue->s_want_extra_isize) {
    blue->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    ext4_msg(types_size, KERN_INFO,
             "required extra inode space not"
             "available");
  }
  ext4_set_resv_clusters(types_size);
  res = ext4_setup_system_zone(types_size);
  if (res) {
    ext4_msg(types_size, KERN_ERR,
             "failed to initialize system "
             "zone (%d)",
             res);
    goto failed_mount4a;
  }
  ext4_ext_init(types_size);
  res = ext4_mb_init(types_size);
  if (res) {
    ext4_msg(types_size, KERN_ERR, "failed to initialize mballoc (%d)", res);
    goto failed_mount5;
  }
  pkt = ext4_count_free_clusters(types_size);
  ext4_free_blocks_count_set(blue->s_es, EXT4_C2B(blue, pkt));
  res = percpu_counter_init(&blue->s_freeclusters_counter, pkt, GFP_KERNEL);
  if (!res) {
    unsigned long tv = ext4_count_free_inodes(types_size);
    blue->s_es->s_free_inodes_count = cpu_to_le32(tv);
    res = percpu_counter_init(&blue->s_freeinodes_counter, tv, GFP_KERNEL);
  }
  if (!res)
    res = percpu_counter_init(&blue->s_dirs_counter,
                              ext4_count_dirs(types_size), GFP_KERNEL);
  if (!res)
    res = percpu_counter_init(&blue->s_dirtyclusters_counter, 0, GFP_KERNEL);
  if (!res)
    res = percpu_init_rwsem(&blue->s_journal_flag_rwsem);
  if (res) {
    ext4_msg(types_size, KERN_ERR, "insufficient memory");
    goto failed_mount6;
  }
  if (ext4_has_feature_flex_bg(types_size))
    if (!ext4_fill_flex_info(types_size)) {
      ext4_msg(types_size, KERN_ERR,
               "unable to initialize "
               "flex_bg meta info!");
      goto failed_mount6;
    }
  res = ext4_register_li_request(types_size, size_t);
  if (res)
    goto failed_mount6;
  res = ext4_register_sysfs(types_size);
  if (res)
    goto failed_mount7;
#ifdef CONFIG_QUOTA if (ext4_has_feature_quota(types_size) &&
                          !(types_size->s_flags & MS_RDONLY)) {
    res = ext4_enable_quotas(types_size);
    if (res)
      goto failed_mount8;
  }
#endif EXT4_SB(types_size)->s_mount_state |= EXT4_ORPHAN_FS;
  ext4_orphan_cleanup(types_size, inode);
  EXT4_SB(types_size)->s_mount_state &= ~EXT4_ORPHAN_FS;
  if (avail_out) {
    ext4_msg(types_size, KERN_INFO, "recovery complete");
    ext4_mark_recovery_complete(types_size, inode);
  }
  if (EXT4_SB(types_size)->s_journal) {
    if (EXT4_MOUNT_JOURNAL_DATA == test_opt(types_size, DATA_FLAGS))
      x1 = " journalled data mode";
    else if (EXT4_MOUNT_ORDERED_DATA == test_opt(types_size, DATA_FLAGS))
      x1 = " ordered data mode";
    else
      x1 = " writeback data mode";
  } else
    x1 = "out journal";
  if (test_opt(types_size, DISCARD)) {
    struct request_queue *src = bdev_get_queue(types_size->s_bdev);
    if (!blk_queue_discard(src))
      ext4_msg(types_size, KERN_WARNING,
               "mounting with \"discard\" option, but "
               "the device does not support discard");
  }
  if (___ratelimit(&ext4_mount_msg_ratelimit, "EXT4-fs mount"))
    ext4_msg(types_size, KERN_INFO,
             "mounted filesystem with%s. "
             "Opts: %.*s%s%s",
             x1, (int)sizeof(blue->s_es->header), blue->s_es->header,
             *blue->s_es->header ? "; " : "", substrs);
  if (inode->s_error_count)
    mod_timer(&blue->s_err_report, jiffies + 300 * HZ);
  ratelimit_state_init(&blue->s_err_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&blue->s_warning_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&blue->s_msg_ratelimit_state, 5 * HZ, 10);
  kfree(substrs);
#ifdef CONFIG_EXT4_FS_ENCRYPTION memcpy(
      blue->key_prefix, EXT4_KEY_DESC_PREFIX, EXT4_KEY_DESC_PREFIX_SIZE);
  blue->key_prefix_size = EXT4_KEY_DESC_PREFIX_SIZE;
#endif return 0;
cantfind_ext4:
  if (!sg)
    ext4_msg(types_size, KERN_ERR, "VFS: Can't find ext4 filesystem");
  goto failed_mount;
#ifdef CONFIG_QUOTA failed_mount8 : ext4_unregister_sysfs(types_size);
#endif failed_mount7 : ext4_unregister_li_request(types_size);
failed_mount6:
  ext4_mb_release(types_size);
  if (blue->s_flex_groups)
    kvfree(blue->s_flex_groups);
  percpu_counter_destroy(&blue->s_freeclusters_counter);
  percpu_counter_destroy(&blue->s_freeinodes_counter);
  percpu_counter_destroy(&blue->s_dirs_counter);
  percpu_counter_destroy(&blue->s_dirtyclusters_counter);
failed_mount5:
  ext4_ext_release(types_size);
  ext4_release_system_zone(types_size);
failed_mount4a:
  dput(types_size->s_root);
  types_size->s_root = NULL;
failed_mount4:
  ext4_msg(types_size, KERN_ERR, "mount failed");
  if (EXT4_SB(types_size)->rsv_conversion_wq)
    destroy_workqueue(EXT4_SB(types_size)->rsv_conversion_wq);
failed_mount_wq:
  if (blue->s_mb_cache) {
    ext4_xattr_destroy_cache(blue->s_mb_cache);
    blue->s_mb_cache = NULL;
  }
  if (blue->s_journal) {
    jbd2_journal_destroy(blue->s_journal);
    blue->s_journal = NULL;
  }
failed_mount3a:
  ext4_es_unregister_shrinker(blue);
failed_mount3:
  del_timer_sync(&blue->s_err_report);
  if (blue->s_mmp_tsk)
    kthread_stop(blue->s_mmp_tsk);
failed_mount2:
  bus = 0;
  while (rt > bus) {
    brelse(blue->s_group_desc[bus]);
    bus++;
  }
  kvfree(blue->s_group_desc);
failed_mount:
  if (blue->s_chksum_driver)
    crypto_free_shash(blue->s_chksum_driver);
#ifdef CONFIG_QUOTA bus = 0;
  while (EXT4_MAXQUOTAS > bus) {
    kfree(blue->s_qf_names[bus]);
    bus++;
  }
#endif ext4_blkdev_remove(blue);
  brelse(aux);
out_fail:
  types_size->s_fs_info = NULL;
  kfree(blue->s_blockgroup_lock);
out_free_base:
  kfree(blue);
  kfree(substrs);
  return res ? res : tv_usec;
}