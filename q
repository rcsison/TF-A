[33mcommit eb425e7254d52266e8418341ed56b6380b57e6c3[m[33m ([m[1;36mHEAD[m[33m -> [m[1;32mja/spmc_bindings[m[33m)[m
Author: J-Alves <joao.alves@arm.com>
Date:   Mon Dec 16 12:44:12 2024 +0000

    docs: ff-a manifest binding to document SPMC
    
    The FF-A manifest binding section was extended
    to document the SPMC manifest as well.
    
    The configuration is for the SPMD, which is common
    to SPMC implementations.
    
    Signed-off-by: J-Alves <joao.alves@arm.com>
    Change-Id: If8747a701212cedebc4a9dd66f2040443ce5e30f

[1mdiff --git a/docs/components/ffa-manifest-binding.rst b/docs/components/ffa-manifest-binding.rst[m
[1mindex 34290f811..1a5a562f8 100644[m
[1m--- a/docs/components/ffa-manifest-binding.rst[m
[1m+++ b/docs/components/ffa-manifest-binding.rst[m
[36m@@ -1,11 +1,14 @@[m
[31m-FF-A manifest binding to device tree[m
[31m-====================================[m
[32m+[m[32mFF-A manifests binding to device tree[m
[32m+[m[32m=====================================[m
 [m
 This document defines the nodes and properties used to define a partition,[m
[31m-according to the FF-A specification.[m
[32m+[m[32maccording to the FF-A specification, and the SPMC manifest.[m
 [m
[31m-Partition Properties[m
[31m---------------------[m
[32m+[m[32mFF-A Partition Manifest Properties[m
[32m+[m[32m----------------------------------[m
[32m+[m
[32m+[m[32mThe FF-A partition manifest is consumed by the SPMC to configure the state[m
[32m+[m[32massociated with the related Secure Partition.[m
 [m
 - compatible [mandatory][m
    - value type: <string>[m
[36m@@ -191,7 +194,7 @@[m [mPartition Properties[m
 .. _memory_region_node:[m
 [m
 Memory Regions[m
[31m---------------[m
[32m+[m[32m~~~~~~~~~~~~~~[m
 [m
 - compatible [mandatory][m
    - value type: <string>[m
[36m@@ -255,7 +258,7 @@[m [mMemory Regions[m
 .. _device_region_node:[m
 [m
 Device Regions[m
[31m---------------[m
[32m+[m[32m~~~~~~~~~~~~~~[m
 [m
 - compatible [mandatory][m
    - value type: <string>[m
[36m@@ -348,6 +351,41 @@[m [mDevice Regions[m
    - Presence of this field implies that this endpoint must be granted exclusive[m
      access and ownership of this device's MMIO region.[m
 [m
[32m+[m[32mSPMC Manifest Properties[m
[32m+[m[32m------------------------[m
[32m+[m
[32m+[m[32mThis manifest contains the SPMC *attribute* node consumed by the SPMD at[m
[32m+[m[32mboot time.[m
[32m+[m
[32m+[m[32mattribute[m
[32m+[m[32m~~~~~~~~~[m
[32m+[m
[32m+[m[32m- spmc_id[m
[32m+[m[32m   - value type: <u32>[m
[32m+[m[32m   - Defines the endpoint ID value that SPMC can query through ``FFA_ID_GET``.[m
[32m+[m[32m- maj_ver[m
[32m+[m[32m   - value type: <u32>[m
[32m+[m[32m   - Major of the FF-A version implemented by the SPMC. SPMD checks against its own[m
[32m+[m[32m     version.[m
[32m+[m[32m- min_ver[m
[32m+[m[32m   - value type> <u32>[m
[32m+[m[32m   - Minor of the FF-A version implemented by the SPMC. SPMD checks against its own[m
[32m+[m[32m     version.[m
[32m+[m[32m- exec_state[m
[32m+[m[32m   - value type: <u32>[m
[32m+[m[32m   - Defines the SPMC execution state (AArch64 or AArch32).[m
[32m+[m[32m- load_address[m
[32m+[m[32m   - value type: <u64>[m
[32m+[m[32m   - Base physical address in which the SPMC binary is placed. Should be page aligned.[m
[32m+[m[32m- entrypoint:[m
[32m+[m[32m   - value type: <u64>[m
[32m+[m[32m   - Defines the physical address for the cold boot primary core entrypoint used by the SPMD[m
[32m+[m[32m     (currently matches ``BL32_BASE``) to enter the SPMC.[m
[32m+[m[32m- binary_size[m
[32m+[m[32m   - value type: <u32>[m
[32m+[m[32m   - Defines the maximum size of the SPMC binary. It is used with load_address to sanitize the[m
[32m+[m[32m     specified entrypoint.[m
[32m+[m
 --------------[m
 [m
 *Copyright (c) 2019-2024, Arm Limited and Contributors. All rights reserved.*[m
