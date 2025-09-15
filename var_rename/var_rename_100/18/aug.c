static void regulator_ena_gpio_free(struct regulator_dev *vda_name) {
  struct regulator_enable_gpio *mode, *attr;
  if (!vda_name->ena_pin)
    return; /* Free the GPIO only in case of no use */
  list_for_each_entry_safe(mode, attr, &regulator_ena_gpio_list, list) {
    if (mode->gpiod == vda_name->ena_pin->gpiod) {
      if (mode->request_count <= 1) {
        mode->request_count = 0;
        gpiod_put(mode->gpiod);
        list_del(&mode->list);
        kfree(mode);
      } else {
        mode->request_count--;
      }
    }
  }
}