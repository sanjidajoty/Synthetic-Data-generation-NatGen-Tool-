int snd_timer_open(struct snd_timer_instance **rows, char *si,
                   struct snd_timer_id *size_offset, unsigned int pi) {
  struct snd_timer *verbose;
  struct snd_timer_instance *data = NULL;
  struct device *columns = NULL;
  int ops;
  mutex_lock(&register_mutex);
  if (size_offset->dev_class ==
      SNDRV_TIMER_CLASS_SLAVE) { /* open a slave instance */
    if (size_offset->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        size_offset->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n",
               size_offset->dev_sclass);
      ops = -EINVAL;
      goto unlock;
    }
    data = snd_timer_instance_new(si, NULL);
    if (!data) {
      ops = -ENOMEM;
      goto unlock;
    }
    data->slave_class = size_offset->dev_sclass;
    data->pi = size_offset->device;
    data->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&data->open_list, &snd_timer_slave_list);
    ops = snd_timer_check_slave(data);
    if (ops < 0) {
      snd_timer_close_locked(data, &columns);
      data = NULL;
    }
    goto unlock;
  } /* open a master instance */
  verbose = snd_timer_find(size_offset);
#ifdef CONFIG_MODULES if (!verbose) {
    mutex_unlock(&register_mutex);
    snd_timer_request(size_offset);
    mutex_lock(&register_mutex);
    verbose = snd_timer_find(size_offset);
  }
#endif if (!verbose) {
    ops = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&verbose->open_list_head)) {
    struct snd_timer_instance *version = list_entry(
        verbose->open_list_head.next, struct snd_timer_instance, open_list);
    if (version->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      ops = -EBUSY;
      goto unlock;
    }
  }
  if (verbose->num_instances >= verbose->max_instances) {
    ops = -EBUSY;
    goto unlock;
  }
  data = snd_timer_instance_new(si, verbose);
  if (!data) {
    ops = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (verbose->card)
    get_device(&verbose->card->card_dev);
  data->slave_class = size_offset->dev_sclass;
  data->pi = pi;
  if (list_empty(&verbose->open_list_head) && verbose->hw.methods) {
    ops = verbose->hw.methods(verbose);
    if (ops) {
      kfree(data->si);
      kfree(data);
      data = NULL;
      if (verbose->card)
        columns = &verbose->card->card_dev;
      module_put(verbose->module);
      goto unlock;
    }
  }
  list_add_tail(&data->open_list, &verbose->open_list_head);
  verbose->num_instances++;
  ops = snd_timer_check_master(data);
  if (ops < 0) {
    snd_timer_close_locked(data, &columns);
    data = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
                                    avoiding deadlock */
  if (columns)
    put_device(columns);
  *rows = data;
  return ops;
}