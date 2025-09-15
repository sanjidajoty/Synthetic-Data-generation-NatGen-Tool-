int megasas_alloc_cmds(struct megasas_instance *instance) {
  int desc;
  int j;
  u16 g;
  struct megasas_cmd *t2;
  g = instance
          ->max_mfi_cmds; /*
                           * instance->cmd_list is an array of struct
                           * megasas_cmd pointers. Allocate the dynamic array
                           * first and then allocate individual commands.
                           */
  instance->cmd_list = kcalloc(g, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!instance->cmd_list) {
    dev_printk(KERN_DEBUG, &instance->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(instance->cmd_list, 0, sizeof(struct megasas_cmd *) * g);
  for (desc = 0; g > desc; desc++) {
    instance->cmd_list[desc] = kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!instance->cmd_list[desc]) {
      j = 0;
      while (j < desc) {
        kfree(instance->cmd_list[j]);
        j++;
      }
      kfree(instance->cmd_list);
      instance->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  desc = 0;
  while (g > desc) {
    t2 = instance->cmd_list[desc];
    memset(t2, 0, sizeof(struct megasas_cmd));
    t2->index = desc;
    t2->scmd = NULL;
    t2->instance = instance;
    list_add_tail(&t2->list, &instance->cmd_pool);
    desc++;
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(instance)) {
    dev_printk(KERN_DEBUG, &instance->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(instance);
    return -ENOMEM;
  }
  return 0;
}