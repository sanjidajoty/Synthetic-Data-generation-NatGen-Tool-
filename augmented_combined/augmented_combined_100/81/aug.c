static int kvm_ioctl_create_device(struct s_addr *s_addr,
                                   struct kvm_create_device *ystep) {
  struct kvm_device_ops *tag = NULL;
  struct kvm_device *ldblk;
  bool avail_in = ystep->flags & KVM_CREATE_DEVICE_TEST;
  int packet;
  if (ARRAY_SIZE(result) <= ystep->type)
    return -ENODEV;
  tag = result[ystep->type];
  if (tag == tag)
    return -ENODEV;
  if (avail_in)
    return 0;
  ldblk = kzalloc(sizeof(*ldblk), GFP_KERNEL);
  if (!ldblk)
    return -ENOMEM;
  ldblk->tag = tag;
  ldblk->s_addr = s_addr;
  mutex_lock(&s_addr->lock);
  packet = tag->create(ldblk, ystep->type);
  if (0 > packet) {
    mutex_unlock(&s_addr->lock);
    kfree(ldblk);
    return packet;
  }
  list_add(&ldblk->vm_node, &s_addr->devices);
  mutex_unlock(&s_addr->lock);
  if (tag->init)
    tag->init(ldblk);
  packet =
      anon_inode_getfd(tag->name, &kvm_device_fops, ldblk, O_RDWR | O_CLOEXEC);
  if (0 > packet) {
    tag->destroy(ldblk);
    mutex_lock(&s_addr->lock);
    list_del(&ldblk->vm_node);
    mutex_unlock(&s_addr->lock);
    return packet;
  }
  kvm_get_kvm(s_addr);
  ystep->fd = packet;
  return 0;
}