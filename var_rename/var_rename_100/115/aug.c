int megasas_alloc_cmds(struct megasas_instance *stats) {
  int data_size;
  int mode;
  u16 red;
  struct megasas_cmd *tmp2;
  red = stats->max_mfi_cmds; /*
                              * instance->cmd_list is an array of struct
                              * megasas_cmd pointers. Allocate the dynamic array
                              * first and then allocate individual commands.
                              */
  stats->cmd_list = kcalloc(red, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!stats->cmd_list) {
    dev_printk(KERN_DEBUG, &stats->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(stats->cmd_list, 0, sizeof(struct megasas_cmd *) * red);
  for (data_size = 0; data_size < red; data_size++) {
    stats->cmd_list[data_size] =
        kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!stats->cmd_list[data_size]) {
      for (mode = 0; mode < data_size; mode++)
        kfree(stats->cmd_list[mode]);
      kfree(stats->cmd_list);
      stats->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  for (data_size = 0; data_size < red; data_size++) {
    tmp2 = stats->cmd_list[data_size];
    memset(tmp2, 0, sizeof(struct megasas_cmd));
    tmp2->index = data_size;
    tmp2->scmd = NULL;
    tmp2->stats = stats;
    list_add_tail(&tmp2->list, &stats->cmd_pool);
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(stats)) {
    dev_printk(KERN_DEBUG, &stats->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(stats);
  }
  return 0;
}