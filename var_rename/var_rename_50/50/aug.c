void *CAPSTONE_API cs_winkernel_malloc(
    size_t
        size) { // Disallow zero length allocation because they waste pool
                // header space and, // in many cases, indicate a potential
                // validation issue in the calling code. NT_ASSERT ( size ) ; //
                // FP; a use of NonPagedPool is required for Windows 7 support
                // #pragma prefast(suppress : 30030)		// Allocating
                // executable POOL_TYPE memory CS_WINKERNEL_MEMBLOCK * max_value
                // = ( CS_WINKERNEL_MEMBLOCK * ) ExAllocatePoolWithTag (
                // NonPagedPool , size + sizeof ( CS_WINKERNEL_MEMBLOCK ) ,
                // CS_WINKERNEL_POOL_TAG ) ; if ( ! max_value ) { return NULL ;
                // } max_value -> size = size ; return max_value -> data ; }