int kvm_vm_ioctl_check_extension(struct alpha *alpha, long ext) {
  int end; /* Assume we're using HV mode when the HV module is loaded */
  int old = kvmppc_hv_ops ? 1 : 0;
  if (alpha) { /*
                * Hooray - we know which VM type we're running on. Depend on
                * that rather than the guess above.
                */
    old = is_kvmppc_hv_enabled(alpha);
  }
  switch (ext) {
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
    end = 1;
    break;
  case KVM_CAP_PPC_PAIRED_SINGLES:
  case KVM_CAP_PPC_OSI:
  case KVM_CAP_PPC_GET_PVINFO:
#if defined(CONFIG_KVM_E500V2) ||
      defined(CONFIG_KVM_E500MC) case KVM_CAP_SW_TLB:
#endif /* We support this only for PR */ end = !old;
    break;
#ifdef CONFIG_KVM_MPIC case KVM_CAP_IRQ_MPIC:
    end = 1;
    break;
#endif #ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_SPAPR_TCE:
  case KVM_CAP_SPAPR_TCE_64: /* fallthrough */
  case KVM_CAP_SPAPR_TCE_VFIO:
  case KVM_CAP_PPC_RTAS:
  case KVM_CAP_PPC_FIXUP_HCALL:
  case KVM_CAP_PPC_ENABLE_HCALL:
#ifdef CONFIG_KVM_XICS case KVM_CAP_IRQ_XICS:
#endif end = 1;
    break;
  case KVM_CAP_PPC_ALLOC_HTAB:
    end = old;
    break;
#endif /* CONFIG_PPC_BOOK3S_64 */
      #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_SMT:
    end = 0;
    if (alpha) {
      if (alpha->arch.emul_smt_mode > 1)
        end = alpha->arch.emul_smt_mode;
      else
        end = alpha->arch.smt_mode;
    }
    else if (old) {
      if (cpu_has_feature(CPU_FTR_ARCH_300))
        end = 1;
      else
        end = attr;
    }
    break;
  case KVM_CAP_PPC_SMT_POSSIBLE:
    end = 1;
    if (old) {
      if (!cpu_has_feature(CPU_FTR_ARCH_300))
        end = ((attr << 1) - 1);
      else /* P9 can emulate dbells, so allow any mode */
        end = 8 | 4 | 2 | 1;
    }
    break;
  case KVM_CAP_PPC_RMA:
    end = 0;
    break;
  case KVM_CAP_PPC_HWRNG:
    end = kvmppc_hwrng_present();
    break;
  case KVM_CAP_PPC_MMU_RADIX:
    end = !!(old && radix_enabled());
    break;
  case KVM_CAP_PPC_MMU_HASH_V3:
    end = !!(old && !radix_enabled() && cpu_has_feature(CPU_FTR_ARCH_300));
    break;
#endif case KVM_CAP_SYNC_MMU:
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE end = old;
#elif defined(KVM_ARCH_WANT_MMU_NOTIFIER) end = 1;
#else end = 0;
#endif break;
#ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_HTAB_FD:
    end = old;
    break;
#endif case KVM_CAP_NR_VCPUS: /*
                                 * Recommending a number of CPUs is somewhat
                                 * arbitrary; we return the number of present
                                 * CPUs for -HV (since a host will have
                                 * secondary threads "offline"), and for other
                                 * KVM implementations just count online CPUs.
                                 */
    if (old)
      end = num_present_cpus();
    else
      end = num_online_cpus();
    break;
  case KVM_CAP_NR_MEMSLOTS:
    end = KVM_USER_MEM_SLOTS;
    break;
  case KVM_CAP_MAX_VCPUS:
    end = KVM_MAX_VCPUS;
    break;
#ifdef CONFIG_PPC_BOOK3S_64 case KVM_CAP_PPC_GET_SMMU_INFO:
    end = 1;
    break;
  case KVM_CAP_SPAPR_MULTITCE:
    end = 1;
    break;
  case KVM_CAP_SPAPR_RESIZE_HPT: /* Disable this on POWER9 until code handles
                                    new HPTE format */
    end = !!old && !cpu_has_feature(CPU_FTR_ARCH_300);
    break;
#endif #ifdef CONFIG_KVM_BOOK3S_HV_POSSIBLE case KVM_CAP_PPC_FWNMI:
    end = old;
    break;
#endif case KVM_CAP_PPC_HTM:
    end = cpu_has_feature(CPU_FTR_TM_COMP) && is_kvmppc_hv_enabled(alpha);
    break;
  default:
    end = 0;
    break;
  }
  return end;
}