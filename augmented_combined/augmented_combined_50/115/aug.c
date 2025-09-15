int megasas_alloc_cmds(struct megasas_instance *p_image) {
  int i;
  int sym;
  u16 quantum_type;
  struct megasas_cmd *cmd;
  quantum_type =
      p_image->max_mfi_cmds; /*
                              * instance->cmd_list is an array of struct
                              * megasas_cmd pointers. Allocate the dynamic array
                              * first and then allocate individual commands.
                              */
  p_image->cmd_list =
      kcalloc(quantum_type, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!p_image->cmd_list) {
    dev_printk(KERN_DEBUG, &p_image->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(p_image->cmd_list, 0, sizeof(struct megasas_cmd *) * quantum_type);
  i = 0;
  while (quantum_type > i) {
    p_image->cmd_list[i] = kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!p_image->cmd_list[i]) {
      for (sym = 0; sym < i; sym++)
        kfree(p_image->cmd_list[sym]);
      kfree(p_image->cmd_list);
      p_image->cmd_list = NULL;
      return -ENOMEM;
    }
    i++;
  }
  i = 0;
  while (quantum_type > i) {
    cmd = p_image->cmd_list[i];
    memset(cmd, 0, sizeof(struct megasas_cmd));
    cmd->index = i;
    cmd->scmd = NULL;
    cmd->p_image = p_image;
    list_add_tail(&cmd->list, &p_image->cmd_pool);
    i++;
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(p_image)) {
    dev_printk(KERN_DEBUG, &p_image->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(p_image);
  }
  return 0;
}