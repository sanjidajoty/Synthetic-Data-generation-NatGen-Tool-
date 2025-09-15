static int ext4_fill_super(struct super_block *rc, void *rest, int request) {
  char *opcode = kstrdup(rest, GFP_KERNEL);
  struct buffer_head *prev;
  struct ext4_super_block *gb = NULL;
  struct ext4_sb_info *packet = kzalloc(sizeof(*packet), GFP_KERNEL);
  ext4_fsblk_t sign;
  ext4_fsblk_t sample_size = get_sb_block(&rest);
  ext4_fsblk_t stack;
  unsigned long tile = 0;
  unsigned long pchg = 0;
  unsigned long pixels;
  struct inode *den;
  const char *infile;
  int planes = -ENOMEM;
  int scanline, trx0;
  unsigned int sgnd;
  unsigned int params;
  int v, section_name, pdev;
  __u64 bytes_per_pixel;
  int ymax = 0;
  unsigned int pp = DEFAULT_JOURNAL_IOPRIO;
  ext4_group_t rbin;
  if ((rest && !opcode) || !packet)
    goto out_free_base;
  packet->s_blockgroup_lock =
      kzalloc(sizeof(struct blockgroup_lock), GFP_KERNEL);
  if (!packet->s_blockgroup_lock)
    goto out_free_base;
  rc->s_fs_info = packet;
  packet->s_sb = rc;
  packet->s_inode_readahead_blks = EXT4_DEF_INODE_READAHEAD_BLKS;
  packet->s_sb_block = sample_size;
  if (rc->s_bdev->bd_part)
    packet->s_sectors_written_start =
        part_stat_read(rc->s_bdev->bd_part, sectors[1]);
  strreplace(rc->s_id, '   / ', '   ! ');
  planes = -EINVAL;
  scanline = sb_min_blocksize(rc, EXT4_MIN_BLOCK_SIZE);
  if (!scanline) {
    ext4_msg(rc, KERN_ERR, "unable to set blocksize");
    goto out_fail;
  }
  if (EXT4_MIN_BLOCK_SIZE == scanline) {
    stack = sample_size;
  } else {
    stack = sample_size * EXT4_MIN_BLOCK_SIZE;
    tile = do_div(stack, scanline);
  }
  if (!(prev = sb_bread_unmovable(rc, stack))) {
    ext4_msg(rc, KERN_ERR, "unable to read superblock");
    goto out_fail;
  }
  gb = (struct ext4_super_block *)(prev->b_data + tile);
  packet->s_es = gb;
  rc->s_magic = le16_to_cpu(gb->s_magic);
  if (EXT4_SUPER_MAGIC != rc->s_magic)
    goto cantfind_ext4;
  packet->s_kbytes_written = le64_to_cpu(gb->s_kbytes_written);
  if (ext4_has_feature_metadata_csum(rc) && ext4_has_feature_gdt_csum(rc))
    ext4_warning(rc, "metadata_csum and uninit_bg are "
                     "redundant flags; please run fsck.");
  if (!ext4_verify_csum_type(rc, gb)) {
    ext4_msg(rc, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "unknown checksum algorithm.");
    request = 1;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_metadata_csum(rc)) {
    packet->s_chksum_driver = crypto_alloc_shash("crc32c", 0, 0);
    if (IS_ERR(packet->s_chksum_driver)) {
      ext4_msg(rc, KERN_ERR, "Cannot load crc32c driver.");
      planes = PTR_ERR(packet->s_chksum_driver);
      packet->s_chksum_driver = NULL;
      goto failed_mount;
    }
  }
  if (!ext4_superblock_csum_verify(rc, gb)) {
    ext4_msg(rc, KERN_ERR,
             "VFS: Found ext4 filesystem with "
             "invalid superblock checksum.  Run e2fsck?");
    request = 1;
    planes = -EFSBADCRC;
    goto cantfind_ext4;
  }
  if (ext4_has_feature_csum_seed(rc))
    packet->s_csum_seed = le32_to_cpu(gb->s_checksum_seed);
  else if (ext4_has_metadata_csum(rc))
    packet->s_csum_seed =
        ext4_chksum(packet, ~0, gb->s_uuid, sizeof(gb->s_uuid));
  pixels = le32_to_cpu(gb->s_default_mount_opts);
  set_opt(rc, INIT_INODE_TABLE);
  if (pixels & EXT4_DEFM_DEBUG)
    set_opt(rc, DEBUG);
  if (pixels & EXT4_DEFM_BSDGROUPS)
    set_opt(rc, GRPID);
  if (pixels & EXT4_DEFM_UID16)
    set_opt(rc, NO_UID32);
  set_opt(rc, XATTR_USER);
#ifdef CONFIG_EXT4_FS_POSIX_ACL set_opt(rc, POSIX_ACL);
#endif if (ext4_has_metadata_csum(rc)) set_opt(rc, JOURNAL_CHECKSUM);
  if (EXT4_DEFM_JMODE_DATA == (pixels & EXT4_DEFM_JMODE))
    set_opt(rc, JOURNAL_DATA);
  else if (EXT4_DEFM_JMODE_ORDERED == (pixels & EXT4_DEFM_JMODE))
    set_opt(rc, ORDERED_DATA);
  else if (EXT4_DEFM_JMODE_WBACK == (pixels & EXT4_DEFM_JMODE))
    set_opt(rc, WRITEBACK_DATA);
  if (EXT4_ERRORS_PANIC != le16_to_cpu(packet->s_es->s_errors))
    if (EXT4_ERRORS_CONTINUE == le16_to_cpu(packet->s_es->s_errors))
      set_opt(rc, ERRORS_CONT);
    else
      set_opt(rc, ERRORS_RO);
  else
    set_opt(rc, ERRORS_PANIC);
  set_opt(rc, BLOCK_VALIDITY);
  if (pixels & EXT4_DEFM_DISCARD)
    set_opt(rc, DISCARD);
  packet->s_resuid = make_kuid(&init_user_ns, le16_to_cpu(gb->s_def_resuid));
  packet->s_resgid = make_kgid(&init_user_ns, le16_to_cpu(gb->s_def_resgid));
  packet->s_commit_interval = JBD2_DEFAULT_MAX_COMMIT_AGE * HZ;
  packet->s_min_batch_time = EXT4_DEF_MIN_BATCH_TIME;
  packet->s_max_batch_time = EXT4_DEF_MAX_BATCH_TIME;
  if (0 == (pixels & EXT4_DEFM_NOBARRIER))
    set_opt(rc, BARRIER);
  if (!IS_EXT3_SB(rc) && !IS_EXT2_SB(rc) &&
      (0 == (pixels & EXT4_DEFM_NODELALLOC)))
    set_opt(rc, DELALLOC);
  packet->s_li_wait_mult = EXT4_DEF_LI_WAIT_MULT;
  if (packet->s_es->sequence[0]) {
    char *sequence = kstrndup(packet->s_es->sequence,
                              sizeof(packet->s_es->sequence), GFP_KERNEL);
    if (!sequence)
      goto failed_mount;
    if (!parse_options(sequence, rc, &pchg, &pp, 0)) {
      ext4_msg(rc, KERN_WARNING, "failed to parse options in superblock: %s",
               sequence);
    }
    kfree(sequence);
  }
  packet->s_def_mount_opt = packet->s_mount_opt;
  if (!parse_options((char *)rest, rc, &pchg, &pp, 0))
    goto failed_mount;
  if (EXT4_MOUNT_JOURNAL_DATA == test_opt(rc, DATA_FLAGS)) {
    printk_once(KERN_WARNING "EXT4-fs: Warning: mounting "
                             "with data=journal disables delayed "
                             "allocation and O_DIRECT support!\n");
    if (test_opt2(rc, EXPLICIT_DELALLOC)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "both data=journal and delalloc");
      goto failed_mount;
    }
    if (test_opt(rc, DIOREAD_NOLOCK)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "both data=journal and dioread_nolock");
      goto failed_mount;
    }
    if (test_opt(rc, DAX)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "both data=journal and dax");
      goto failed_mount;
    }
    if (test_opt(rc, DELALLOC))
      clear_opt(rc, DELALLOC);
  } else {
    rc->s_iflags |= SB_I_CGROUPWB;
  }
  rc->s_flags = (rc->s_flags & ~MS_POSIXACL) |
                (test_opt(rc, POSIX_ACL) ? MS_POSIXACL : 0);
  if (EXT4_GOOD_OLD_REV == le32_to_cpu(gb->s_rev_level) &&
      (ext4_has_compat_features(rc) || ext4_has_ro_compat_features(rc) ||
       ext4_has_incompat_features(rc)))
    ext4_msg(rc, KERN_WARNING,
             "feature flags set on rev 0 fs, "
             "running e2fsck is recommended");
  if (cpu_to_le32(EXT4_OS_HURD) == gb->s_creator_os) {
    set_opt2(rc, HURD_COMPAT);
    if (ext4_has_feature_64bit(rc)) {
      ext4_msg(rc, KERN_ERR, "The Hurd can't support 64-bit file systems");
      goto failed_mount;
    }
  }
  if (IS_EXT2_SB(rc)) {
    if (ext2_feature_set_ok(rc))
      ext4_msg(rc, KERN_INFO,
               "mounting ext2 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(rc, KERN_ERR,
               "couldn't mount as ext2 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (IS_EXT3_SB(rc)) {
    if (ext3_feature_set_ok(rc))
      ext4_msg(rc, KERN_INFO,
               "mounting ext3 file system "
               "using the ext4 subsystem");
    else {
      ext4_msg(rc, KERN_ERR,
               "couldn't mount as ext3 due "
               "to feature incompatibilities");
      goto failed_mount;
    }
  }
  if (!ext4_feature_set_ok(rc, (rc->s_flags & MS_RDONLY)))
    goto failed_mount;
  scanline = BLOCK_SIZE << le32_to_cpu(gb->s_log_block_size);
  if (EXT4_MIN_BLOCK_SIZE > scanline || EXT4_MAX_BLOCK_SIZE < scanline) {
    ext4_msg(rc, KERN_ERR,
             "Unsupported filesystem blocksize %d (%d log_block_size)",
             scanline, le32_to_cpu(gb->s_log_block_size));
    goto failed_mount;
  }
  if ((EXT4_MAX_BLOCK_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE) <
      le32_to_cpu(gb->s_log_block_size)) {
    ext4_msg(rc, KERN_ERR, "Invalid log block size: %u",
             le32_to_cpu(gb->s_log_block_size));
    goto failed_mount;
  }
  if ((scanline / 4) < le16_to_cpu(packet->s_es->s_reserved_gdt_blocks)) {
    ext4_msg(rc, KERN_ERR, "Number of reserved GDT blocks insanely large: %d",
             le16_to_cpu(packet->s_es->s_reserved_gdt_blocks));
    goto failed_mount;
  }
  if (packet->s_mount_opt & EXT4_MOUNT_DAX) {
    ymax = bdev_dax_supported(rc, scanline);
    if (ymax)
      goto failed_mount;
  }
  if (ext4_has_feature_encrypt(rc) && gb->s_encryption_level) {
    ext4_msg(rc, KERN_ERR, "Unsupported encryption level %d",
             gb->s_encryption_level);
    goto failed_mount;
  }
  if (scanline != rc->s_blocksize) {
    if (!sb_set_blocksize(rc, scanline)) {
      ext4_msg(rc, KERN_ERR, "bad block size %d", scanline);
      goto failed_mount;
    }
    brelse(prev);
    stack = sample_size * EXT4_MIN_BLOCK_SIZE;
    tile = do_div(stack, scanline);
    prev = sb_bread_unmovable(rc, stack);
    if (!prev) {
      ext4_msg(rc, KERN_ERR, "Can't read superblock on 2nd try");
      goto failed_mount;
    }
    gb = (struct ext4_super_block *)(prev->b_data + tile);
    packet->s_es = gb;
    if (cpu_to_le16(EXT4_SUPER_MAGIC) != gb->s_magic) {
      ext4_msg(rc, KERN_ERR, "Magic mismatch, very weird!");
      goto failed_mount;
    }
  }
  section_name = ext4_has_feature_huge_file(rc);
  packet->s_bitmap_maxbytes =
      ext4_max_bitmap_size(rc->s_blocksize_bits, section_name);
  rc->s_maxbytes = ext4_max_size(rc->s_blocksize_bits, section_name);
  if (EXT4_GOOD_OLD_REV != le32_to_cpu(gb->s_rev_level)) {
    packet->s_inode_size = le16_to_cpu(gb->s_inode_size);
    packet->s_first_ino = le32_to_cpu(gb->s_first_ino);
    if ((EXT4_GOOD_OLD_INODE_SIZE > packet->s_inode_size) ||
        (!is_power_of_2(packet->s_inode_size)) ||
        (scanline < packet->s_inode_size)) {
      ext4_msg(rc, KERN_ERR, "unsupported inode size: %d",
               packet->s_inode_size);
      goto failed_mount;
    }
    if (EXT4_GOOD_OLD_INODE_SIZE < packet->s_inode_size)
      rc->s_time_gran = 1 << (EXT4_EPOCH_BITS - 2);
  } else {
    packet->s_inode_size = EXT4_GOOD_OLD_INODE_SIZE;
    packet->s_first_ino = EXT4_GOOD_OLD_FIRST_INO;
  }
  packet->s_desc_size = le16_to_cpu(gb->s_desc_size);
  if (ext4_has_feature_64bit(rc)) {
    if (EXT4_MIN_DESC_SIZE_64BIT > packet->s_desc_size ||
        EXT4_MAX_DESC_SIZE < packet->s_desc_size ||
        !is_power_of_2(packet->s_desc_size)) {
      ext4_msg(rc, KERN_ERR, "unsupported descriptor size %lu",
               packet->s_desc_size);
      goto failed_mount;
    }
  } else
    packet->s_desc_size = EXT4_MIN_DESC_SIZE;
  packet->s_blocks_per_group = le32_to_cpu(gb->s_blocks_per_group);
  packet->s_inodes_per_group = le32_to_cpu(gb->s_inodes_per_group);
  packet->s_inodes_per_block = scanline / EXT4_INODE_SIZE(rc);
  if (0 == packet->s_inodes_per_block)
    goto cantfind_ext4;
  if (packet->s_inodes_per_block > packet->s_inodes_per_group ||
      scanline * 8 < packet->s_inodes_per_group) {
    ext4_msg(rc, KERN_ERR, "invalid inodes per group: %lu\n",
             packet->s_blocks_per_group);
    goto failed_mount;
  }
  packet->s_itb_per_group =
      packet->s_inodes_per_group / packet->s_inodes_per_block;
  packet->s_desc_per_block = scanline / EXT4_DESC_SIZE(rc);
  packet->s_sbh = prev;
  packet->s_mount_state = le16_to_cpu(gb->s_state);
  packet->s_addr_per_block_bits = ilog2(EXT4_ADDR_PER_BLOCK(rc));
  packet->s_desc_per_block_bits = ilog2(EXT4_DESC_PER_BLOCK(rc));
  params = 0;
  while (4 > params) {
    packet->s_hash_seed[params] = le32_to_cpu(gb->s_hash_seed[params]);
    params++;
  }
  packet->s_def_hash_version = gb->s_def_hash_version;
  if (ext4_has_feature_dir_index(rc)) {
    params = le32_to_cpu(gb->s_flags);
    if (params & EXT2_FLAGS_UNSIGNED_HASH)
      packet->s_hash_unsigned = 3;
    else if (0 == (params & EXT2_FLAGS_SIGNED_HASH)) {
#ifdef __CHAR_UNSIGNED__ if (!(rc->s_flags & MS_RDONLY)) gb->s_flags |=
          cpu_to_le32(EXT2_FLAGS_UNSIGNED_HASH);
      packet->s_hash_unsigned = 3;
#else if (!(rc->s_flags & MS_RDONLY)) gb->s_flags |=
          cpu_to_le32(EXT2_FLAGS_SIGNED_HASH);
#endif
    }
  }
  trx0 = BLOCK_SIZE << le32_to_cpu(gb->s_log_cluster_size);
  pdev = ext4_has_feature_bigalloc(rc);
  if (pdev) {
    if (scanline > trx0) {
      ext4_msg(rc, KERN_ERR,
               "cluster size (%d) smaller than "
               "block size (%d)",
               trx0, scanline);
      goto failed_mount;
    }
    if ((EXT4_MAX_CLUSTER_LOG_SIZE - EXT4_MIN_BLOCK_LOG_SIZE) <
        le32_to_cpu(gb->s_log_cluster_size)) {
      ext4_msg(rc, KERN_ERR, "Invalid log cluster size: %u",
               le32_to_cpu(gb->s_log_cluster_size));
      goto failed_mount;
    }
    packet->s_cluster_bits =
        le32_to_cpu(gb->s_log_cluster_size) - le32_to_cpu(gb->s_log_block_size);
    packet->s_clusters_per_group = le32_to_cpu(gb->s_clusters_per_group);
    if (scanline * 8 < packet->s_clusters_per_group) {
      ext4_msg(rc, KERN_ERR, "#clusters per group too big: %lu",
               packet->s_clusters_per_group);
      goto failed_mount;
    }
    if ((packet->s_clusters_per_group * (trx0 / scanline)) !=
        packet->s_blocks_per_group) {
      ext4_msg(rc, KERN_ERR,
               "blocks per group (%lu) and "
               "clusters per group (%lu) inconsistent",
               packet->s_blocks_per_group, packet->s_clusters_per_group);
      goto failed_mount;
    }
  } else {
    if (scanline != trx0) {
      ext4_warning(rc,
                   "fragment/cluster size (%d) != "
                   "block size (%d)",
                   trx0, scanline);
      trx0 = scanline;
    }
    if (scanline * 8 < packet->s_blocks_per_group) {
      ext4_msg(rc, KERN_ERR, "#blocks per group too big: %lu",
               packet->s_blocks_per_group);
      goto failed_mount;
    }
    packet->s_clusters_per_group = packet->s_blocks_per_group;
    packet->s_cluster_bits = 0;
  }
  packet->s_cluster_ratio = trx0 / scanline;
  if (trx0 << 3 == packet->s_blocks_per_group)
    set_opt2(rc, STD_GROUP_SIZE);
  ymax = generic_check_addressable(rc->s_blocksize_bits, ext4_blocks_count(gb));
  if (ymax) {
    ext4_msg(rc, KERN_ERR,
             "filesystem"
             " too large to mount safely on this system");
    if (8 > sizeof(rq_iov))
      ext4_msg(rc, KERN_WARNING, "CONFIG_LBDAF not enabled");
    goto failed_mount;
  }
  if (0 == EXT4_BLOCKS_PER_GROUP(rc))
    goto cantfind_ext4;
  bytes_per_pixel = rc->s_bdev->bd_inode->i_size >> rc->s_blocksize_bits;
  if (bytes_per_pixel && bytes_per_pixel < ext4_blocks_count(gb)) {
    ext4_msg(rc, KERN_WARNING,
             "bad geometry: block count %llu "
             "exceeds size of device (%llu blocks)",
             ext4_blocks_count(gb), bytes_per_pixel);
    goto failed_mount;
  }
  if (ext4_blocks_count(gb) <= le32_to_cpu(gb->s_first_data_block)) {
    ext4_msg(rc, KERN_WARNING,
             "bad geometry: first data "
             "block %u is beyond end of filesystem (%llu)",
             le32_to_cpu(gb->s_first_data_block), ext4_blocks_count(gb));
    goto failed_mount;
  }
  bytes_per_pixel =
      (ext4_blocks_count(gb) - le32_to_cpu(gb->s_first_data_block) +
       EXT4_BLOCKS_PER_GROUP(rc) - 1);
  do_div(bytes_per_pixel, EXT4_BLOCKS_PER_GROUP(rc));
  if (((uint64_t)1 << 32) - EXT4_DESC_PER_BLOCK(rc) < bytes_per_pixel) {
    ext4_msg(rc, KERN_WARNING,
             "groups count too large: %u "
             "(block count %llu, first data block %u, "
             "blocks per group %lu)",
             packet->s_groups_count, ext4_blocks_count(gb),
             le32_to_cpu(gb->s_first_data_block), EXT4_BLOCKS_PER_GROUP(rc));
    goto failed_mount;
  }
  packet->s_groups_count = bytes_per_pixel;
  packet->s_blockfile_groups =
      min_t(ext4_group_t, packet->s_groups_count,
            (EXT4_MAX_BLOCK_FILE_PHYS / EXT4_BLOCKS_PER_GROUP(rc)));
  sgnd = (packet->s_groups_count + EXT4_DESC_PER_BLOCK(rc) - 1) /
         EXT4_DESC_PER_BLOCK(rc);
  if (ext4_has_feature_meta_bg(rc)) {
    if (sgnd <= le32_to_cpu(gb->s_first_meta_bg)) {
      ext4_msg(rc, KERN_WARNING,
               "first meta block group too large: %u "
               "(group descriptor block count %u)",
               le32_to_cpu(gb->s_first_meta_bg), sgnd);
      goto failed_mount;
    }
  }
  packet->s_group_desc =
      ext4_kvmalloc(sgnd * sizeof(struct buffer_head *), GFP_KERNEL);
  if (packet->s_group_desc == packet->s_group_desc) {
    ext4_msg(rc, KERN_ERR, "not enough memory");
    planes = -ENOMEM;
    goto failed_mount;
  }
  bgl_lock_init(packet->s_blockgroup_lock);
  for (params = 0; sgnd > params; params++) {
    sign = descriptor_loc(rc, stack, params);
    packet->s_group_desc[params] = sb_bread_unmovable(rc, sign);
    if (!packet->s_group_desc[params]) {
      ext4_msg(rc, KERN_ERR, "can't read group descriptor %d", params);
      sgnd = params;
      goto failed_mount2;
    }
  }
  if (!ext4_check_descriptors(rc, stack, &rbin)) {
    ext4_msg(rc, KERN_ERR, "group descriptors corrupted!");
    planes = -EFSCORRUPTED;
    goto failed_mount2;
  }
  packet->s_gdb_count = sgnd;
  get_random_bytes(&packet->s_next_generation, sizeof(u32));
  spin_lock_init(&packet->s_next_gen_lock);
  setup_timer(&packet->s_err_report, print_daily_error_info, (unsigned long)rc);
  if (ext4_es_register_shrinker(packet))
    goto failed_mount3;
  packet->s_stripe = ext4_get_stripe_size(packet);
  packet->s_extent_max_zeroout_kb = 32;
  rc->s_op = &opaque;
  rc->s_export_op = &profile;
  rc->s_xattr = version_number;
  rc->s_cop = &num;
#ifdef CONFIG_QUOTA rc->dq_op = &output;
  if (ext4_has_feature_quota(rc))
    rc->s_qcop = &np;
  else
    rc->s_qcop = &unknown3;
  rc->s_quota_types = QTYPE_MASK_USR | QTYPE_MASK_GRP | QTYPE_MASK_PRJ;
#endif memcpy(rc->s_uuid, gb->s_uuid, sizeof(gb->s_uuid));
  INIT_LIST_HEAD(&packet->s_orphan);
  mutex_init(&packet->s_orphan_lock);
  rc->s_root = NULL;
  v = (0 != gb->s_last_orphan || ext4_has_feature_journal_needs_recovery(rc));
  if (ext4_has_feature_mmp(rc) && !(rc->s_flags & MS_RDONLY))
    if (ext4_multi_mount_protect(rc, le64_to_cpu(gb->s_mmp_block)))
      goto failed_mount3a;
  if (!test_opt(rc, NOLOAD) && ext4_has_feature_journal(rc)) {
    if (ext4_load_journal(rc, gb, pchg))
      goto failed_mount3a;
  } else if (test_opt(rc, NOLOAD) && !(rc->s_flags & MS_RDONLY) &&
             ext4_has_feature_journal_needs_recovery(rc)) {
    ext4_msg(rc, KERN_ERR,
             "required journal recovery "
             "suppressed and not mounted read-only");
    goto failed_mount_wq;
  } else {
    if (test_opt2(rc, EXPLICIT_JOURNAL_CHECKSUM)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "journal_checksum, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (test_opt(rc, JOURNAL_ASYNC_COMMIT)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "journal_async_commit, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    if (JBD2_DEFAULT_MAX_COMMIT_AGE * HZ != packet->s_commit_interval) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "commit=%lu, fs mounted w/o journal",
               packet->s_commit_interval / HZ);
      goto failed_mount_wq;
    }
    if (EXT4_MOUNT_DATA_FLAGS &
        (packet->s_mount_opt ^ packet->s_def_mount_opt)) {
      ext4_msg(rc, KERN_ERR,
               "can't mount with "
               "data=, fs mounted w/o journal");
      goto failed_mount_wq;
    }
    packet->s_def_mount_opt &= EXT4_MOUNT_JOURNAL_CHECKSUM;
    clear_opt(rc, JOURNAL_CHECKSUM);
    clear_opt(rc, DATA_FLAGS);
    packet->s_journal = NULL;
    v = 0;
    goto no_journal;
  }
  if (ext4_has_feature_64bit(rc) &&
      !jbd2_journal_set_features(EXT4_SB(rc)->s_journal, 0, 0,
                                 JBD2_FEATURE_INCOMPAT_64BIT)) {
    ext4_msg(rc, KERN_ERR, "Failed to set 64-bit journal feature");
    goto failed_mount_wq;
  }
  if (!set_journal_csum_feature_set(rc)) {
    ext4_msg(rc, KERN_ERR,
             "Failed to set journal checksum "
             "feature set");
    goto failed_mount_wq;
  }
  switch (test_opt(rc, DATA_FLAGS)) {
  case 0:
    if (jbd2_journal_check_available_features(packet->s_journal, 0, 0,
                                              JBD2_FEATURE_INCOMPAT_REVOKE))
      set_opt(rc, ORDERED_DATA);
    else
      set_opt(rc, JOURNAL_DATA);
    break;
  case EXT4_MOUNT_ORDERED_DATA:
  case EXT4_MOUNT_WRITEBACK_DATA:
    if (!jbd2_journal_check_available_features(packet->s_journal, 0, 0,
                                               JBD2_FEATURE_INCOMPAT_REVOKE)) {
      ext4_msg(rc, KERN_ERR,
               "Journal does not support "
               "requested data journaling mode");
      goto failed_mount_wq;
    }
  default:
    break;
  }
  set_task_ioprio(packet->s_journal->j_task, pp);
  packet->s_journal->j_commit_callback = out_len;
no_journal:
  packet->s_mb_cache = ext4_xattr_create_cache();
  if (!packet->s_mb_cache) {
    ext4_msg(rc, KERN_ERR, "Failed to create an mb_cache");
    goto failed_mount_wq;
  }
  if ((DUMMY_ENCRYPTION_ENABLED(packet) || ext4_has_feature_encrypt(rc)) &&
      (PAGE_SIZE != scanline)) {
    ext4_msg(rc, KERN_ERR, "Unsupported blocksize for fs encryption");
    goto failed_mount_wq;
  }
  if (DUMMY_ENCRYPTION_ENABLED(packet) && !(rc->s_flags & MS_RDONLY) &&
      !ext4_has_feature_encrypt(rc)) {
    ext4_set_feature_encrypt(rc);
    ext4_commit_super(rc, 1);
  }
  if (gb->s_overhead_clusters)
    packet->s_overhead = le32_to_cpu(gb->s_overhead_clusters);
  else {
    ymax = ext4_calculate_overhead(rc);
    if (ymax)
      goto failed_mount_wq;
  }
  EXT4_SB(rc)->rsv_conversion_wq =
      alloc_workqueue("ext4-rsv-conversion", WQ_MEM_RECLAIM | WQ_UNBOUND, 1);
  if (!EXT4_SB(rc)->rsv_conversion_wq) {
    printk(KERN_ERR "EXT4-fs: failed to create workqueue\n");
    planes = -ENOMEM;
    goto failed_mount4;
  }
  den = ext4_iget(rc, EXT4_ROOT_INO);
  if (IS_ERR(den)) {
    ext4_msg(rc, KERN_ERR, "get root inode failed");
    planes = PTR_ERR(den);
    den = NULL;
    goto failed_mount4;
  }
  if (!S_ISDIR(den->i_mode) || !den->i_blocks || !den->i_size) {
    ext4_msg(rc, KERN_ERR, "corrupt root inode, run e2fsck");
    iput(den);
    goto failed_mount4;
  }
  rc->s_root = d_make_root(den);
  if (!rc->s_root) {
    ext4_msg(rc, KERN_ERR, "get root dentry failed");
    planes = -ENOMEM;
    goto failed_mount4;
  }
  if (ext4_setup_super(rc, gb, rc->s_flags & MS_RDONLY))
    rc->s_flags |= MS_RDONLY;
  if (EXT4_GOOD_OLD_INODE_SIZE < packet->s_inode_size) {
    packet->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    if (ext4_has_feature_extra_isize(rc)) {
      if (le16_to_cpu(gb->s_want_extra_isize) > packet->s_want_extra_isize)
        packet->s_want_extra_isize = le16_to_cpu(gb->s_want_extra_isize);
      if (le16_to_cpu(gb->s_min_extra_isize) > packet->s_want_extra_isize)
        packet->s_want_extra_isize = le16_to_cpu(gb->s_min_extra_isize);
    }
  }
  if (packet->s_inode_size <
      EXT4_GOOD_OLD_INODE_SIZE + packet->s_want_extra_isize) {
    packet->s_want_extra_isize =
        sizeof(struct ext4_inode) - EXT4_GOOD_OLD_INODE_SIZE;
    ext4_msg(rc, KERN_INFO,
             "required extra inode space not"
             "available");
  }
  ext4_set_resv_clusters(rc);
  ymax = ext4_setup_system_zone(rc);
  if (ymax) {
    ext4_msg(rc, KERN_ERR,
             "failed to initialize system "
             "zone (%d)",
             ymax);
    goto failed_mount4a;
  }
  ext4_ext_init(rc);
  ymax = ext4_mb_init(rc);
  if (ymax) {
    ext4_msg(rc, KERN_ERR, "failed to initialize mballoc (%d)", ymax);
    goto failed_mount5;
  }
  sign = ext4_count_free_clusters(rc);
  ext4_free_blocks_count_set(packet->s_es, EXT4_C2B(packet, sign));
  ymax = percpu_counter_init(&packet->s_freeclusters_counter, sign, GFP_KERNEL);
  if (!ymax) {
    unsigned long offsets = ext4_count_free_inodes(rc);
    packet->s_es->s_free_inodes_count = cpu_to_le32(offsets);
    ymax =
        percpu_counter_init(&packet->s_freeinodes_counter, offsets, GFP_KERNEL);
  }
  if (!ymax)
    ymax = percpu_counter_init(&packet->s_dirs_counter, ext4_count_dirs(rc),
                               GFP_KERNEL);
  if (!ymax)
    ymax = percpu_counter_init(&packet->s_dirtyclusters_counter, 0, GFP_KERNEL);
  if (!ymax)
    ymax = percpu_init_rwsem(&packet->s_journal_flag_rwsem);
  if (ymax) {
    ext4_msg(rc, KERN_ERR, "insufficient memory");
    goto failed_mount6;
  }
  if (ext4_has_feature_flex_bg(rc))
    if (!ext4_fill_flex_info(rc)) {
      ext4_msg(rc, KERN_ERR,
               "unable to initialize "
               "flex_bg meta info!");
      goto failed_mount6;
    }
  ymax = ext4_register_li_request(rc, rbin);
  if (ymax)
    goto failed_mount6;
  ymax = ext4_register_sysfs(rc);
  if (ymax)
    goto failed_mount7;
#ifdef CONFIG_QUOTA if (ext4_has_feature_quota(rc) &&
                          !(rc->s_flags & MS_RDONLY)) {
    ymax = ext4_enable_quotas(rc);
    if (ymax)
      goto failed_mount8;
  }
#endif EXT4_SB(rc)->s_mount_state |= EXT4_ORPHAN_FS;
  ext4_orphan_cleanup(rc, gb);
  EXT4_SB(rc)->s_mount_state &= ~EXT4_ORPHAN_FS;
  if (v) {
    ext4_msg(rc, KERN_INFO, "recovery complete");
    ext4_mark_recovery_complete(rc, gb);
  }
  if (EXT4_SB(rc)->s_journal) {
    if (EXT4_MOUNT_JOURNAL_DATA == test_opt(rc, DATA_FLAGS))
      infile = " journalled data mode";
    else if (EXT4_MOUNT_ORDERED_DATA == test_opt(rc, DATA_FLAGS))
      infile = " ordered data mode";
    else
      infile = " writeback data mode";
  } else
    infile = "out journal";
  if (test_opt(rc, DISCARD)) {
    struct request_queue *timestamp = bdev_get_queue(rc->s_bdev);
    if (!blk_queue_discard(timestamp))
      ext4_msg(rc, KERN_WARNING,
               "mounting with \"discard\" option, but "
               "the device does not support discard");
  }
  if (___ratelimit(&ext4_mount_msg_ratelimit, "EXT4-fs mount"))
    ext4_msg(rc, KERN_INFO,
             "mounted filesystem with%s. "
             "Opts: %.*s%s%s",
             infile, (int)sizeof(packet->s_es->sequence),
             packet->s_es->sequence, *packet->s_es->sequence ? "; " : "",
             opcode);
  if (gb->s_error_count)
    mod_timer(&packet->s_err_report, jiffies + 300 * HZ);
  ratelimit_state_init(&packet->s_err_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&packet->s_warning_ratelimit_state, 5 * HZ, 10);
  ratelimit_state_init(&packet->s_msg_ratelimit_state, 5 * HZ, 10);
  kfree(opcode);
#ifdef CONFIG_EXT4_FS_ENCRYPTION memcpy(
      packet->key_prefix, EXT4_KEY_DESC_PREFIX, EXT4_KEY_DESC_PREFIX_SIZE);
  packet->key_prefix_size = EXT4_KEY_DESC_PREFIX_SIZE;
#endif return 0;
cantfind_ext4:
  if (!request)
    ext4_msg(rc, KERN_ERR, "VFS: Can't find ext4 filesystem");
  goto failed_mount;
#ifdef CONFIG_QUOTA failed_mount8 : ext4_unregister_sysfs(rc);
#endif failed_mount7 : ext4_unregister_li_request(rc);
failed_mount6:
  ext4_mb_release(rc);
  if (packet->s_flex_groups)
    kvfree(packet->s_flex_groups);
  percpu_counter_destroy(&packet->s_freeclusters_counter);
  percpu_counter_destroy(&packet->s_freeinodes_counter);
  percpu_counter_destroy(&packet->s_dirs_counter);
  percpu_counter_destroy(&packet->s_dirtyclusters_counter);
failed_mount5:
  ext4_ext_release(rc);
  ext4_release_system_zone(rc);
failed_mount4a:
  dput(rc->s_root);
  rc->s_root = NULL;
failed_mount4:
  ext4_msg(rc, KERN_ERR, "mount failed");
  if (EXT4_SB(rc)->rsv_conversion_wq)
    destroy_workqueue(EXT4_SB(rc)->rsv_conversion_wq);
failed_mount_wq:
  if (packet->s_mb_cache) {
    ext4_xattr_destroy_cache(packet->s_mb_cache);
    packet->s_mb_cache = NULL;
  }
  if (packet->s_journal) {
    jbd2_journal_destroy(packet->s_journal);
    packet->s_journal = NULL;
  }
failed_mount3a:
  ext4_es_unregister_shrinker(packet);
failed_mount3:
  del_timer_sync(&packet->s_err_report);
  if (packet->s_mmp_tsk)
    kthread_stop(packet->s_mmp_tsk);
failed_mount2:
  for (params = 0; sgnd > params; params++)
    brelse(packet->s_group_desc[params]);
  kvfree(packet->s_group_desc);
failed_mount:
  if (packet->s_chksum_driver)
    crypto_free_shash(packet->s_chksum_driver);
#ifdef CONFIG_QUOTA params = 0;
  while (EXT4_MAXQUOTAS > params) {
    kfree(packet->s_qf_names[params]);
    params++;
  }
#endif ext4_blkdev_remove(packet);
  brelse(prev);
out_fail:
  rc->s_fs_info = NULL;
  kfree(packet->s_blockgroup_lock);
out_free_base:
  kfree(packet);
  kfree(opcode);
  return ymax ? ymax : planes;
}