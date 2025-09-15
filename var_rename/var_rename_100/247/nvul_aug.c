int kvm_vm_ioctl_check_extension(struct str *str, long value) {
  int token; /* Assume we're using HV mode when the HV module is loaded */
  int ptr = user ? 1 : 0;
  if (str) { /*
              * Hooray - we know which VM type we're running on. Depend on
              * that rather than the guess above.
              */
    ptr = is_kvmppc_hv_enabled(str);
  }
  switch (value) {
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
    token = 1;
    break;
  case KVM_CAP_PPC_PAIRED_SINGLES:
  case KVM_CAP_PPC_OSI:
  case KVM_CAP_PPC_GET_PVINFO:
#if defined(CONFIG_KVM_E500V2) ||
      defined(CONFIG_KVM_E500MC) case KVM_CAP_SW_TLB:
#endif /* We support this only for PR */ token = !ptr;
    break;
#ifdef CONFIG_KVM_MPIC case KVM_CAP_IRQ_MPIC:
    token = 1;
    break;
#endif #ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_SPAPR_TCE:
  case KVM_CAP_SPAPR_TCE_64: /* fallthrough */
  case KVM_CAP_SPAPR_TCE_VFIO:
  case KVM_CAP_PPC_RTAS:
  case KVM_CAP_PPC_FIXUP_HCALL:
  case KVM_CAP_PPC_ENABLE_HCALL:
#ifdef CONFIG_KVM_XICS case KVM_CAP_IRQ_XICS:
#endif token = 1;
    break;
  case KVM_CAP_PPC_ALLOC_HTAB:
    token = ptr;
    break;
#endif /* CONFIG_PPC_BOOK3S_64 */
      #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_SMT:
    token = 0;
    if (str) {
      if (str->arch.cp > 1)
        token = str->arch.cp;
      else
        token = str->arch.filename;
    }
    else if (ptr) {
      if (cpu_has_feature(CPU_FTR_ARCH_300))
        token = 1;
      else
        token = pp;
    }
    break;
  case KVM_CAP_PPC_SMT_POSSIBLE:
    token = 1;
    if (ptr) {
      if (!cpu_has_feature(CPU_FTR_ARCH_300))
        token = ((pp << 1) - 1);
      else /* P9 can emulate dbells, so allow any mode */
        token = 8 | 4 | 2 | 1;
    }
    break;
  case KVM_CAP_PPC_RMA:
    token = 0;
    break;
  case KVM_CAP_PPC_HWRNG:
    token = kvmppc_hwrng_present();
    break;
  case KVM_CAP_PPC_MMU_RADIX:
    token = !!(ptr && radix_enabled());
    break;
  case KVM_CAP_PPC_MMU_HASH_V3:
    token = !!(ptr && !radix_enabled() && cpu_has_feature(CPU_FTR_ARCH_300));
    break;
#endif case KVM_CAP_SYNC_MMU:
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE token = ptr;
#elif defined(KVM_ARCH_WANT_MMU_NOTIFIER) token = 1;
#else token = 0;
#endif break;
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_HTAB_FD:
    token = ptr;
    break;
#endif case KVM_CAP_NR_VCPUS: /*
                                 * Recommending a number of CPUs is somewhat
                                 * arbitrary; we return the number of present
                                 * CPUs for -HV (since a host will have
                                 * secondary threads "offline"), and for other
                                 * KVM implementations just count online CPUs.
                                 */
    if (ptr)
      token = num_present_cpus();
    else
      token = num_online_cpus();
    break;
  case KVM_CAP_NR_MEMSLOTS:
    token = KVM_USER_MEM_SLOTS;
    break;
  case KVM_CAP_MAX_VCPUS:
    token = KVM_MAX_VCPUS;
    break;
#ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_PPC_GET_SMMU_INFO:
    token = 1;
    break;
  case KVM_CAP_SPAPR_MULTITCE:
    token = 1;
    break;
  case KVM_CAP_SPAPR_RESIZE_HPT: /* Disable this on POWER9 until code handles
                                    new HPTE format */
    token = !!ptr && !cpu_has_feature(CPU_FTR_ARCH_300);
    break;
#endif #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_FWNMI:
    token = ptr;
    break;
#endif case KVM_CAP_PPC_HTM:
    token = cpu_has_feature(CPU_FTR_TM_COMP) && ptr;
    break;
  default:
    token = 0;
    break;
  }
  return token;
}