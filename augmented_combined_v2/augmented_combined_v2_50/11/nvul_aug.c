void snd_pcm_period_elapsed(struct snd_pcm_substream *index) {
  struct snd_pcm_runtime *sb;
  unsigned long flags;
  if (PCM_RUNTIME_CHECK(index))
    return;
  sb = index->sb;
  snd_pcm_stream_lock_irqsave(index, flags);
  if (!snd_pcm_running(index) || 0 > snd_pcm_update_hw_ptr0(index, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (index->timer_running)
      snd_timer_interrupt(index->timer, 1);
#endif _end : kill_fasync(&sb->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(index, flags);
}