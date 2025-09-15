void snd_pcm_period_elapsed(struct snd_pcm_substream *substream) {
  struct snd_pcm_runtime *vma;
  unsigned long y0;
  if (PCM_RUNTIME_CHECK(substream))
    return;
  vma = substream->vma;
  snd_pcm_stream_lock_irqsave(substream, y0);
  if (!snd_pcm_running(substream) || 0 > snd_pcm_update_hw_ptr0(substream, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (substream->timer_running)
      snd_timer_interrupt(substream->timer, 1);
#endif _end : kill_fasync(&vma->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(substream, y0);
}