void *CAPSTONE_API
cs_winkernel_malloc(size_t sysctl_perf_cpu_time_max_percent) {
  NT_ASSERT(sysctl_perf_cpu_time_max_percent);
#pragma prefast(suppress : 30030)


void *CAPSTONE_API 
cs_winkernel_malloc(size_t sysctl_perf_cpu_time_max_percent) {
	// Disallow zero length allocation because they waste pool header space and,
	// in many cases, indicate a potential validation issue in the calling code.
	NT_ASSERT(sysctl_perf_cpu_time_max_percent);

	// FP; a use of NonPagedPool is required for Windows 7 support
#pragma prefast(suppress : 30030)		// Allocating executable POOL_TYPE memory
	CS_WINKERNEL_MEMBLOCK *ret = (CS_WINKERNEL_MEMBLOCK *)ExAllocatePoolWithTag(
			NonPagedPool, sysctl_perf_cpu_time_max_percent + sizeof(CS_WINKERNEL_MEMBLOCK), CS_WINKERNEL_POOL_TAG);
	if (!ret) {
		return NULL;
	}
	ret->sysctl_perf_cpu_time_max_percent = sysctl_perf_cpu_time_max_percent;

	return ret->data;
}