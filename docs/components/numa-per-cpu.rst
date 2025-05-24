NUMA-Aware PER-CPU Framework
============================

.. contents::
   :local:
   :depth: 2

Introduction
============

Modern System designs increasingly adopt multi-node architectures, where the system is divided into multiple topological units such as chiplet, socket, or any other isolated unit of compute and memory. Each node typically has its own local memory, and CPUs within a node can access this memory with lower latency compared to memory located on remote nodes. In current TF-A implementations, per-cpu data (such as PSCI context, SPM context, etc.) is stored in a global array or contiguous region, usually located in the memory of a single node. This approach introduces two key issues in multi-node systems:

- **Storage Constraints:** TF-A traditionally stores per-cpu objects in a statically allocated global array, with one entry per CPU. This array resides in a memory region, typically local to a single node. As systems scale to include more CPUs and nodes, this centralized allocation becomes a bottleneck. The memory capacity of a single node may be insufficient to hold per-cpu data for all CPUs. This constraint limits scalability in systems where each node has limited local memory.

  .. figure:: ../resources/diagrams/per_cpu_numa_numa_disabled.png
     :alt: Storage Problem in Multi-node Systems
     :align: right
     :width: 500px

  *Figure: Typical BL31 binary storage in local memory*

- **Non-Uniform Memory Access (NUMA) Latency:** In multi-node systems, memory access across nodes incurs additional latency due to interconnect traversal. When per-cpu data is centralized on a single node, CPUs on remote nodes must access their per-cpu data via the interconnect, leading to increased latency for frequent operations like context switching, exception handling, and crash reporting. This violates NUMA design principles, where data locality is critical to achieving performance and scalability.

To address these challenges, the NUMA-Aware per-cpu framework has been introduced. This framework optimizes the allocation and access of per-cpu objects by placing them in nodes with least access latency. Key components of this framework are:

- **Dedicated .per_cpu Section:** In multi-node systems, a new section in the firmware image is designated for per-cpu data, ensuring that each node maintains its own localized copy.
- **Definer and Accessor Interfaces:** Macros such as ``DEFINE_PER_CPU``, ``FOR_CPU_PTR``, and ``THIS_CPU_PTR`` are provided to define and access per-cpu variables in a manner that abstracts the underlying NUMA complexities.
- **Platform-Specific Implementations:** Platforms must implement functions like ``plat_per_cpu_section_base(int cpu)`` to return the base address of the ``.per_cpu`` section for a given CPU, facilitating correct memory access. This is required only when NUMA-aware per-cpu support is enabled (NUMA_AWARE_PER_CPU = 1), and is not needed when it is disabled (NUMA_AWARE_PER_CPU = 0).

Design
======

To address these architectural challenges, TF-A introduces the NUMA-aware per cpu framework. This framework is designed to give platforms the opportunity to allocate per-cpu data as close to the calling CPU as possible, ideally within the same NUMA node, thereby reducing access latency and improving overall memory scalability.

The framework provides standardized interfaces and mechanisms for **allocating**, **defining**, and **accessing** per-cpu data in a NUMA-aware environment. This ensures portability and maintainability across different platforms while optimizing for performance in multi-node systems.

.per_cpu Section
----------------

A dedicated .per_cpu section to **allocate** per-cpu global variables, ensuring that these objects are allocated in the local memory of each NUMA node. Figure illustrates how per-cpu objects are allocated in the local memory of their respective nodes. The necessary linker modifications to support this layout are shown in the accompanying snippet.

.. figure:: ../resources/diagrams/per_cpu_numa_numa_enabled.png
   :alt: NUMA-Aware PER-CPU Framework Overview
   :align: center
   :width: 2000px

*Figure: BL31 binary storage in local memory of per node when per-cpu NUMA framework is enabled*

.. code-block:: text

    /* The .per_cpu section gets initialised to 0 at runtime. */
    #if IMAGE_BL31
    #define PER_CPU_SECTION
          .per_cpu (NOLOAD) : ALIGN(CACHE_WRITEBACK_GRANULE) {            \
          __PER_CPU_START__ = .;                                          \
          __PER_CPU_START_UNIT__ = .;                                     \
          KEEP(*(.per_cpu_base))                                          \
          *(SORT_BY_ALIGNMENT(.per_cpu*))                                 \
          __PER_CPU_END_UNIT__ = .;                                       \
          . = ALIGN(CACHE_WRITEBACK_GRANULE);                             \
          __PER_CPU_END_UNIT_CLA__ = .;                                   \
          __PER_CPU_UNIT_SECTION_SIZE__ =                                 \
          ABSOLUTE(__PER_CPU_END_UNIT_CLA__ - __PER_CPU_START_UNIT__);    \
          . = . + (PER_CPU_NODE_CORE_COUNT - 1)                           \
          * __PER_CPU_UNIT_SECTION_SIZE__;                                \
          __PER_CPU_SIZE__ = ABSOLUTE(. -__PER_CPU_START__);              \
          }
    #endif /*IMAGE_BL31*/

The newly introduced linker changes also addresses a common performance issue in modern multi-node systems—**cache thrashing**.

A performance issue known as **cache thrashing** arises when multiple CPUs access different variables that are physically located close together in memory—especially within the same or adjacent cache lines. Although the accessed variables may be logically independent, their proximity in memory can result in repeated cache invalidations and reloads. This is because cache coherency mechanisms operate at the granularity of cache lines (typically 64 bytes). If two CPUs attempt to write to two different variables that fall within the same cache line, the cache line is bounced back and forth between the cores, incurring unnecessary overhead.

.. figure:: ../resources/diagrams/per_cpu_numa_cache_trashing.png
   :alt: Illustration of Cache Thrashing from Per-CPU Data Collisions
   :align: center
   :width: 600px

*Figure: Two processors modifying different variables placed too closely in memory, leading to cache thrashing*

To eliminate cache thrashing, this framework employs **linker-script-based alignment**. It ensures:

- Placing all per-cpu variables into a **dedicated, aligned** section: `.per_cpu`
- Aligning that section using the cache granularity size (`CACHE_WRITEBACK_GRANULE`)
- Duplicating and spacing per-cpu units within the section for each core `PER_CPU_UNIT_SECTION_SIZE`, avoiding memory collisions

This provides a clean, scalable solution that maintains **predictable memory access patterns**, minimizes **coherence overhead**, and Enhances **firmware scalability across many cores and nodes**.

Definer Interfaces
------------------

The NUMA-Aware PER-CPU framework provides set of macros to define and declare per-cpu objects efficiently in multi-node systems.

- **DECLARE_PER_CPU**

  Declares an external per-cpu object.

  .. code-block:: c

      #define DECLARE_PER_CPU(TYPE, NAME) \
          extern TYPE NAME

- **DEFINE_PER_CPU**

  Defines a per-cpu object and places it in the `.per_cpu` section.

  .. code-block:: c

      #define DEFINE_PER_CPU(TYPE, NAME) \
          TYPE NAME \
          __section(PER_CPU_SECTION_NAME)

Accessor Interfaces
-------------------

The NUMA-Aware PER-CPU framework provides set of macros to access per-cpu objects efficiently in multi-node systems.

- **FOR_CPU_PTR(NAME, CPU)**
  Returns a pointer to the per-cpu object `NAME` for the specified CPU.

  .. code-block:: c

      #define FOR_CPU_PTR(NAME, CPU) __extension__ \
          ((__typeof__(&NAME)) \
          (plat_get_node_base(CPU) + \
          PER_CPU_OFFSET((uintptr_t)&NAME) + \
          ((CPU % PER_CPU_NODE_CORE_COUNT) * PER_CPU_UNIT_SIZE)))

  For use in assembly routines, a corresponding macro version is also provided:

  .. code-block:: text

      .macro for_cpu_ptr _label, _cpu
          per_cpu_pe_addr \_cpu
          per_cpu_object_addr x0, \_label
      .endm

- **THIS_CPU_PTR(NAME)**
  Returns a pointer to the per-cpu object `NAME` for the current CPU.

  .. code-block:: c

      #define THIS_CPU_PTR(NAME) __extension__ ({ \
          ((__typeof__(&NAME)) \
          (read_tpidr_el3() + \
          PER_CPU_OFFSET((uintptr_t)&NAME))); \
      })

  For use in assembly routines, a corresponding macro version is also provided:

  .. code-block:: text

      .macro this_cpu_ptr _label
          mrs	x0, tpidr_el3
          per_cpu_object_addr x0, \_label
      .endm

- **FOR_CPU(NAME, CPU)**
  Returns the value of the per-cpu object `NAME` for the specified CPU.

  .. code-block:: c

      #define FOR_CPU(NAME, CPU) (*FOR_CPU_PTR(NAME, CPU))

- **THIS_CPU(NAME)**
  Returns the value of the per-cpu object `NAME` for the current CPU.

  .. code-block:: c

      #define THIS_CPU(NAME) (*THIS_CPU_PTR(NAME))

The accessor interfaces take advantage of using `tpidr_el3` system register (Thread ID Register at EL3). It stores the **base address of the current CPU's `.per_cpu` section**. By preloading this register during early CPU initialization (e.g., in the el3_entrypoint_common path), TF-A can avoid repeated calculations or memory lookups when accessing per-cpu objects.

Instead of computing the per-cpu address dynamically using platform-level functions (which could involve node discovery, offset arithmetic, and memory dereferencing), TF-A can simply:

- Read `tpidr_el3` to get the base address of the current CPU's per-cpu data.
- Add the relative offset of the desired object within the `.per_cpu` section.
- Access the target object directly using this computed address.

This strategy significantly reduces access time by replacing a potentially expensive memory access path with a single register read and offset addition. It improves performance—particularly in hot paths like PSCI operations and context switching taking advantage of fast-access system registers instead of traversing interconnects.

Per-CPU Base Object
-------------------

The NUMA-Aware per-cpu framework provides a set of macros to define *per-cpu base objects*, which are placed at the beginning of the ``.per_cpu`` section. This ensures that essential objects are consistently located at a known offset within the per-cpu memory region. In this framework, the ``percpu_data`` object is positioned at the base of the ``.per_cpu`` section. This placement is particularly useful during the early stages of the BL31 firmware (EL3 runtime stage), where early initialization of ``cpu_ops``, ``crash handling`` etc. depends on predictable and efficient access to percpu_data.

The linker script snippet below demonstrates how the ``.per_cpu`` section is structured to place base objects first, followed by other per-cpu variables sorted by alignment:

.. code-block:: ld

    __PER_CPU_START_UNIT__ = .;
    KEEP(*(.per_cpu_base))
    *(SORT_BY_ALIGNMENT(.per_cpu*))
    __PER_CPU_END_UNIT__ = .;

To define a per-cpu base object, the framework provides the following macro:

.. code-block:: c

    #define DEFINE_PER_CPU_BASE(TYPE, NAME)                 \
    TYPE NAME __section(".per_cpu_base");                   \
    char __unique_per_cpu_anchor_guard __attribute__((used))

.. code-block:: c

    #define DECLARE_PER_CPU_BASE(TYPE, NAME)                \
    DECLARE_PER_CPU(TYPE, NAME)

To access a per-cpu base object, the framework provides the following macro:

.. code-block:: c

    #define BASE_FOR_CPU_PTR(NAME, CPU) __extension__       \
    FOR_CPU_PTR(NAME, CPU)

For use in assembly routines, a corresponding macro version is also provided:

.. code-block:: text

    .macro base_for_cpu_ptr _label, _reg
        for_cpu_ptr \_label, \_reg
    .endm

.. code-block:: c

    #define BASE_THIS_CPU_PTR(NAME) __extension__               \
       ({                                                   \
               ((__typeof__(&NAME))                         \
               (read_tpidr_el3()));                         \
       })

For use in assembly routines, a corresponding macro version is also provided:

.. code-block:: text

    .macro base_this_cpu_ptr _reg
        mrs \_reg, tpidr_el3
    .endm

The base_this_cpu_ptr accessor is faster than this_cpu_ptr because it requires only a single register read from tpidr_el3. Unlike this_cpu_ptr, it does not involve additional computations or offset resolution.

Usage Example
=============

Platform Responsibilities
-------------------------

To integrate the NUMA-Aware PER-CPU Framework into a platform, the following steps must be taken:

1. Enable the Framework
-------------------------

Set the build option in the platform makefile to activate NUMA-aware per-cpu support:

.. code-block:: text

    NUMA_AWARE_PER_CPU := 1

or backward compatibility, platforms that are not multi-node have the NUMA_AWARE_PER_CPU option disabled (= 0) by default.
In the case of BL32(e.g. in case of 32-bit platforms) the system gracefully falls back to the standard per cpu access mechanism using the default stub implementations provided in per_cpu_stubs.h

2. Define Core Distribution Per Node
------------------------------------

Define the number of cores per node (node) using:

.. code-block:: c

    #define PLATFORM_NODE_CORE_COUNT

This macro is used internally to determine memory layout and offsets for each per-cpu data unit.

3. Provide Per-CPU Section Base Address Table
---------------------------------------------

Declare and initialize an array holding the base address of the `.per_cpu` section for each node:

.. code-block:: c

    const uintptr_t per_cpu_nodes_base[] = {
        /* Base addresses per node (platform-specific) */
    };

This array allows efficient mapping from logical CPU IDs to physical memory regions in multi-node systems.
Note: This is one example of how platforms can define .per_cpu section base addresses.
Platforms are free to determine and provide these addresses using other methods, such as device tree parsing, platform-specific tables, or dynamic discovery logic.

4. Implement Required Platform Hooks
------------------------------------

Provide the following platform-specific functions:

- **`plat_per_cpu_section_base(int cpu)`**
  Returns the base address of the `.per_cpu` section for the specified CPU.

- **`plat_zero_init_per_cpu_section(void)`**
  Used to zero-initialize the per-cpu section during early platform setup.

- **`plat_dcache_clean_per_cpu(void)`**
  Cleans the entire per-cpu section from the data cache. This ensures that any modifications made to per-cpu data are written back to memory, making them visible to other CPUs or system components that may access this memory. It is especially important on platforms that do not support hhardware managed coherency early in the boot.

- **`plat_dcache_invalidate_per_cpu(void)`**
  Invalidates the data cache lines associated with per-cpu-related objects (e.g., `per_cpu_nodes_base`). This operation discards potentially stale data from the cache and forces subsequent accesses to fetch fresh values from memory. It is especially important on platforms that do not support hardware managed coherency early in the boot.

> **Note:** Please refer to the attached reference platform code in the associated commit for a working implementation of these interfaces.

Future Work
===========

While the current NUMA-Aware per-cpu framework provides robust support for defining and accessing individual per-cpu objects, there are still enhancements planned to extend its capabilities.

- **Array Access Support:**
  Access to arrays is not fully supported yet (e.g., `static psci_stat_t psci_cpu_stat[PLATFORM_CORE_COUNT][PLAT_MAX_PWR_LVL_STATES];`). The current stubs and access macros require minor adjustments to correctly handle arrays across NUMA nodes. Enhancing the framework to support array indexing and pointer arithmetic seamlessly within the `.per_cpu` section is a planned improvement.

References
==========

- Original Presentation: https://www.trustedfirmware.org/docs/NUMA-aware-PER-CPU-framework-18Jul24.pdf
- TF-A GitHub Repository: https://github.com/ARM-software/arm-trusted-firmware
