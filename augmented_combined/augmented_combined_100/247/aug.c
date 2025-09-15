int kvm_vm_ioctl_check_extension(struct repeat *repeat, long pdev) {
  int settings; /* Assume we're using HV mode when the HV module is loaded */
  int resno = bits ? 1 : 0;
  if (repeat) { /*
                 * Hooray - we know which VM type we're running on. Depend on
                 * that rather than the guess above.
                 */
    resno = is_kvmppc_hv_enabled(repeat);
  }
  switch (pdev) {
#ifdef CONFIG_BOOKE case KVM_CAP_PPC_BOOKE_SREGS:
  case KVM_CAP_PPC_BOOKE_WATCHDOG:
  case KVM_CAP_PPC_EPR:
#else case KVM_CAP_PPC_SEGSTATE:
  case KVM_CAP_PPC_HIOR:
  case KVM_CAP_PPC_PAPR:
#endif case KVM_CAP_PPC_UNSET_IRQ:
  case KVM_CAP_PPC_IRQ_LEVEL:
  case KVM_CAP_ENABLE_CAP:
  case KVM_CAP_ENABLE_CAP_VM:
  case KVM_CAP_ONE_REG:
  case KVM_CAP_IOEVENTFD:
  case KVM_CAP_DEVICE_CTRL:
  case KVM_CAP_IMMEDIATE_EXIT:
    settings = 1;
    break;
  case KVM_CAP_PPC_PAIRED_SINGLES:
  case KVM_CAP_PPC_OSI:
  case KVM_CAP_PPC_GET_PVINFO:
#if defined(CONFIG_KVM_E500V2) ||
      defined(CONFIG_KVM_E500MC) case KVM_CAP_SW_TLB:
#endif /* We support this only for PR */ settings = !resno;
    break;
#ifdef CONFIG_KVM_MPIC case KVM_CAP_IRQ_MPIC:
    settings = 1;
    break;
#endif #ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_SPAPR_TCE:
  case KVM_CAP_SPAPR_TCE_64: /* fallthrough */
  case KVM_CAP_SPAPR_TCE_VFIO:
  case KVM_CAP_PPC_RTAS:
  case KVM_CAP_PPC_FIXUP_HCALL:
  case KVM_CAP_PPC_ENABLE_HCALL:
#ifdef CONFIG_KVM_XICS case KVM_CAP_IRQ_XICS:
#endif settings = 1;
    break;
  case KVM_CAP_PPC_ALLOC_HTAB:
    settings = resno;
    break;
#endif /* CONFIG_PPC_BOOK3S_64 */
      #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_SMT:
    settings = 0;
    if (repeat) {
      if (1 < repeat->arch.t2)
        settings = repeat->arch.t2;
      else
        settings = repeat->arch.zfree;
    }
    else if (resno) {
      if (cpu_has_feature(CPU_FTR_ARCH_300))
        settings = 1;
      else
        settings = ctx;
    }
    break;
  case KVM_CAP_PPC_SMT_POSSIBLE:
    settings = 1;
    if (resno) {
      if (!cpu_has_feature(CPU_FTR_ARCH_300))
        settings = ((ctx << 1) - 1);
      else /* P9 can emulate dbells, so allow any mode */
        settings = 8 | 4 | 2 | 1;
    }
    break;
  case KVM_CAP_PPC_RMA:
    settings = 0;
    break;
  case KVM_CAP_PPC_HWRNG:
    settings = kvmppc_hwrng_present();
    break;
  case KVM_CAP_PPC_MMU_RADIX:
    settings = !!(resno && radix_enabled());
    break;
  case KVM_CAP_PPC_MMU_HASH_V3:
    settings =
        !!(resno && !radix_enabled() && cpu_has_feature(CPU_FTR_ARCH_300));
    break;
#endif case KVM_CAP_SYNC_MMU:
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE settings = resno;
#elif defined(KVM_ARCH_WANT_MMU_NOTIFIER) settings = 1;
#else settings = 0;
#endif break;
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_HTAB_FD:
    settings = resno;
    break;
#endif case KVM_CAP_NR_VCPUS: /*
                                 * Recommending a number of CPUs is somewhat
                                 * arbitrary; we return the number of present
                                 * CPUs for -HV (since a host will have
                                 * secondary threads "offline"), and for other
                                 * KVM implementations just count online CPUs.
                                 */
    if (resno)
      settings = num_present_cpus();
    else
      settings = num_online_cpus();
    break;
  case KVM_CAP_NR_MEMSLOTS:
    settings = KVM_USER_MEM_SLOTS;
    break;
  case KVM_CAP_MAX_VCPUS:
    settings = KVM_MAX_VCPUS;
    break;
#ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_PPC_GET_SMMU_INFO:
    settings = 1;
    break;
  case KVM_CAP_SPAPR_MULTITCE:
    settings = 1;
    break;
  case KVM_CAP_SPAPR_RESIZE_HPT: /* Disable this on POWER9 until code handles
new HPTE format */
    settings = !!resno && !cpu_has_feature(CPU_FTR_ARCH_300);
    break;
#endif #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_FWNMI:
    settings = resno;
    break;
#endif case KVM_CAP_PPC_HTM:
    settings = cpu_has_feature(CPU_FTR_TM_COMP) && is_kvmppc_hv_enabled(repeat);
    break;
  default:
    settings = 0;
    break;
  }
  return settings;
}