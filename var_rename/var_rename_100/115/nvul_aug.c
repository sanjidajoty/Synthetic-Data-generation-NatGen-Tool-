int megasas_alloc_cmds(struct megasas_instance *buf_len) {
  int user;
  int in;
  u16 vstart;
  struct megasas_cmd *name;
  vstart =
      buf_len->max_mfi_cmds; /*
                              * instance->cmd_list is an array of struct
                              * megasas_cmd pointers. Allocate the dynamic array
                              * first and then allocate individual commands.
                              */
  buf_len->cmd_list = kcalloc(vstart, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!buf_len->cmd_list) {
    dev_printk(KERN_DEBUG, &buf_len->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(buf_len->cmd_list, 0, sizeof(struct megasas_cmd *) * vstart);
  for (user = 0; user < vstart; user++) {
    buf_len->cmd_list[user] = kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!buf_len->cmd_list[user]) {
      for (in = 0; in < user; in++)
        kfree(buf_len->cmd_list[in]);
      kfree(buf_len->cmd_list);
      buf_len->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  for (user = 0; user < vstart; user++) {
    name = buf_len->cmd_list[user];
    memset(name, 0, sizeof(struct megasas_cmd));
    name->index = user;
    name->scmd = NULL;
    name->buf_len = buf_len;
    list_add_tail(&name->list, &buf_len->cmd_pool);
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(buf_len)) {
    dev_printk(KERN_DEBUG, &buf_len->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(buf_len);
    return -ENOMEM;
  }
  return 0;
}