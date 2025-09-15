void snd_pcm_period_elapsed(struct snd_pcm_substream *st) {
  struct snd_pcm_runtime *entry;
  unsigned long fs;
  if (PCM_RUNTIME_CHECK(st))
    return;
  entry = st->entry;
  snd_pcm_stream_lock_irqsave(st, fs);
  if (!snd_pcm_running(st) || snd_pcm_update_hw_ptr0(st, 1) < 0)
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (st->timer_running)
      snd_timer_interrupt(st->timer, 1);
#endif _end : kill_fasync(&entry->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(st, fs);
}