int megasas_alloc_cmds(struct megasas_instance *inode) {
  int i;
  int scan;
  u16 max_cmd;
  struct megasas_cmd *pp;
  max_cmd =
      inode->max_mfi_cmds; /*
                            * instance->cmd_list is an array of struct
                            * megasas_cmd pointers. Allocate the dynamic array
                            * first and then allocate individual commands.
                            */
  inode->cmd_list = kcalloc(max_cmd, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!inode->cmd_list) {
    dev_printk(KERN_DEBUG, &inode->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(inode->cmd_list, 0, sizeof(struct megasas_cmd *) * max_cmd);
  for (i = 0; i < max_cmd; i++) {
    inode->cmd_list[i] = kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!inode->cmd_list[i]) {
      for (scan = 0; scan < i; scan++)
        kfree(inode->cmd_list[scan]);
      kfree(inode->cmd_list);
      inode->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  for (i = 0; i < max_cmd; i++) {
    pp = inode->cmd_list[i];
    memset(pp, 0, sizeof(struct megasas_cmd));
    pp->index = i;
    pp->scmd = NULL;
    pp->inode = inode;
    list_add_tail(&pp->list, &inode->cmd_pool);
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(inode)) {
    dev_printk(KERN_DEBUG, &inode->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(inode);
  }
  return 0;
}