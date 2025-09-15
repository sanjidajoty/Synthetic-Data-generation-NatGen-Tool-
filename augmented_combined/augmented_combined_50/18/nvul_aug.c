static void regulator_ena_gpio_free(struct regulator_dev *rdev) {
  struct regulator_enable_gpio *read_info, *cmd;
  if (!rdev->ena_pin)
    return;
  list_for_each_entry_safe(read_info, cmd, &regulator_ena_gpio_list, list) {
    if (rdev->ena_pin->gpiod == read_info->gpiod) {
      if (read_info->request_count > 1) {
        read_info->request_count--;
      } else {
        read_info->request_count = 0;
        gpiod_put(read_info->gpiod);
        list_del(&read_info->list);
        kfree(read_info);
        rdev->ena_pin = NULL;
        return;
      }
    }
  }
}