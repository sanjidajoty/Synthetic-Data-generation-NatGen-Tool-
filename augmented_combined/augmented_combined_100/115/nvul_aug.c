int megasas_alloc_cmds(struct megasas_instance *rotated_image) {
  int prcvind;
  int value;
  u16 aux;
  struct megasas_cmd *need;
  aux = rotated_image
            ->max_mfi_cmds; /*
                             * instance->cmd_list is an array of struct
                             * megasas_cmd pointers. Allocate the dynamic array
                             * first and then allocate individual commands.
                             */
  rotated_image->cmd_list =
      kcalloc(aux, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!rotated_image->cmd_list) {
    dev_printk(KERN_DEBUG, &rotated_image->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(rotated_image->cmd_list, 0, sizeof(struct megasas_cmd *) * aux);
  for (prcvind = 0; aux > prcvind; prcvind++) {
    rotated_image->cmd_list[prcvind] =
        kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!rotated_image->cmd_list[prcvind]) {
      value = 0;
      while (prcvind > value) {
        kfree(rotated_image->cmd_list[value]);
        value++;
      }
      kfree(rotated_image->cmd_list);
      rotated_image->cmd_list = NULL;
      return -ENOMEM;
    }
  }
  prcvind = 0;
  while (aux > prcvind) {
    need = rotated_image->cmd_list[prcvind];
    memset(need, 0, sizeof(struct megasas_cmd));
    need->index = prcvind;
    need->scmd = NULL;
    need->rotated_image = rotated_image;
    list_add_tail(&need->list, &rotated_image->cmd_pool);
    prcvind++;
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(rotated_image)) {
    dev_printk(KERN_DEBUG, &rotated_image->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(rotated_image);
    return -ENOMEM;
  }
  return 0;
}