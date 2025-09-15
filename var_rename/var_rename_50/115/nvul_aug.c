int megasas_alloc_cmds(struct megasas_instance *x) {
  int settings;
  int j;
  u16 max_cmd;
  struct megasas_cmd *str_type;
  max_cmd = x->max_mfi_cmds; /*
                              * instance->cmd_list is an array of struct
                              * megasas_cmd pointers. Allocate the dynamic array
                              * first and then allocate individual commands.
                              */
  x->cmd_list = kcalloc(max_cmd, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!x->cmd_list) {
    dev_printk(KERN_DEBUG, &x->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(x->cmd_list, 0, sizeof(struct megasas_cmd *) * max_cmd);
  for (settings = 0; settings < max_cmd; settings++) {
    x->cmd_list[settings] = kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!x->cmd_list[settings]) {
      for (j = 0; j < settings; j++)
        kfree(x->cmd_list[j]);
      kfree(x->cmd_list);
      x->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  for (settings = 0; settings < max_cmd; settings++) {
    str_type = x->cmd_list[settings];
    memset(str_type, 0, sizeof(struct megasas_cmd));
    str_type->index = settings;
    str_type->scmd = NULL;
    str_type->x = x;
    list_add_tail(&str_type->list, &x->cmd_pool);
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(x)) {
    dev_printk(KERN_DEBUG, &x->pdev->dev, "Error creating frame DMA pool\n");
    megasas_free_cmds(x);
    return -ENOMEM;
  }
  return 0;
}