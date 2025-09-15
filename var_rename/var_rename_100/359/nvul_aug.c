static int ext4_fill_super(struct super_block *debug, void *sdb, int in) {
  char *x0 = kstrdup(sdb, GFP_KERNEL);
  struct buffer_head *vda_name;
  struct ext4_super_block *rq_iov = NULL;
  struct ext4_sb_info *next = kzalloc(sizeof(*next), GFP_KERNEL);
  ext4_fsblk_t xid;
  ext4_fsblk_t pixels = get_sb_block(&sdb);
  ext4_fsblk_t x;
  unsigned long sa = 0;
  unsigned long opaque = 0;
  unsigned long second;
  struct inode *noff;
  const char *rbin;
  int num = -ENOMEM;
  int std, ops;
  unsigned int gb;
  unsigned int to;
  int link_shdr, avctx, quantum_info;
  __u64 ns;
  int j = 0;
  unsigned int rpy = DEFAULT_JOURNAL_IOPRIO;
  ext4_group_t l_tcp;
  if ((sdb && !x0) || !next)
    goto out_free_base;
  next->s_blockgroup_lock = kzalloc(sizeof(struct blockgroup_lock), GFP_KERNEL);
  if (!next->s_blockgroup_lock)
    goto out_free_base;
  debug->s_fs_info = next;
  next->s_sb = debug;
  next->s_inode_readahead_blks = EXT4_DEF_INODE_READAHEAD_BLKS;
  next->s_sb_block = pixels;
  if (debug->s_bdev->bd_part)
    next->s_sectors_written_start = part_stat_read(
        debug->s_bdev->bd_part, sectors[1]); /* Cleanup superblock name */
  strreplace(debug->s_id, '/', '!');         /* -EINVAL is default */
  num = -EINVAL;
  std = sb_min_blocksize(debug, EXT4_MIN_BLOCK_SIZE);
  if (!std) {
    ext4_msg(debug, KERN_ERR, "unable to set blocksize");
    goto out_fail;
  } /*
     * The ext4 superblock will not be buffer aligned for other than 1kB
     * block sizes.  We need to calculate the offset from buffer start.
     */
  if (std != EXT4_MIN_BLOCK_SIZE) {
    x = pixels * EXT4_MIN_BLOCK_SIZE;
    sa = do_div(x, std);
  } else {
    x = pixels;
  }
  if (!(vda_name = sb_bread_unmovable(debug, x))) {
    ext4_msg(debug, KERN_ERR, "unable to read superblock");
    goto out_fail;
  } /*
     * Note: s_es must be initialized as soon as possible because
     *       some ext4 macro-instructions depend on its value
     */
  rq_iov = (struct ext4_super_block *)(vda_name->b_data + sa);
  next->s_es = rq_iov;
  debug->s_magic = le16_to_cpu(rq_iov->s_magic);
  if (debug->s_magic != EXT4_SUPER_MAGIC)
    goto cantfind_ext4;
  next->s_kbytes_written =
      le64_to_cpu(rq_iov->s_kbytes_written); /* Warn if metadata_csum and
                                                gdt_csum are both set. */
  if (ext4_has_feature_metadata_csum(debug) && ext4_has_feature_gdt_csum(debug))
    ext4_warning(debug,
                 "metadata_csum and uninit_bg are "
                 "redundant flags; please run fsck."); /* Check for a known
                                                          checksum algorithm */
  if (!ext4_verify_csum_type(debug, rq_iov)) {
    ext4_msg(debug, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "unknown checksum algorithm.");
    in = 1;
    goto cantfind_ext4;
  } /* Load the checksum driver */
  if (ext4_has_feature_metadata_csum(debug)) {
    next->s_chksum_driver = crypto_alloc_shash("crc32c", 0, 0);
    if (IS_ERR(next->s_chksum_driver)) {
      ext4_msg(debug, KERN_ERR, "Cannot load crc32c driver.");
      num = PTR_ERR(next->s_chksum_driver);
      next->s_chksum_driver = NULL;
      goto failed_mount;
    }
  } /* Check superblock checksum */
  if (!ext4_superblock_csum_verify(debug, rq_iov)) {
    ext4_msg(debug, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "invalid superblock checksum.  Run e2fsck?");
    in = 1;
    num = -EFSBADCRC;
    goto cantfind_ext4;
  } /* Precompute checksum seed for all metadata */
  if (ext4_has_feature_csum_seed(debug))
    next->s_csum_seed = le32_to_cpu(rq_iov->s_checksum_seed);
  else if (ext4_has_metadata_csum(debug))
    next->s_csum_seed =
        ext4_chksum(next, ~0, rq_iov->s_uuid,
                    sizeof(rq_iov->s_uuid)); /* Set defaults before we parse the
                                                mount options */
  second = le32_to_cpu(rq_iov->s_default_mount_opts);
  set_opt(debug, INIT_INODE_TABLE);
  if (second & EXT4_DEFM_DEBUG)
    set_opt(debug, DEBUG);
  if (second & EXT4_DEFM_BSDGROUPS)
    set_opt(debug, GRPID);
  if (second & EXT4_DEFM_UID16)
    set_opt(debug,
            NO_UID32); /* xattr user namespace & acls are now defaulted on */
  set_opt(debug, XATTR_USER);
#ifdef CONFIG_EXT4_FS_POSIX_ACL set_opt(debug, POSIX_ACL);
#endif /* don't forget to enable journal_csum when metadata_csum is enabled.
          */
      if (ext4_has_metadata_csum(debug)) set_opt(debug, JOURNAL_CHECKSUM);
  if ((second & EXT4_DEFM_JMODE) == EXT4_DEFM_JMODE_DATA)
    set_opt(debug, JOURNAL_DATA);
  else if ((second & EXT4_DEFM_JMODE) == EXT4_DEFM_JMODE_ORDERED)
    set_opt(debug, ORDERED_DATA);
  else if ((second & EXT4_DEFM_JMODE) == EXT4_DEFM_JMODE_WBACK)
    set_opt(debug, WRITEBACK_DATA);
  if (le16_to_cpu(next->s_es->s_errors) == EXT4_ERRORS_PANIC)
    set_opt(debug, ERRORS_PANIC);
  else if (le16_to_cpu(next->s_es->s_errors) == EXT4_ERRORS_CONTINUE)
    set_opt(debug, ERRORS_CONT);
  else
    set_opt(debug, ERRORS_RO); /* block_validity enabled by default; disable
                                  with noblock_validity */
  set_opt(debug, BLOCK_VALIDITY);
  if (second & EXT4_DEFM_DISCARD)
    set_opt(debug, DISCARD);
  next->s_resuid = make_kuid(&init_user_ns, le16_to_cpu(rq_iov->s_def_resuid));
  next->s_resgid = make_kgid(&init_user_ns, le16_to_cpu(rq_iov->s_def_resgid));
  next->s_commit_interval = JBD2_DEFAULT_MAX_COMMIT_AGE * HZ;
  next->s_min_batch_time = EXT4_DEF_MIN_BATCH_TIME;
  next->s_max_batch_time = EXT4_DEF_MAX_BATCH_TIME;
  if ((second & EXT4_DEFM_NOBARRIER) == 0)
    set_opt(debug, BARRIER); /*
                              * enable delayed allocation by default
                              * Use -o nodelalloc to turn it off
                              */
  if (!IS_EXT3_SB(debug) && !IS_EXT2_SB(debug) &&
      ((second & EXT4_DEFM_NODELALLOC) == 0))
    set_opt(debug, DELALLOC); /*
                               * set default s_li_wait_mult for lazyinit, for
                               * the case there is no mount option specified.
                               */
  next->s_li_wait_mult = EXT4_DEF_LI_WAIT_MULT;
  if (next->s_es->old_bit_depth[0]) {
    char *old_bit_depth =
        kstrndup(next->s_es->old_bit_depth, sizeof(next->s_es->old_bit_depth),
                 GFP_KERNEL);
    if (!old_bit_depth)
      goto failed_mount;
    if (!parse_options(old_bit_depth, debug, &opaque, &rpy, 0)) {
      ext4_msg(debug, KERN_WARNING, "failed to parse options in superblock: %s",
               old_bit_depth);
    }
    kfree(old_bit_depth);
  }
  next->s_def_mount_opt = next->s_mount_opt;
  if (!parse_options((char *)sdb, debug, &opaque, &rpy, 0))
    goto failed_mount;
  if (test_opt(debug, DATA_FLAGS) == EXT4_MOUNT_JOURNAL_DATA) {
    printk_once(KERN_WARNING "EXT4-fs: Warning: mounting "
                             "with data=journal disables delayed "
                             "allocation and O_DIRECT support!\n");
    if (test_opt2(debug, EXPLICIT_DELALLOC)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "both data=journal and delalloc");
      goto failed_mount;
    }
    if (test_opt(debug, DIOREAD_NOLOCK)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "both data=journal and dioread_nolock");
      goto failed_mount;
    }
    if (test_opt(debug, DAX)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "both data=journal and dax");
      goto failed_mount;
    }
    if (test_opt(debug, DELALLOC))
      clear_opt(debug, DELALLOC);
  } else {
    debug->s_iflags |= SB_I_CGROUPWB;
  }
  debug->s_flags = (debug->s_flags & ~MS_POSIXACL) |
                   (test_opt(debug, POSIX_ACL) ? MS_POSIXACL : 0);
  if (le32_to_cpu(rq_iov->s_rev_level) == EXT4_GOOD_OLD_REV &&
      (ext4_has_compat_features(debug) || ext4_has_ro_compat_features(debug) ||
       ext4_has_incompat_features(debug)))
    ext4_msg(debug, KERN_WARNING,
             "feature flags set on rev 0 fs, "
             "running e2fsck is recommended");
  if (rq_iov->s_creator_os == cpu_to_le32(EXT4_OS_HURD)) {
    set_opt2(debug, HURD_COMPAT);
    if (ext4_has_feature_64bit(debug)) {
      ext4_msg(debug, KERN_ERR, "The Hurd can't support 64-bit file systems");
      goto failed_mount;
    }
  }
  if (IS_EXT2_SB(debug)) {
    if (ext2_feature_set_ok(debug))
      ext4_msg(debug, KERN_INFO,
               "mounting ext2 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(debug, KERN_ERR,
               "couldn't mount as ext2 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (IS_EXT3_SB(debug)) {
    if (ext3_feature_set_ok(debug))
      ext4_msg(debug, KERN_INFO,
               "mounting ext3 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(debug, KERN_ERR,
               "couldn't mount as ext3 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  } /*
     * Check feature flags regardless of the revision level, since we
     * previously didn't change the revision level when setting the flags,
     * so there is a chance incompat flags are set on a rev 0 filesystem.
     */
  if (!ext4_feature_set_ok(debug, (debug->s_flags & MS_RDONLY)))
    goto failed_mount;
  std = BLOCK_SIZE << le32_to_cpu(rq_iov->s_log_block_size);
  if (std < EXT4_MIN_BLOCK_SIZE || std > EXT4_MAX_BLOCK_SIZE) {
    ext4_msg(debug, KERN_ERR,
             "Unsupported filesystem blocksize %d (%d log_block_size)", std,
             le32_to_cpu(rq_iov->s_log_block_size));
    goto failed_mount;
  }
  if (le32_to_cpu(rq_iov->s_log_block_size) >
      (EXT4_MAX_BLOCK_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE)) {
    ext4_msg(debug, KERN_ERR, "Invalid log block size: %u",
             le32_to_cpu(rq_iov->s_log_block_size));
    goto failed_mount;
  }
  if (le16_to_cpu(next->s_es->s_reserved_gdt_blocks) > (std / 4)) {
    ext4_msg(debug, KERN_ERR,
             "Number of reserved GDT blocks insanely large: %d",
             le16_to_cpu(next->s_es->s_reserved_gdt_blocks));
    goto failed_mount;
  }
  if (next->s_mount_opt & EXT4_MOUNT_DAX) {
    j = bdev_dax_supported(debug, std);
    if (j)
      goto failed_mount;
  }
  if (ext4_has_feature_encrypt(debug) && rq_iov->s_encryption_level) {
    ext4_msg(debug, KERN_ERR, "Unsupported encryption level %d",
             rq_iov->s_encryption_level);
    goto failed_mount;
  }
  if (debug->s_blocksize != std) { /* Validate the filesystem blocksize */
    if (!sb_set_blocksize(debug, std)) {
      ext4_msg(debug, KERN_ERR, "bad block size %d", std);
      goto failed_mount;
    }
    brelse(vda_name);
    x = pixels * EXT4_MIN_BLOCK_SIZE;
    sa = do_div(x, std);
    vda_name = sb_bread_unmovable(debug, x);
    if (!vda_name) {
      ext4_msg(debug, KERN_ERR, "Can't read superblock on 2nd try");
      goto failed_mount;
    }
    rq_iov = (struct ext4_super_block *)(vda_name->b_data + sa);
    next->s_es = rq_iov;
    if (rq_iov->s_magic != cpu_to_le16(EXT4_SUPER_MAGIC)) {
      ext4_msg(debug, KERN_ERR, "Magic mismatch, very weird!");
      goto failed_mount;
    }
  }
  avctx = ext4_has_feature_huge_file(debug);
  next->s_bitmap_maxbytes =
      ext4_max_bitmap_size(debug->s_blocksize_bits, avctx);
  debug->s_maxbytes = ext4_max_size(debug->s_blocksize_bits, avctx);
  if (le32_to_cpu(rq_iov->s_rev_level) == EXT4_GOOD_OLD_REV) {
    next->s_inode_size = EXT4_GOOD_OLD_INODE_SIZE;
    next->s_first_ino = EXT4_GOOD_OLD_FIRST_INO;
  } else {
    next->s_inode_size = le16_to_cpu(rq_iov->s_inode_size);
    next->s_first_ino = le32_to_cpu(rq_iov->s_first_ino);
    if ((next->s_inode_size < EXT4_GOOD_OLD_INODE_SIZE) ||
        (!is_power_of_2(next->s_inode_size)) || (next->s_inode_size > std)) {
      ext4_msg(debug, KERN_ERR, "unsupported inode size: %d",
               next->s_inode_size);
      goto failed_mount;
    }
    if (next->s_inode_size > EXT4_GOOD_OLD_INODE_SIZE)
      debug->s_time_gran = 1 << (EXT4_EPOCH_BITS - 2);
  }
  next->s_desc_size = le16_to_cpu(rq_iov->s_desc_size);
  if (ext4_has_feature_64bit(debug)) {
    if (next->s_desc_size < EXT4_MIN_DESC_SIZE_64BIT ||
        next->s_desc_size > EXT4_MAX_DESC_SIZE ||
        !is_power_of_2(next->s_desc_size)) {
      ext4_msg(debug, KERN_ERR, "unsupported descriptor size %lu",
               next->s_desc_size);
      goto failed_mount;
    }
  } else
    next->s_desc_size = EXT4_MIN_DESC_SIZE;
  next->s_blocks_per_group = le32_to_cpu(rq_iov->s_blocks_per_group);
  next->s_inodes_per_group = le32_to_cpu(rq_iov->s_inodes_per_group);
  next->s_inodes_per_block = std / EXT4_INODE_SIZE(debug);
  if (next->s_inodes_per_block == 0)
    goto cantfind_ext4;
  if (next->s_inodes_per_group < next->s_inodes_per_block ||
      next->s_inodes_per_group > std * 8) {
    ext4_msg(debug, KERN_ERR, "invalid inodes per group: %lu\n",
             next->s_blocks_per_group);
    goto failed_mount;
  }
  next->s_itb_per_group = next->s_inodes_per_group / next->s_inodes_per_block;
  next->s_desc_per_block = std / EXT4_DESC_SIZE(debug);
  next->s_sbh = vda_name;
  next->s_mount_state = le16_to_cpu(rq_iov->s_state);
  next->s_addr_per_block_bits = ilog2(EXT4_ADDR_PER_BLOCK(debug));
  next->s_desc_per_block_bits = ilog2(EXT4_DESC_PER_BLOCK(debug));
  for (to = 0; to < 4; to++)
    next->s_hash_seed[to] = le32_to_cpu(rq_iov->s_hash_seed[to]);
  next->s_def_hash_version = rq_iov->s_def_hash_version;
  if (ext4_has_feature_dir_index(debug)) {
    to = le32_to_cpu(rq_iov->s_flags);
    if (to & EXT2_FLAGS_UNSIGNED_HASH)
      next->s_hash_unsigned = 3;
    else if ((to & EXT2_FLAGS_SIGNED_HASH) == 0) {
#ifdef __CHAR_UNSIGNED__ if (!(debug->s_flags & MS_RDONLY))
          rq_iov->s_flags |= cpu_to_le32(EXT2_FLAGS_UNSIGNED_HASH);
      next->s_hash_unsigned = 3;
#else if (!(debug->s_flags & MS_RDONLY)) rq_iov->s_flags |=
          cpu_to_le32(EXT2_FLAGS_SIGNED_HASH);
#endif
    }
  } /* Handle clustersize */
  ops = BLOCK_SIZE << le32_to_cpu(rq_iov->s_log_cluster_size);
  quantum_info = ext4_has_feature_bigalloc(debug);
  if (quantum_info) {
    if (ops < std) {
      ext4_msg(debug, KERN_ERR,
               "cluster size (%d) smaller than "
               "block size (%d)",
               ops, std);
      goto failed_mount;
    }
    if (le32_to_cpu(rq_iov->s_log_cluster_size) >
        (EXT4_MAX_CLUSTER_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE)) {
      ext4_msg(debug, KERN_ERR, "Invalid log cluster size: %u",
               le32_to_cpu(rq_iov->s_log_cluster_size));
      goto failed_mount;
    }
    next->s_cluster_bits = le32_to_cpu(rq_iov->s_log_cluster_size) -
                           le32_to_cpu(rq_iov->s_log_block_size);
    next->s_clusters_per_group = le32_to_cpu(rq_iov->s_clusters_per_group);
    if (next->s_clusters_per_group > std * 8) {
      ext4_msg(debug, KERN_ERR, "#clusters per group too big: %lu",
               next->s_clusters_per_group);
      goto failed_mount;
    }
    if (next->s_blocks_per_group !=
        (next->s_clusters_per_group * (ops / std))) {
      ext4_msg(debug, KERN_ERR,
               "blocks per group (%lu) and "
               "clusters per group (%lu) inconsistent",
               next->s_blocks_per_group, next->s_clusters_per_group);
      goto failed_mount;
    }
  } else {
    if (ops != std) {
      ext4_warning(debug,
                   "fragment/cluster size (%d) != "
                   "block size (%d)",
                   ops, std);
      ops = std;
    }
    if (next->s_blocks_per_group > std * 8) {
      ext4_msg(debug, KERN_ERR, "#blocks per group too big: %lu",
               next->s_blocks_per_group);
      goto failed_mount;
    }
    next->s_clusters_per_group = next->s_blocks_per_group;
    next->s_cluster_bits = 0;
  }
  next->s_cluster_ratio =
      ops /
      std; /* Do we have standard group size of clustersize * 8 blocks ? */
  if (next->s_blocks_per_group == ops << 3)
    set_opt2(debug,
             STD_GROUP_SIZE); /*
                               * Test whether we have more sectors than will fit
                               * in sector_t, and whether the max offset is
                               * addressable by the page cache.
                               */
  j = generic_check_addressable(debug->s_blocksize_bits,
                                ext4_blocks_count(rq_iov));
  if (j) {
    ext4_msg(debug, KERN_ERR,
             "filesystem"
             " too large to mount safely on this system");
    if (sizeof(white_point) < 8)
      ext4_msg(debug, KERN_WARNING, "CONFIG_LBDAF not enabled");
    goto failed_mount;
  }
  if (EXT4_BLOCKS_PER_GROUP(debug) == 0)
    goto cantfind_ext4; /* check blocks count against device size */
  ns = debug->s_bdev->bd_inode->i_size >> debug->s_blocksize_bits;
  if (ns && ext4_blocks_count(rq_iov) > ns) {
    ext4_msg(debug, KERN_WARNING,
             "bad geometry: block count %llu "
             "exceeds size of device (%llu blocks)",
             ext4_blocks_count(rq_iov), ns);
    goto failed_mount;
  } /*
     * It makes no sense for the first data block to be beyond the end
     * of the filesystem.
     */
  if (le32_to_cpu(rq_iov->s_first_data_block) >= ext4_blocks_count(rq_iov)) {
    ext4_msg(debug, KERN_WARNING,
             "bad geometry: first data "
             "block %u is beyond end of filesystem (%llu)",
             le32_to_cpu(rq_iov->s_first_data_block),
             ext4_blocks_count(rq_iov));
    goto failed_mount;
  }
  ns = (ext4_blocks_count(rq_iov) - le32_to_cpu(rq_iov->s_first_data_block) +
        EXT4_BLOCKS_PER_GROUP(debug) - 1);
  do_div(ns, EXT4_BLOCKS_PER_GROUP(debug));
  if (ns > ((uint64_t)1 << 32) - EXT4_DESC_PER_BLOCK(debug)) {
    ext4_msg(debug, KERN_WARNING,
             "groups count too large: %u "
             "(block count %llu, first data block %u, "
             "blocks per group %lu)",
             next->s_groups_count, ext4_blocks_count(rq_iov),
             le32_to_cpu(rq_iov->s_first_data_block),
             EXT4_BLOCKS_PER_GROUP(debug));
    goto failed_mount;
  }
  next->s_groups_count = ns;
  next->s_blockfile_groups =
      min_t(ext4_group_t, next->s_groups_count,
            (EXT4_MAX_BLOCK_FILE_PHYS / EXT4_BLOCKS_PER_GROUP(debug)));
  gb = (next->s_groups_count + EXT4_DESC_PER_BLOCK(debug) - 1) /
       EXT4_DESC_PER_BLOCK(debug);
  if (ext4_has_feature_meta_bg(debug)) {
    if (le32_to_cpu(rq_iov->s_first_meta_bg) >= gb) {
      ext4_msg(debug, KERN_WARNING,
               "first meta block group too large: %u "
               "(group descriptor block count %u)",
               le32_to_cpu(rq_iov->s_first_meta_bg), gb);
      goto failed_mount;
    }
  }
  next->s_group_desc =
      ext4_kvmalloc(gb * sizeof(struct buffer_head *), GFP_KERNEL);
  if (next->s_group_desc == NULL) {
    ext4_msg(debug, KERN_ERR, "not enough memory");
    num = -ENOMEM;
    goto failed_mount;
  }
  bgl_lock_init(next->s_blockgroup_lock);
  for (to = 0; to < gb; to++) {
    xid = descriptor_loc(debug, x, to);
    next->s_group_desc[to] = sb_bread_unmovable(debug, xid);
    if (!next->s_group_desc[to]) {
      ext4_msg(debug, KERN_ERR, "can't read group descriptor %d", to);
      gb = to;
      goto failed_mount2;
    }
  }
  if (!ext4_check_descriptors(debug, x, &l_tcp)) {
    ext4_msg(debug, KERN_ERR, "group descriptors corrupted!");
    num = -EFSCORRUPTED;
    goto failed_mount2;
  }
  next->s_gdb_count = gb;
  get_random_bytes(&next->s_next_generation, sizeof(u32));
  spin_lock_init(&next->s_next_gen_lock);
  setup_timer(&next->s_err_report, print_daily_error_info,
              (unsigned long)debug); /* Register extent status tree shrinker */
  if (ext4_es_register_shrinker(next))
    goto failed_mount3;
  next->s_stripe = ext4_get_stripe_size(next);
  next->s_extent_max_zeroout_kb =
      32; /*
           * set up enough so that it can read an inode
           */
  debug->s_op = &op;
  debug->s_export_op = &str_start;
  debug->s_xattr = channels;
  debug->s_cop = &user_data;
#ifdef CONFIG_QUOTA debug->dq_op = &val;
  if (ext4_has_feature_quota(debug))
    debug->s_qcop = &owner;
  else
    debug->s_qcop = &sk;
  debug->s_quota_types = QTYPE_MASK_USR | QTYPE_MASK_GRP | QTYPE_MASK_PRJ;
#endif memcpy(debug->s_uuid, rq_iov->s_uuid, sizeof(rq_iov->s_uuid));
  INIT_LIST_HEAD(&next->s_orphan); /* unlinked but open files */
  mutex_init(&next->s_orphan_lock);
  debug->s_root = NULL;
  link_shdr = (rq_iov->s_last_orphan != 0 ||
               ext4_has_feature_journal_needs_recovery(debug));
  if (ext4_has_feature_mmp(debug) && !(debug->s_flags & MS_RDONLY))
    if (ext4_multi_mount_protect(debug, le64_to_cpu(rq_iov->s_mmp_block)))
      goto failed_mount3a; /*
                            * The first inode we look at is the journal inode.
                            * Don't try root first: it may be modified in the
                            * journal!
                            */
  if (!test_opt(debug, NOLOAD) && ext4_has_feature_journal(debug)) {
    if (ext4_load_journal(debug, rq_iov, opaque))
      goto failed_mount3a;
  } else if (test_opt(debug, NOLOAD) && !(debug->s_flags & MS_RDONLY) &&
             ext4_has_feature_journal_needs_recovery(debug)) {
    ext4_msg(debug, KERN_ERR,
             "required journal recovery "
             "suppressed and not mounted read-only");
    goto failed_mount_wq;
  } else { /* Nojournal mode, all journal mount options are illegal */
    if (test_opt2(debug, EXPLICIT_JOURNAL_CHECKSUM)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "journal_checksum, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (test_opt(debug, JOURNAL_ASYNC_COMMIT)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "journal_async_commit, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (next->s_commit_interval != JBD2_DEFAULT_MAX_COMMIT_AGE * HZ) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "commit=%lu, fs mounted w/o journal",
               next->s_commit_interval / HZ);
      goto failed_mount_wq;
    }
    if (EXT4_MOUNT_DATA_FLAGS & (next->s_mount_opt ^ next->s_def_mount_opt)) {
      ext4_msg(debug, KERN_ERR,
               "can't mount with "
               "data=, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    next->s_def_mount_opt &= EXT4_MOUNT_JOURNAL_CHECKSUM;
    clear_opt(debug, JOURNAL_CHECKSUM);
    clear_opt(debug, DATA_FLAGS);
    next->s_journal = NULL;
    link_shdr = 0;
    goto no_journal;
  }
  if (ext4_has_feature_64bit(debug) &&
      !jbd2_journal_set_features(EXT4_SB(debug)->s_journal, 0, 0,
                                 JBD2_FEATURE_INCOMPAT_64BIT)) {
    ext4_msg(debug, KERN_ERR, "Failed to set 64-bit journal feature");
    goto failed_mount_wq;
  }
  if (!set_journal_csum_feature_set(debug)) {
    ext4_msg(debug, KERN_ERR,
             "Failed to set journal checksum "
             "feature set");
    goto failed_mount_wq;
  } /* We have now updated the journal if required, so we can
     * validate the data journaling mode. */
  switch (test_opt(debug, DATA_FLAGS)) {
  case 0: /* No mode set, assume a default based on the journal
           * capabilities: ORDERED_DATA if the journal can
           * cope, else JOURNAL_DATA
           */
    if (jbd2_journal_check_available_features(next->s_journal, 0, 0,
                                              JBD2_FEATURE_INCOMPAT_REVOKE))
      set_opt(debug, ORDERED_DATA);
    else
      set_opt(debug, JOURNAL_DATA);
    break;
  case EXT4_MOUNT_ORDERED_DATA:
  case EXT4_MOUNT_WRITEBACK_DATA:
    if (!jbd2_journal_check_available_features(next->s_journal, 0, 0,
                                               JBD2_FEATURE_INCOMPAT_REVOKE)) {
      ext4_msg(debug, KERN_ERR,
               "Journal does not support "
               "requested data journaling mode");
      goto failed_mount_wq;
    }
  default:
    break;
  }
  set_task_ioprio(next->s_journal->j_task, rpy);
  next->s_journal->j_commit_callback = file_size;
no_journal:
  next->s_mb_cache = ext4_xattr_create_cache();
  if (!next->s_mb_cache) {
    ext4_msg(debug, KERN_ERR, "Failed to create an mb_cache");
    goto failed_mount_wq;
  }
  if ((DUMMY_ENCRYPTION_ENABLED(next) || ext4_has_feature_encrypt(debug)) &&
      (std != PAGE_SIZE)) {
    ext4_msg(debug, KERN_ERR, "Unsupported blocksize for fs encryption");
    goto failed_mount_wq;
  }
  if (DUMMY_ENCRYPTION_ENABLED(next) && !(debug->s_flags & MS_RDONLY) &&
      !ext4_has_feature_encrypt(debug)) {
    ext4_set_feature_encrypt(debug);
    ext4_commit_super(debug, 1);
  } /*
     * Get the # of file system overhead blocks from the
     * superblock if present.
     */
  if (rq_iov->s_overhead_clusters)
    next->s_overhead = le32_to_cpu(rq_iov->s_overhead_clusters);
  else {
    j = ext4_calculate_overhead(debug);
    if (j)
      goto failed_mount_wq;
  } /*
     * The maximum number of concurrent works can be high and
     * concurrency isn't really necessary.  Limit it to 1.
     */
  EXT4_SB(debug)->rsv_conversion_wq =
      alloc_workqueue("ext4-rsv-conversion", WQ_MEM_RECLAIM | WQ_UNBOUND, 1);
  if (!EXT4_SB(debug)->rsv_conversion_wq) {
    printk(KERN_ERR "EXT4-fs: failed to create workqueue\n");
    num = -ENOMEM;
    goto failed_mount4;
  } /*
     * The jbd2_journal_load will have done any necessary log recovery,
     * so we can safely mount the rest of the filesystem now.
     */
  noff = ext4_iget(debug, EXT4_ROOT_INO);
  if (IS_ERR(noff)) {
    ext4_msg(debug, KERN_ERR, "get root inode failed");
    num = PTR_ERR(noff);
    noff = NULL;
    goto failed_mount4;
  }
  if (!S_ISDIR(noff->i_mode) || !noff->i_blocks || !noff->i_size) {
    ext4_msg(debug, KERN_ERR, "corrupt root inode, run e2fsck");
    iput(noff);
    goto failed_mount4;
  }
  debug->s_root = d_make_root(noff);
  if (!debug->s_root) {
    ext4_msg(debug, KERN_ERR, "get root dentry failed");
    num = -ENOMEM;
    goto failed_mount4;
  }
  if (ext4_setup_super(debug, rq_iov, debug->s_flags & MS_RDONLY))
    debug->s_flags |= MS_RDONLY; /* determine the minimum size of new large
                                    inodes, if present */
  if (next->s_inode_size > EXT4_GOOD_OLD_INODE_SIZE) {
    next->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    if (ext4_has_feature_extra_isize(debug)) {
      if (next->s_want_extra_isize < le16_to_cpu(rq_iov->s_want_extra_isize))
        next->s_want_extra_isize = le16_to_cpu(rq_iov->s_want_extra_isize);
      if (next->s_want_extra_isize < le16_to_cpu(rq_iov->s_min_extra_isize))
        next->s_want_extra_isize = le16_to_cpu(rq_iov->s_min_extra_isize);
    }
  } /* Check if enough inode space is available */
  if (EXT4_GOOD_OLD_INODE_SIZE + next->s_want_extra_isize >
      next->s_inode_size) {
    next->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    ext4_msg(debug, KERN_INFO,
             "required extra inode space not"
             "available");
  }
  ext4_set_resv_clusters(debug);
  j = ext4_setup_system_zone(debug);
  if (j) {
    ext4_msg(debug, KERN_ERR,
             "failed to initialize system "
             "zone (%d)",
             j);
    goto failed_mount4a;
  }
  ext4_ext_init(debug);
  j = ext4_mb_init(debug);
  if (j) {
    ext4_msg(debug, KERN_ERR, "failed to initialize mballoc (%d)", j);
    goto failed_mount5;
  }
  xid = ext4_count_free_clusters(debug);
  ext4_free_blocks_count_set(next->s_es, EXT4_C2B(next, xid));
  j = percpu_counter_init(&next->s_freeclusters_counter, xid, GFP_KERNEL);
  if (!j) {
    unsigned long bpp = ext4_count_free_inodes(debug);
    next->s_es->s_free_inodes_count = cpu_to_le32(bpp);
    j = percpu_counter_init(&next->s_freeinodes_counter, bpp, GFP_KERNEL);
  }
  if (!j)
    j = percpu_counter_init(&next->s_dirs_counter, ext4_count_dirs(debug),
                            GFP_KERNEL);
  if (!j)
    j = percpu_counter_init(&next->s_dirtyclusters_counter, 0, GFP_KERNEL);
  if (!j)
    j = percpu_init_rwsem(&next->s_journal_flag_rwsem);
  if (j) {
    ext4_msg(debug, KERN_ERR, "insufficient memory");
    goto failed_mount6;
  }
  if (ext4_has_feature_flex_bg(debug))
    if (!ext4_fill_flex_info(debug)) {
      ext4_msg(debug, KERN_ERR,
               "unable to initialize "
               "flex_bg meta info!");
      goto failed_mount6;
    }
  j = ext4_register_li_request(debug, l_tcp);
  if (j)
    goto failed_mount6;
  j = ext4_register_sysfs(debug);
  if (j)
    goto failed_mount7;
#ifdef CONFIG_QUOTA /* Enable quota usage during mount. */
      if (ext4_has_feature_quota(debug) && !(debug->s_flags & MS_RDONLY)) {
    j = ext4_enable_quotas(debug);
    if (j)
      goto failed_mount8;
  }
#endif /* CONFIG_QUOTA */ EXT4_SB(debug)->s_mount_state |= EXT4_ORPHAN_FS;
  ext4_orphan_cleanup(debug, rq_iov);
  EXT4_SB(debug)->s_mount_state &= ~EXT4_ORPHAN_FS;
  if (link_shdr) {
    ext4_msg(debug, KERN_INFO, "recovery complete");
    ext4_mark_recovery_complete(debug, rq_iov);
  }
  if (EXT4_SB(debug)->s_journal) {
    if (test_opt(debug, DATA_FLAGS) == EXT4_MOUNT_JOURNAL_DATA)
      rbin = " journalled data mode";
    else if (test_opt(debug, DATA_FLAGS) == EXT4_MOUNT_ORDERED_DATA)
      rbin = " ordered data mode";
    else
      rbin = " writeback data mode";
  } else
    rbin = "out journal";
  if (test_opt(debug, DISCARD)) {
    struct request_queue *page = bdev_get_queue(debug->s_bdev);
    if (!blk_queue_discard(page))
      ext4_msg(debug, KERN_WARNING,
               "mounting with \"discard\" option, but "
               "the device does not support discard");
  }
  if (___ratelimit(&ext4_mount_msg_ratelimit, "EXT4-fs mount"))
    ext4_msg(debug, KERN_INFO,
             "mounted filesystem with%s. "
             "Opts: %.*s%s%s",
             rbin, (int)sizeof(next->s_es->old_bit_depth),
             next->s_es->old_bit_depth, *next->s_es->old_bit_depth ? "; " : "",
             x0);
  if (rq_iov->s_error_count)
    mod_timer(&next->s_err_report, jiffies + 300 * HZ);
        /* 5 minutes */ /* Enable message ratelimiting. Default is 10 messages
                           per 5 secs. */
  ratelimit_state_init(&next->s_err_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&next->s_warning_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&next->s_msg_ratelimit_state, 5 * HZ, 10);
  kfree(x0);
#ifdef CONFIG_EXT4_FS_ENCRYPTION memcpy(
      next->key_prefix, EXT4_KEY_DESC_PREFIX, EXT4_KEY_DESC_PREFIX_SIZE);
  next->key_prefix_size = EXT4_KEY_DESC_PREFIX_SIZE;
#endif return 0;
cantfind_ext4:
  if (!in)
    ext4_msg(debug, KERN_ERR, "VFS: Can't find ext4 filesystem");
  goto failed_mount;
#ifdef CONFIG_QUOTA failed_mount8 : ext4_unregister_sysfs(debug);
#endif failed_mount7 : ext4_unregister_li_request(debug);
failed_mount6:
  ext4_mb_release(debug);
  if (next->s_flex_groups)
    kvfree(next->s_flex_groups);
  percpu_counter_destroy(&next->s_freeclusters_counter);
  percpu_counter_destroy(&next->s_freeinodes_counter);
  percpu_counter_destroy(&next->s_dirs_counter);
  percpu_counter_destroy(&next->s_dirtyclusters_counter);
failed_mount5:
  ext4_ext_release(debug);
  ext4_release_system_zone(debug);
failed_mount4a:
  dput(debug->s_root);
  debug->s_root = NULL;
failed_mount4:
  ext4_msg(debug, KERN_ERR, "mount failed");
  if (EXT4_SB(debug)->rsv_conversion_wq)
    destroy_workqueue(EXT4_SB(debug)->rsv_conversion_wq);
failed_mount_wq:
  if (next->s_mb_cache) {
    ext4_xattr_destroy_cache(next->s_mb_cache);
    next->s_mb_cache = NULL;
  }
  if (next->s_journal) {
    jbd2_journal_destroy(next->s_journal);
    next->s_journal = NULL;
  }
failed_mount3a:
  ext4_es_unregister_shrinker(next);
failed_mount3:
  del_timer_sync(&next->s_err_report);
  if (next->s_mmp_tsk)
    kthread_stop(next->s_mmp_tsk);
failed_mount2:
  for (to = 0; to < gb; to++)
    brelse(next->s_group_desc[to]);
  kvfree(next->s_group_desc);
failed_mount:
  if (next->s_chksum_driver)
    crypto_free_shash(next->s_chksum_driver);
#ifdef CONFIG_QUOTA for (to = 0; to < EXT4_MAXQUOTAS; to++)
      kfree(next->s_qf_names[to]);
#endif ext4_blkdev_remove(next);
  brelse(vda_name);
out_fail:
  debug->s_fs_info = NULL;
  kfree(next->s_blockgroup_lock);
out_free_base:
  kfree(next);
  kfree(x0);
  return j ? j : num;
}