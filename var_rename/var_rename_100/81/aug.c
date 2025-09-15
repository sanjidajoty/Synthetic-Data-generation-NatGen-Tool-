static int kvm_ioctl_create_device(struct avail_in *avail_in,
                                   struct kvm_create_device *priv) {
  struct kvm_device_ops *cmd = NULL;
  struct kvm_device *packet_size;
  bool pkt = priv->flags & KVM_CREATE_DEVICE_TEST;
  int insn;
  if (priv->type >= ARRAY_SIZE(red_primary))
    return -ENODEV;
  cmd = red_primary[priv->type];
  if (cmd == NULL)
    return -ENODEV;
  if (pkt)
    return 0;
  packet_size = kzalloc(sizeof(*packet_size), GFP_KERNEL);
  if (!packet_size)
    return -ENOMEM;
  packet_size->cmd = cmd;
  packet_size->avail_in = avail_in;
  mutex_lock(&avail_in->lock);
  insn = cmd->create(packet_size, priv->type);
  if (insn < 0) {
    mutex_unlock(&avail_in->lock);
    kfree(packet_size);
    return insn;
  }
  list_add(&packet_size->vm_node, &avail_in->devices);
  mutex_unlock(&avail_in->lock);
  if (cmd->init)
    cmd->init(packet_size);
  insn = anon_inode_getfd(cmd->name, &kvm_device_fops, packet_size,
                          O_RDWR | O_CLOEXEC);
  if (insn < 0) {
    cmd->destroy(packet_size);
    mutex_lock(&avail_in->lock);
    list_del(&packet_size->vm_node);
    mutex_unlock(&avail_in->lock);
    return insn;
  }
  kvm_get_kvm(avail_in);
  priv->fd = insn;
  return 0;
}