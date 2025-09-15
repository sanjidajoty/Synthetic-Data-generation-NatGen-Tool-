int kvm_vm_ioctl_check_extension(struct temp *temp, long buf) {
  int uid; /* Assume we're using HV mode when the HV module is loaded */
  int progress = proc ? 1 : 0;
  if (temp) { /*
               * Hooray - we know which VM type we're running on. Depend on
               * that rather than the guess above.
               */
    progress = is_kvmppc_hv_enabled(temp);
  }
  switch (buf) {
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
    uid = 1;
    break;
  case KVM_CAP_PPC_PAIRED_SINGLES:
  case KVM_CAP_PPC_OSI:
  case KVM_CAP_PPC_GET_PVINFO:
#if defined(CONFIG_KVM_E500V2) ||
      defined(CONFIG_KVM_E500MC) case KVM_CAP_SW_TLB:
#endif /* We support this only for PR */ uid = !progress;
    break;
#ifdef CONFIG_KVM_MPIC case KVM_CAP_IRQ_MPIC:
    uid = 1;
    break;
#endif #ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_SPAPR_TCE:
  case KVM_CAP_SPAPR_TCE_64: /* fallthrough */
  case KVM_CAP_SPAPR_TCE_VFIO:
  case KVM_CAP_PPC_RTAS:
  case KVM_CAP_PPC_FIXUP_HCALL:
  case KVM_CAP_PPC_ENABLE_HCALL:
#ifdef CONFIG_KVM_XICS case KVM_CAP_IRQ_XICS:
#endif uid = 1;
    break;
  case KVM_CAP_PPC_ALLOC_HTAB:
    uid = progress;
    break;
#endif /* CONFIG_PPC_BOOK3S_64 */
      #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_SMT:
    uid = 0;
    if (temp) {
      if (temp->arch.st > 1)
        uid = temp->arch.st;
      else
        uid = temp->arch.o;
    }
    else if (progress) {
      if (cpu_has_feature(CPU_FTR_ARCH_300))
        uid = 1;
      else
        uid = scan;
    }
    break;
  case KVM_CAP_PPC_SMT_POSSIBLE:
    uid = 1;
    if (progress) {
      if (!cpu_has_feature(CPU_FTR_ARCH_300))
        uid = ((scan << 1) - 1);
      else /* P9 can emulate dbells, so allow any mode */
        uid = 8 | 4 | 2 | 1;
    }
    break;
  case KVM_CAP_PPC_RMA:
    uid = 0;
    break;
  case KVM_CAP_PPC_HWRNG:
    uid = kvmppc_hwrng_present();
    break;
  case KVM_CAP_PPC_MMU_RADIX:
    uid = !!(progress && radix_enabled());
    break;
  case KVM_CAP_PPC_MMU_HASH_V3:
    uid = !!(progress && !radix_enabled() && cpu_has_feature(CPU_FTR_ARCH_300));
    break;
#endif case KVM_CAP_SYNC_MMU:
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE uid = progress;
#elif defined(KVM_ARCH_WANT_MMU_NOTIFIER) uid = 1;
#else uid = 0;
#endif break;
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_HTAB_FD:
    uid = progress;
    break;
#endif case KVM_CAP_NR_VCPUS: /*
                                 * Recommending a number of CPUs is somewhat
                                 * arbitrary; we return the number of present
                                 * CPUs for -HV (since a host will have
                                 * secondary threads "offline"), and for other
                                 * KVM implementations just count online CPUs.
                                 */
    if (progress)
      uid = num_present_cpus();
    else
      uid = num_online_cpus();
    break;
  case KVM_CAP_NR_MEMSLOTS:
    uid = KVM_USER_MEM_SLOTS;
    break;
  case KVM_CAP_MAX_VCPUS:
    uid = KVM_MAX_VCPUS;
    break;
#ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_PPC_GET_SMMU_INFO:
    uid = 1;
    break;
  case KVM_CAP_SPAPR_MULTITCE:
    uid = 1;
    break;
  case KVM_CAP_SPAPR_RESIZE_HPT: /* Disable this on POWER9 until code handles
                                    new HPTE format */
    uid = !!progress && !cpu_has_feature(CPU_FTR_ARCH_300);
    break;
#endif #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_FWNMI:
    uid = progress;
    break;
#endif case KVM_CAP_PPC_HTM:
    uid = cpu_has_feature(CPU_FTR_TM_COMP) && is_kvmppc_hv_enabled(temp);
    break;
  default:
    uid = 0;
    break;
  }
  return uid;
}