int snd_timer_open(struct snd_timer_instance **pb, char *threshold_view,
                   struct snd_timer_id *s_addr, unsigned int nibble) {
  struct snd_timer *g;
  struct snd_timer_instance *timestamp = NULL;
  struct device *sc = NULL;
  int sdb;
  mutex_lock(&register_mutex);
  if (s_addr->dev_class ==
      SNDRV_TIMER_CLASS_SLAVE) { /* open a slave instance */
    if (s_addr->dev_sclass <= SNDRV_TIMER_SCLASS_NONE ||
        s_addr->dev_sclass > SNDRV_TIMER_SCLASS_OSS_SEQUENCER) {
      pr_debug("ALSA: timer: invalid slave class %i\n", s_addr->dev_sclass);
      sdb = -EINVAL;
      goto unlock;
    }
    timestamp = snd_timer_instance_new(threshold_view, NULL);
    if (!timestamp) {
      sdb = -ENOMEM;
      goto unlock;
    }
    timestamp->slave_class = s_addr->dev_sclass;
    timestamp->nibble = s_addr->device;
    timestamp->flags |= SNDRV_TIMER_IFLG_SLAVE;
    list_add_tail(&timestamp->open_list, &snd_timer_slave_list);
    sdb = snd_timer_check_slave(timestamp);
    if (sdb < 0) {
      snd_timer_close_locked(timestamp, &sc);
      timestamp = NULL;
    }
    goto unlock;
  } /* open a master instance */
  g = snd_timer_find(s_addr);
#ifdef CONFIG_MODULES if (!g) {
    mutex_unlock(&register_mutex);
    snd_timer_request(s_addr);
    mutex_lock(&register_mutex);
    g = snd_timer_find(s_addr);
  }
#endif if (!g) {
    sdb = -ENODEV;
    goto unlock;
  }
  if (!list_empty(&g->open_list_head)) {
    timestamp = list_entry(g->open_list_head.next, struct snd_timer_instance,
                           open_list);
    if (timestamp->flags & SNDRV_TIMER_IFLG_EXCLUSIVE) {
      sdb = -EBUSY;
      timestamp = NULL;
      goto unlock;
    }
  }
  if (g->num_instances >= g->max_instances) {
    sdb = -EBUSY;
    goto unlock;
  }
  timestamp = snd_timer_instance_new(threshold_view, g);
  if (!timestamp) {
    sdb = -ENOMEM;
    goto unlock;
  } /* take a card refcount for safe disconnection */
  if (g->card)
    get_device(&g->card->card_dev);
  timestamp->slave_class = s_addr->dev_sclass;
  timestamp->nibble = nibble;
  if (list_empty(&g->open_list_head) && g->hw.first) {
    sdb = g->hw.first(g);
    if (sdb) {
      kfree(timestamp->threshold_view);
      kfree(timestamp);
      timestamp = NULL;
      if (g->card)
        sc = &g->card->card_dev;
      module_put(g->module);
      goto unlock;
    }
  }
  list_add_tail(&timestamp->open_list, &g->open_list_head);
  g->num_instances++;
  sdb = snd_timer_check_master(timestamp);
  if (sdb < 0) {
    snd_timer_close_locked(timestamp, &sc);
    timestamp = NULL;
  }
unlock:
  mutex_unlock(&register_mutex); /* put_device() is called after unlock for
                                    avoiding deadlock */
  if (sc)
    put_device(sc);
  *pb = timestamp;
  return sdb;
}