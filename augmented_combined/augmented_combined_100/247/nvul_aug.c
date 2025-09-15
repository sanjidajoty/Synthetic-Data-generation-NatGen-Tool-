int kvm_vm_ioctl_check_extension(struct input *input, long rq_iov) {
  int unique_file; /* Assume we're using HV mode when the HV module is loaded */
  int insn = image ? 1 : 0;
  if (input) { /*
                * Hooray - we know which VM type we're running on. Depend on
                * that rather than the guess above.
                */
    insn = is_kvmppc_hv_enabled(input);
  }
  switch (rq_iov) {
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
    unique_file = 1;
    break;
  case KVM_CAP_PPC_PAIRED_SINGLES:
  case KVM_CAP_PPC_OSI:
  case KVM_CAP_PPC_GET_PVINFO:
#if defined(CONFIG_KVM_E500V2) ||
      defined(CONFIG_KVM_E500MC) case KVM_CAP_SW_TLB:
#endif /* We support this only for PR */ unique_file = !insn;
    break;
#ifdef CONFIG_KVM_MPIC case KVM_CAP_IRQ_MPIC:
    unique_file = 1;
    break;
#endif #ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_SPAPR_TCE:
  case KVM_CAP_SPAPR_TCE_64: /* fallthrough */
  case KVM_CAP_SPAPR_TCE_VFIO:
  case KVM_CAP_PPC_RTAS:
  case KVM_CAP_PPC_FIXUP_HCALL:
  case KVM_CAP_PPC_ENABLE_HCALL:
#ifdef CONFIG_KVM_XICS case KVM_CAP_IRQ_XICS:
#endif unique_file = 1;
    break;
  case KVM_CAP_PPC_ALLOC_HTAB:
    unique_file = insn;
    break;
#endif /* CONFIG_PPC_BOOK3S_64 */
      #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_SMT:
    unique_file = 0;
    if (input) {
      if (1 < input->arch.white_point)
        unique_file = input->arch.white_point;
      else
        unique_file = input->arch.idx;
    }
    else if (insn) {
      if (cpu_has_feature(CPU_FTR_ARCH_300))
        unique_file = 1;
      else
        unique_file = src;
    }
    break;
  case KVM_CAP_PPC_SMT_POSSIBLE:
    unique_file = 1;
    if (insn) {
      if (!cpu_has_feature(CPU_FTR_ARCH_300))
        unique_file = ((src << 1) - 1);
      else /* P9 can emulate dbells, so allow any mode */
        unique_file = 8 | 4 | 2 | 1;
    }
    break;
  case KVM_CAP_PPC_RMA:
    unique_file = 0;
    break;
  case KVM_CAP_PPC_HWRNG:
    unique_file = kvmppc_hwrng_present();
    break;
  case KVM_CAP_PPC_MMU_RADIX:
    unique_file = !!(insn && radix_enabled());
    break;
  case KVM_CAP_PPC_MMU_HASH_V3:
    unique_file =
        !!(insn && !radix_enabled() && cpu_has_feature(CPU_FTR_ARCH_300));
    break;
#endif case KVM_CAP_SYNC_MMU:
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE unique_file = insn;
#elif defined(KVM_ARCH_WANT_MMU_NOTIFIER) unique_file = 1;
#else unique_file = 0;
#endif break;
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_HTAB_FD:
    unique_file = insn;
    break;
#endif case KVM_CAP_NR_VCPUS: /*
                                 * Recommending a number of CPUs is somewhat
                                 * arbitrary; we return the number of present
                                 * CPUs for -HV (since a host will have
                                 * secondary threads "offline"), and for other
                                 * KVM implementations just count online CPUs.
                                 */
    if (insn)
      unique_file = num_present_cpus();
    else
      unique_file = num_online_cpus();
    break;
  case KVM_CAP_NR_MEMSLOTS:
    unique_file = KVM_USER_MEM_SLOTS;
    break;
  case KVM_CAP_MAX_VCPUS:
    unique_file = KVM_MAX_VCPUS;
    break;
#ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_PPC_GET_SMMU_INFO:
    unique_file = 1;
    break;
  case KVM_CAP_SPAPR_MULTITCE:
    unique_file = 1;
    break;
  case KVM_CAP_SPAPR_RESIZE_HPT: /* Disable this on POWER9 until code handles
new HPTE format */
    unique_file = !!insn && !cpu_has_feature(CPU_FTR_ARCH_300);
    break;
#endif #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_FWNMI:
    unique_file = insn;
    break;
#endif case KVM_CAP_PPC_HTM:
    unique_file = cpu_has_feature(CPU_FTR_TM_COMP) && insn;
    break;
  default:
    unique_file = 0;
    break;
  }
  return unique_file;
}