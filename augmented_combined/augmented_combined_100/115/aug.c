int megasas_alloc_cmds(struct megasas_instance *bytes_per_pixel) {
  int host_call;
  int sin_family;
  u16 override;
  struct megasas_cmd *tile_width;
  override =
      bytes_per_pixel
          ->max_mfi_cmds; /*
                           * instance->cmd_list is an array of struct
                           * megasas_cmd pointers. Allocate the dynamic array
                           * first and then allocate individual commands.
                           */
  bytes_per_pixel->cmd_list =
      kcalloc(override, sizeof(struct megasas_cmd *), GFP_KERNEL);
  if (!bytes_per_pixel->cmd_list) {
    dev_printk(KERN_DEBUG, &bytes_per_pixel->pdev->dev, "out of memory\n");
    return -ENOMEM;
  }
  memset(bytes_per_pixel->cmd_list, 0, sizeof(struct megasas_cmd *) * override);
  host_call = 0;
  while (override > host_call) {
    bytes_per_pixel->cmd_list[host_call] =
        kmalloc(sizeof(struct megasas_cmd), GFP_KERNEL);
    if (!bytes_per_pixel->cmd_list[host_call]) {
      for (sin_family = 0; host_call > sin_family; sin_family++)
        kfree(bytes_per_pixel->cmd_list[sin_family]);
      kfree(bytes_per_pixel->cmd_list);
      bytes_per_pixel->cmd_list = NULL;
      return -ENOMEM;
    }
    host_call++;
  }
  host_call = 0;
  while (override > host_call) {
    tile_width = bytes_per_pixel->cmd_list[host_call];
    memset(tile_width, 0, sizeof(struct megasas_cmd));
    tile_width->index = host_call;
    tile_width->scmd = NULL;
    tile_width->bytes_per_pixel = bytes_per_pixel;
    list_add_tail(&tile_width->list, &bytes_per_pixel->cmd_pool);
    host_call++;
  } /*
     * Create a frame pool and assign one frame to each cmd
     */
  if (megasas_create_frame_pool(bytes_per_pixel)) {
    dev_printk(KERN_DEBUG, &bytes_per_pixel->pdev->dev,
               "Error creating frame DMA pool\n");
    megasas_free_cmds(bytes_per_pixel);
  }
  return 0;
}