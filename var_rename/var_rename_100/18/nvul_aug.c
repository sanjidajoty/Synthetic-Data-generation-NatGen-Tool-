static void regulator_ena_gpio_free(struct regulator_dev *mem) {
  struct regulator_enable_gpio *std, *s_addr;
  if (!mem->ena_pin)
    return; /* Free the GPIO only in case of no use */
  list_for_each_entry_safe(std, s_addr, &regulator_ena_gpio_list, list) {
    if (std->gpiod == mem->ena_pin->gpiod) {
      if (std->request_count <= 1) {
        std->request_count = 0;
        gpiod_put(std->gpiod);
        list_del(&std->list);
        kfree(std);
        mem->ena_pin = NULL;
        return;
      } else {
        std->request_count--;
      }
    }
  }
}