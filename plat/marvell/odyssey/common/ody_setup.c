/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <debug.h>
#include <plat/common/platform.h>
#include <platform_def.h>
#include <neoverse_v2.h>
#include <ody_def.h>
#include <ody_utils.h>
#include <plat_ody_config.h>
#include <plat_ody.h>
#include <plat_board_cfg.h>
#include <assert.h>
#include <ody_mmap_utils.h>
#include <ody_pwrc.h>

/* This file map memory for different blocks so it needs all csrs definitions */
#include <ody-arch.h>
#include <ody-csr.h>
#include <ody_ecam.h>
#include "ody-csrs-pccpf.h"
#include "ody-csrs-ecam.h"
#include "ody-csrs-iobn.h"
#include "ody-csrs-gti.h"
#include "ody-csrs-apa.h"
#include "ody-csrs-gpio.h"
#include "ody-csrs-pem.h"
#include "ody-csrs-cpc.h"
#include "ody-csrs-apa.h"
#include "ody-csrs-tad.h"
#include "ody-csrs-tad_cmn.h"
#include "ody-csrs-rnm.h"
#include "ody-csrs-mrml.h"
#include "ody-csrs-xcp.h"
#include "ody-csrs-sam.h"
#include "ody-csrs-smmu.h"
#include "ody-csrs-rst.h"
#include "ody-csrs-fus.h"
#include "ody-csrs-uaa.h"
#include "ody-csrs-spi.h"
#include "ody-csrs-gic.h"
#include "ody-csrs-mdc.h"
#include "ody-csrs-dss.h"
#include "ody-csrs-dsuub.h"
#include "ody-csrs-cst_shrd_funnel.h"
#include "ody-csrs-ncb.h"
#if defined(MRVL_TF_LOG_MODULE)
#  undef MRVL_TF_LOG_MODULE
#  define MRVL_TF_LOG_MODULE  (MRVL_TF_LOG_MODULE_GEN_ECAM | MRVL_TF_LOG_MODULE_PLAT_ECAM)
#  define debug_io(...) ((mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
		tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0)
#  define debug_plat_ecam(...) ((mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
		tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0)
#else
#define debug_io(x, ...)
#define debug_plat_ecam(x, ...)
#endif

static uint64_t msix_addr_save;

int plat_ody_get_ecams_count(void)
{
	return MAX_ODY_ECAM;
}

int plat_ody_get_iobn_count(void)
{
	return MAX_ODY_IOBN;
}

/*******************************************************************************
 * Setup secondary CPU JUMP address from RESET
 ******************************************************************************/
void plat_ody_set_secondary_cpu_jump_addr(int core_id, uint64_t entrypoint_addr)
{

	CSR_WRITE(ODY_APAX_RVBARADDR(core_id), entrypoint_addr);
}

int plat_ody_get_mpi_count(void)
{
	return MAX_ODY_MPI;
}

int plat_ody_get_smmu_count(void)
{
	return MAX_ODY_SMMU;
}

int plat_ody_get_pem_count(void)
{
	return MAX_ODY_PEM;
}

int plat_ody_get_uaa_count(void)
{
	return MAX_ODY_UAA;
}

unsigned int is_pem_in_rc_mode(int pem)
{
	ody_pemx_cfg_t pemx_cfg;
	ody_pemx_on_t pemx_on;

	/* Check pemon and hostmd bits of PEM for EP mode */
	pemx_on.u = CSR_READ(ODY_PEMX_ON(pem));
	pemx_cfg.u = CSR_READ(ODY_PEMX_CFG(pem));

	return (pemx_on.s.pemon && pemx_on.s.pemoor && pemx_cfg.s.hostmd);
}

unsigned int is_pem_in_ep_mode(int pem)
{
	ody_pemx_cfg_t pemx_cfg;
	ody_pemx_on_t pemx_on;

	/* Check pemon and hostmd bits of PEM for EP mode */
	pemx_on.u = CSR_READ(ODY_PEMX_ON(pem));
	pemx_cfg.u = CSR_READ(ODY_PEMX_CFG(pem));
	if (pemx_on.s.pemon && !pemx_cfg.s.hostmd)
		return 1;

	return 0;
}

/*
 * BDK uses CPC RAM memory as key memory.
 * This is indicated by storing the ROTPK at TRUST-ROT-ADDR,
 * which is in range of CPC_RAM_MEMX.
 * Moreover, ATF needs to have access to SCP-AP Secure0 mailbox.
 * Map required memory as MT_RW.
 */
void plat_map_cpc_mem(void)
{
	ody_cpc_const_t cpc_const;
	unsigned long cpc_ram_size, attr;

	/* Calculate CPC RAM size based on a number of 64KB memory regions */
	cpc_const.u = CSR_READ(ODY_CPC_CONST);
	cpc_ram_size = cpc_const.s.mem_regions * 0x10000;

	attr = MT_DEVICE | MT_RW;

	/* Map required MCP memory region for doorbell registers */
	add_map_record(ODY_XCP_BAR_E_XCPX_PF_BAR0(ODY_CPC_XCP_MAP_E_MCP),
		       ODY_XCP_BAR_E_XCPX_PF_BAR0_SIZE, attr);

	attr |= MT_SECURE;

	add_map_record(ODY_CPC_RAM_MEMX(0),
		       cpc_ram_size, attr);

	/* Map required SCP memory region for doorbell registers */
	add_map_record(ODY_XCP_BAR_E_XCPX_PF_BAR0(ODY_CPC_XCP_MAP_E_SCP),
		       ODY_XCP_BAR_E_XCPX_PF_BAR0_SIZE, attr);

	/* Map required CCP memory region for doorbell registers */
	add_map_record(ODY_XCP_BAR_E_XCPX_PF_BAR0(ODY_CPC_XCP_MAP_E_CCP),
		       ODY_XCP_BAR_E_XCPX_PF_BAR0_SIZE, attr);
}

void plat_ody_add_mmio(void)
{
	uint64_t base;
	unsigned long attr;
	int i, device_type_count;
	ody_tad_cmn_const_t tcc = { .u = CSR_READ(ODY_TAD_CMN_CONST) };

	attr = MT_DEVICE | MT_RW | MT_SECURE;

	if (fdt_ptr != (void *)~0)
		mmap_add_region((unsigned long)fdt_ptr, (unsigned long)fdt_ptr,
				FDT_MAX_SIZE, attr);

	add_map_record(ODY_RST_BAR_E_RST_PF_BAR0, ODY_RST_BAR_E_RST_PF_BAR0_SIZE, attr);
	add_map_record(ODY_RST_BAR_E_RST_PF_BAR2, ODY_RST_BAR_E_RST_PF_BAR2_SIZE, attr);
	add_map_record(ODY_RST_BAR_E_RST_PF_BAR4, ODY_RST_BAR_E_RST_PF_BAR4_SIZE, attr);
	add_map_record(ODY_MRML_BAR_E_MRML_PF_BAR0, ODY_MRML_BAR_E_MRML_PF_BAR0_SIZE, attr);

	add_map_record(ODY_TAD_CMN_BAR_E_TAD_CMN_PF_BAR0,
		       ODY_TAD_CMN_BAR_E_TAD_CMN_PF_BAR0_SIZE, attr);
	for (i = 0; i < tcc.s.num_tads; i++) {
		add_map_record(ODY_TAD_BAR_E_TADX_PF_BAR0(i),
				ODY_TAD_BAR_E_TADX_PF_BAR0_SIZE, attr);
	}

#if IMAGE_BL31
	for (i = 0; i < MAX_CHANNELS; i++) {
		add_map_record(ODY_DSS_BAR_E_DSSX_PF_BAR0(i),
			ODY_DSS_BAR_E_DSSX_PF_BAR0_SIZE, attr);
		add_map_record(ODY_DSS_BAR_E_DSSX_PF_BAR4(i),
			ODY_DSS_BAR_E_DSSX_PF_BAR4_SIZE, attr);
	}
	/* Only NCB0 register is accessed */
	add_map_record(ODY_NCB_BAR_E_NCBX_PF_BAR0(0),
			ODY_NCB_BAR_E_NCBX_PF_BAR0_SIZE, attr);

	for (i = 2; i < 6; i++)
		add_map_record(ODY_NCB_BAR_E_NCBX_PF_BAR0(i),
			ODY_NCB_BAR_E_NCBX_PF_BAR0_SIZE, attr);
#endif

	add_map_record(ODY_FUS_BAR_E_FUS_PF_BAR0,
		ODY_FUS_BAR_E_FUS_PF_BAR0_SIZE, attr);

	device_type_count = plat_ody_get_mpi_count();
	for (i = 0; i < device_type_count; i++) {
		add_map_record(ODY_SPI_BAR_E_SPIX_PF_BAR0(i),
			ODY_SPI_BAR_E_SPIX_PF_BAR0_SIZE, attr);
		add_map_record(ODY_SPI_BAR_E_SPIX_PF_BAR4(i),
			ODY_SPI_BAR_E_SPIX_PF_BAR4_SIZE, attr);
	}

	add_map_record(ODY_GIC_BAR_E_GIC_PF_BAR0,
		ODY_GIC_BAR_E_GIC_PF_BAR0_SIZE, attr);
	add_map_record(ODY_GIC_BAR_E_GIC_PF_BAR0 + ODY_GIC_ANB_REG_START,
		ODY_GIC_ANB_REG_SIZE, attr);

	device_type_count = plat_ody_get_smmu_count();
	for (i = 0; i < device_type_count; i++)
		add_map_record(ODY_SMMU_BAR_E_SMMUX_PF_BAR0(i),
			ODY_SMMU_BAR_E_SMMUX_PF_BAR0_SIZE, attr);

	add_map_record(ODY_GTI_BAR_E_GTI_PF_BAR0, ODY_GTI_BAR_E_GTI_PF_BAR0_SIZE, attr);
	add_map_record(ODY_GTI_BAR_E_GTI_PF_BAR4, ODY_GTI_BAR_E_GTI_PF_BAR4_SIZE, attr);

	device_type_count = plat_ody_get_pem_count();
	for (i = 0; i < device_type_count; i++) {
		add_map_record(ODY_PEM_BAR_E_PEMX_PF_BAR0(i),
				ODY_PEM_BAR_E_PEMX_PF_BAR0_SIZE, attr);
		add_map_record(ODY_PEM_BAR_E_PEMX_PF_BAR4(i),
				ODY_PEM_BAR_E_PEMX_PF_BAR4_SIZE, attr);
	}

	add_map_record(ODY_GPIO_BAR_E_GPIO_PF_BAR0, ODY_GPIO_BAR_E_GPIO_PF_BAR0_SIZE, attr);
	add_map_record(ODY_GPIO_BAR_E_GPIO_PF_BAR4, ODY_GPIO_BAR_E_GPIO_PF_BAR4_SIZE, attr);

	device_type_count = plat_ody_get_uaa_count();
	for (i = 0; i < device_type_count; i++) {
		add_map_record(UAAX_PF_BAR0(i), ODY_UAA_BAR_E_UAAX_PF_BAR0_SIZE, attr);
		add_map_record(ODY_UAA_BAR_E_UAAX_PF_BAR4(i),
				ODY_UAA_BAR_E_UAAX_PF_BAR4_SIZE, attr);
	}

	device_type_count = plat_ody_get_ecams_count();
	for (i = 0; i < device_type_count; i++) {
		add_map_record(ODY_ECAM_BAR_E_ECAMX_PF_BAR0(i),
				ODY_ECAM_BAR_E_ECAMX_PF_BAR0_SIZE, attr);
		add_map_record(ECAM_PF_BAR2(i), ODY_ECAM_BAR_E_ECAMX_PF_BAR2_SIZE, attr);
	}
	device_type_count = plat_ody_get_iobn_count();
	for (i = 0; i < device_type_count; ++i) {
		add_map_record(ODY_IOBN_BAR_E_IOBNX_PF_BAR0(i),
				ODY_IOBN_BAR_E_IOBNX_PF_BAR0_SIZE, attr);
		add_map_record(ODY_IOBN_BAR_E_IOBNX_PF_BAR4(i),
				ODY_IOBN_BAR_E_IOBNX_PF_BAR4_SIZE, attr);
	}

	for (i = 0; i < PLATFORM_CORE_COUNT; i++) {
		add_map_record(ODY_APA_BAR_E_APAX_PF_BAR0(i),
				ODY_APA_BAR_E_APAX_PF_BAR0_SIZE, attr);
	}

	add_map_record(ODY_SAM_BAR_E_SAM_PF_BAR0,
				ODY_SAM_BAR_E_SAM_PF_BAR0_SIZE, attr);
	plat_map_cpc_mem();

	/*
	 * Map DSU UB for core power management
	 * Errata: IPBUPERS-151, skip the reserved register space.
	 */
	for (int core_id = 0; core_id < PLATFORM_CORE_COUNT; core_id++) {
		base = ODY_DSUUB_BAR_E_DSUUBX_PF_BAR0(core_id) +
			ODY_DSUUB_BAR0_REGION0_BASE;
		mmap_add_region(base,
				base,
				ODY_DSUUB_BAR0_REGION0_SIZE,
				attr);

		base = ODY_DSUUB_BAR_E_DSUUBX_PF_BAR0(core_id) +
			ODY_DSUUB_BAR0_REGION1_BASE;
		mmap_add_region(base,
				base,
				ODY_DSUUB_BAR0_REGION1_SIZE,
				attr);

		base = ODY_DSUUB_BAR_E_DSUUBX_PF_BAR0(core_id) +
			ODY_DSUUB_BAR0_REGION2_BASE;
		mmap_add_region(base,
				base,
				ODY_DSUUB_BAR0_REGION2_SIZE,
				attr);

		base = ODY_DSUUB_BAR_E_DSUUBX_PF_BAR0(core_id) +
			ODY_DSUUB_BAR0_REGION3_BASE;
		mmap_add_region(base,
				base,
				ODY_DSUUB_BAR0_REGION3_SIZE,
				attr);

		base = ODY_DSUUB_BAR_E_DSUUBX_PF_BAR0(core_id) +
			ODY_DSUUB_BAR0_REGION4_BASE;
		mmap_add_region(base,
				base,
				ODY_DSUUB_BAR0_REGION4_SIZE,
				attr);
	}

#ifdef NT_FW_CONFIG
	mmap_add_region(NT_FW_CONFIG_BASE, NT_FW_CONFIG_BASE,
			NT_FW_CONFIG_LIMIT, (MT_MEMORY | MT_RW | MT_NS));
#endif
}

void plat_set_gpio_msix_vectors(int gpio_num, int irq_num, int enable)
{
	uint64_t vector_ptr;
	int intr_pinx;

	/* Get the offset of interrupt vector for that GPIO line */
	intr_pinx = ODY_GPIO_INT_VEC_E_INTR_PINX(gpio_num);

	/* INTR_PINX vector address */
	vector_ptr =  ODY_GPIO_BAR_E_GPIO_PF_BAR4 + intr_pinx * 0x10;

	if (enable) {
		/* Save vector address so that it can be restored.
		 * The value will be same for set and clear vectors so saving
		 * once will suffice.
		 */
		msix_addr_save = ody_read64(vector_ptr);
		/* Enable SECVEC to make the vector secure */
		ody_write64(vector_ptr, ODY_GICD_SETSPI_SR | 1);
		vector_ptr += 0x8;
		ody_write64(vector_ptr, irq_num);

		/* INTR_PINX_CLEAR vector */
		vector_ptr += 0x8;
		/* Enable SECVEC to make the vector secure */
		ody_write64(vector_ptr, ODY_GICD_CLRSPI_SR | 1);
		vector_ptr += 0x8;
		ody_write64(vector_ptr, irq_num);
	} else {
		/* Restore the vector address */
		ody_write64(vector_ptr, msix_addr_save);
		vector_ptr += 0x8;
		ody_write64(vector_ptr, (1ULL << 32));
		vector_ptr += 0x8;
		/* INTR_PINX_CLEAR vector */
		ody_write64(vector_ptr, msix_addr_save);
		vector_ptr += 0x8;
		ody_write64(vector_ptr, (1ULL << 32));
	}
}

/*
 * This function configures IOBN to grant access for GTI to secure memory
 */
void plat_gti_access_secure_memory_setup(int do_secure)
{
	/*
	 * dev_idx - Stream's dev number (stream_id<7:0>)
	 * bus_idx - Stream's bus number (stream_id<15:8>).
	 */
	uint64_t bus_idx = (ODY_PCC_DEV_CON_E_GTI >> 8) & 0xFF;
	uint64_t domain_idx = (ODY_PCC_DEV_CON_E_GTI >> 16) & 0xFF;
	uint64_t dev_idx = (ODY_PCC_DEV_CON_E_GTI >> 3) & 0xFF;

	ody_iobnx_domx_busx_streams_t iobn_domx_busx_stream;
	ody_iobnx_domx_devx_streams_t iobn_domx_devx_stream;

	for (int iobn_idx = 0; iobn_idx < plat_ody_get_iobn_count();
				iobn_idx++) {

		iobn_domx_busx_stream.u = CSR_READ(
			ODY_IOBNX_DOMX_BUSX_STREAMS(iobn_idx,
			domain_idx, bus_idx));

		if (do_secure) {
			iobn_domx_busx_stream.s.strm_nsec = 0;
			iobn_domx_busx_stream.s.phys_nsec = 0;
			CSR_WRITE(ODY_IOBNX_DOMX_BUSX_STREAMS(
				iobn_idx, domain_idx, bus_idx),
				iobn_domx_busx_stream.u);
		}

		iobn_domx_devx_stream.u = CSR_READ(
			ODY_IOBNX_DOMX_DEVX_STREAMS(iobn_idx,
			domain_idx, dev_idx));

		if (do_secure) {
			iobn_domx_devx_stream.s.strm_nsec = 0;
			iobn_domx_devx_stream.s.phys_nsec = 0;
			CSR_WRITE(ODY_IOBNX_DOMX_DEVX_STREAMS(
				iobn_idx, domain_idx, dev_idx),
				iobn_domx_devx_stream.u);
		}
	}
}

/*
 * This API should be provided by each platform that requires
 * individual IOBN security settings.
 *
 * During IOBN initialization, this API is invoked to retrieve any
 * platform-specific stream settings which need to be configured.
 *
 * The family-specific stream security settings (i.e. common across platforms)
 * are provided by 'ody_init_iobn()'.
 *
 * Please refer to 'ody_init_iobn()'.
 *
 * On entry,
 *   void
 *
 * Returns,
 *   array of 'struct ody_stream_security_setting'
 *   size of array (via ptr)
 */
WEAK struct ody_stream_security_setting *plat_get_ody_stream_security(int *count)
{
	static struct ody_stream_security_setting stream_settings[] = {
		/* no platform-specific stream security settings */
	};

	*count = ARRAY_SIZE(stream_settings);
	return stream_settings;
}

uint64_t get_dev_config(struct ecam_device *dev)
{
	uint64_t pconfig;
	ody_pccpf_xxx_id_t pccpf_id;

	pconfig = (dev->base_addr |
		  ((dev->domain << ECAM_DOM_SHIFT) & ECAM_DOM_MASK) |
		  ((dev->bus << ECAM_BUS_SHIFT) & ECAM_BUS_MASK) |
		  ((dev->dev << ECAM_DEV_SHIFT) & ECAM_DEV_MASK) |
		  ((dev->func << ECAM_FUNC_SHIFT) & ECAM_FUNC_MASK));

	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);
	if (pccpf_id.s.vendid == 0xffff || pccpf_id.s.devid == 0xffff)
		return 0;

	return pconfig;
}

static void set_permissions(struct ecam_device *dev, uint64_t bar)
{
	ody_mrml_rslx_permit_t mrml_rslx_permit;
	ody_mrml_ncbx_permit_t mrml_ncbx_permit;
	uint32_t idx;

	debug_io("%s++ 0x%lx\n", __func__, bar);
	if (is_devmem_rsl(bar)) {
		idx = MRML_RSL_INDEX(bar);
		mrml_rslx_permit.u = CSR_READ(ODY_MRML_RSLX_PERMIT(idx));
		mrml_rslx_permit.s.sec_dis = 0;
		mrml_rslx_permit.s.nsec_dis = 1;
		mrml_rslx_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
		mrml_rslx_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
		mrml_rslx_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
		debug_io("%s RSL[0x%x] Wr 0x%lx@0x%lx\n",
			__func__, idx, mrml_rslx_permit.u,
			ODY_MRML_RSLX_PERMIT(idx));
		CSR_WRITE(ODY_MRML_RSLX_PERMIT(idx), mrml_rslx_permit.u);
		mrml_rslx_permit.u = CSR_READ(ODY_MRML_RSLX_PERMIT(idx));
		mrml_rslx_permit.s.lock = 1;
		CSR_WRITE(ODY_MRML_RSLX_PERMIT(idx), mrml_rslx_permit.u);
	} else if (bar && is_devmem_ncb(bar)) {
		idx = MRML_NCB_INDEX(bar);
		mrml_ncbx_permit.u = CSR_READ(ODY_MRML_NCBX_PERMIT(idx));
		mrml_ncbx_permit.s.sec_dis = 0;
		mrml_ncbx_permit.s.nsec_dis = 1;
		mrml_ncbx_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
		mrml_ncbx_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
		mrml_ncbx_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
		debug_io("%s NCB[0x%x] Wr 0x%lx@0x%lx\n",
			__func__, idx, mrml_ncbx_permit.u,
			ODY_MRML_NCBX_PERMIT(idx));
		CSR_WRITE(ODY_MRML_NCBX_PERMIT(idx), mrml_ncbx_permit.u);
		mrml_ncbx_permit.u = CSR_READ(ODY_MRML_NCBX_PERMIT(idx));
		mrml_ncbx_permit.s.lock = 1;
		CSR_WRITE(ODY_MRML_NCBX_PERMIT(idx), mrml_ncbx_permit.u);
	}
	debug_io("%s--\n", __func__);
}

int disable_devmem_ns_access(struct ecam_device *dev)
{
	uint64_t bar0, bar2;
	struct pcie_config *config;

	config = (struct pcie_config *) get_dev_config(dev);

	if (!config) {
		ERROR("%s Failed to read device config\n", __func__);
		return -1;
	}

	debug_io("%s config 0x%p\n", __func__, config);
	bar0 = get_bar_val(config, 0);
	bar2 = get_bar_val(config, 2);

	debug_io("%s bar0 0x%lx bar2 0x%lx\n", __func__, bar0, bar2);
	if (bar0)
		set_permissions(dev, bar0);
	if (bar2)
		set_permissions(dev, bar2);

	debug_io("%s--\n", __func__);
	return 0;
}

void plat_ody_cpu_setup(void)
{
	uint64_t addr;
	uint64_t val;

	/* To support core Armv8.5-RNG random-number read instructions:
	 * - MRS Xn, RNDR
	 * - MRS Xn, RNDRRS
	 * The random entropy is returned from the RNM unit
	 * Software must program {CPURNDBR_EL3<47:16>,
	 * CPU_RNDPEID_EL3<10:0>} to the address of RNM_DRBG_RNDR.
	 *
	 * HW internally left shifts register CPURNDPEID_EL3[10:0] by 5
	 * to get the complete RNM_DRBG_RNDR address,
	 * so software has to program the offset by right shift of 5.
	 */
	addr = (ODY_RNM_DRBG_RNDR_FUNC() & ~0xFFFFull);
	write_cpurndbr_el3(addr);

	addr = ((ODY_RNM_DRBG_RNDR_FUNC() & 0xFFFFull) >> 5);
	write_cpurndpeid_el3(addr);

#if ENABLE_MPAM_FOR_LOWER_ELS
	/* Enable memory bandwidth throttling on ARM cpu.
	 *
	 * Configure IMP_CPUECLTR2_EL1 register so that outstanding
	 * read/write requests from CPU are adjusted based on CBUSY
	 * response received. This is essential for the MPAM based
	 * DDR bandwidth provisioning to work.
	 *
	 * IMP_CPUECTLR2_EL1[2], TXREQ_LIMIT_DYNAMIC Selects static or
	 * dynamic control of TXREQ limit.
	 * Dynamic TXREQ limit will adjust based on CBusy responses.
	 */
	__asm__ volatile ("mrs %0, S3_0_C15_C1_5" : "=&r"(val));
	val |= (1ull << 2);
	__asm__ volatile ("msr S3_0_C15_C1_5, %0" : : "r"(val));
#endif

#if ENABLE_3438991
	/* Workaround for IPBUDMTR-254 (ARM3438991)
	 * Misprogramming the Contiguous bit can produce OA, access permission,
	 * and memory attributes that are not consistent with any of the
	 * programmed translation table values
	 CPUECTLR[46] - disable page aggregation
	 disable either one of the bit to mitigate the errata workaround
	 */
	__asm__ volatile ("mrs %0, S3_0_C15_C1_4" : "=&r"(val));
	val |= (1ULL << 46);
	__asm__ volatile ("msr S3_0_C15_C1_4, %0" : : "r"(val));
#endif

#if ENABLE_3696445
	/* Workaround for IPBUDMTR-320 (ARM369445)
	 * Unprivileged data memory-dependent prefetches might
	 * leak privileged data
	 * Disable the affected prefetcher by setting CPUACTLR6_EL1[41]
	 */
	__asm__ volatile ("mrs %0, S3_0_C15_C8_1" : "=&r"(val));
	val |= (1ULL << 41);
	__asm__ volatile ("msr S3_0_C15_C8_1, %0" : : "r"(val));
#endif

	/* CPU Extended Control register specific definitions */
	printf("System registers for core%d\n", (int)plat_my_core_pos());
	__asm__ volatile ("mrs %0, S3_0_C15_C1_4" : "=&r"(val));
	printf("CPUECTLR_EL1 = 0x%lx\n", val);
	/* CPU Extended Control register 2 specific definitions */
	__asm__ volatile ("mrs %0, S3_0_C15_C1_5" : "=&r"(val));
	printf("CPUECTLR2_EL1 = 0x%lx\n", val);
	/* CPU Extended Control register 2 specific definitions */
	__asm__ volatile ("mrs %0, S3_0_C15_C1_1" : "=&r"(val));
	printf("CPUACTLR2_EL1 = 0x%lx\n", val);
	/* CPU Auxiliary Control register 3 specific definitions. */
	__asm__ volatile ("mrs %0, S3_0_C15_C1_2" : "=&r"(val));
	printf("CPUACTLR3_EL1 = 0x%lx\n", val);
	/* CPU Auxiliary Control register 5 specific definitions. */
	__asm__ volatile ("mrs %0, S3_0_C15_C8_0" : "=&r"(val));
	printf("CPUACTLR5_EL1 = 0x%lx\n", val);
	printf("CPUACTLR_EL3 = 0x%lx\n", read_actlr_el3());
	__asm__ volatile ("mrs %0, S3_0_C15_C1_0" : "=&r"(val));
	printf("CPUACTLR_EL1 = 0x%lx\n", val);
	__asm__ volatile ("mrs %0, S3_0_C15_C8_1" : "=&r"(val));
	printf("CPUACTLR6_EL1 = 0x%lx\n", val);
}

void plat_pwrc_setup(void)
{
	if (ody_is_platform(PLATFORM_EMULATOR))
		return;

#ifndef SCMI_PM
	ody_legacy_pwrc_setup();
#endif
}

int plat_setup_psci_ops(uintptr_t sec_entrypoint,
			const plat_psci_ops_t **psci_ops)
{
#ifndef SCMI_PM
	/*
	 * Always use legacy PSCI ops
	 */
	return ody_legacy_setup_psci_ops(sec_entrypoint, psci_ops);
#else
	return 0;
#endif
}

static void plat_set_coresight_funnel(void)
{
	uint64_t base;
	uint64_t size = PAGE_SIZE;
	unsigned int attr = MT_DEVICE | MT_RW | MT_NS;

	base = ROUND_DOWN(ODY_CST_SHRD_FUNNEL_FUNNELCONTROL, PAGE_SIZE);
	if (ody_mmap_add_dynamic_region_with_sync(base, base, size, attr)) {
		WARN("Failed to configure Coresight Funnel\n");
		return;
	}

	/*
	 * FUNNEL_CONTROL:
	 * - Set HoldTime to 0x3
	 * - Enable Slave-0 and Slave-1 to accept trace data from all CPUs
	 */
	CSR_WRITE(ODY_CST_SHRD_FUNNEL_FUNNELCONTROL, 0x303);

	ody_mmap_remove_dynamic_region_with_sync(base, size);
}

static void plat_ody_apply_workaround(void)
{
	ody_iobnx_cfg0_t iobn_cfg0;
	ody_ncbx_arbidx_ctl_t ncb_arb_ctl;
	int i;

	/* Add workaround for IPBUANB-485, IPBUIOBN-38913 */
	iobn_cfg0.u = CSR_READ(ODY_IOBNX_CFG0(0));
	iobn_cfg0.s.dis_ncbo_cr_pois = 0xF;
	CSR_WRITE(ODY_IOBNX_CFG0(0), iobn_cfg0.u);

	ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(CPC_NCB, CPC_ARBID));
	ncb_arb_ctl.s.crppr_ena = 2;
	CSR_WRITE(ODY_NCBX_ARBIDX_CTL(CPC_NCB, CPC_ARBID), ncb_arb_ctl.u);

	ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(CST_NCB, CST_ARBID));
	ncb_arb_ctl.s.crppr_ena = 2;
	CSR_WRITE(ODY_NCBX_ARBIDX_CTL(CST_NCB, CST_ARBID), ncb_arb_ctl.u);

	ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(GIC_NCB, GIC_ARBID));
	ncb_arb_ctl.s.crppr_ena = 2;
	CSR_WRITE(ODY_NCBX_ARBIDX_CTL(GIC_NCB, GIC_ARBID), ncb_arb_ctl.u);

	ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(MIO_NCB, MIO_ARBID));
	ncb_arb_ctl.s.crppr_ena = 2;
	CSR_WRITE(ODY_NCBX_ARBIDX_CTL(MIO_NCB, MIO_ARBID), ncb_arb_ctl.u);

	 /* Enable relaxed ordering for devices connected to PEM */
	for (i = 0; i < 4; i++) {
		/* PEM0 .. PEM3 */
		ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(3, i));
		ncb_arb_ctl.s.pr_iova_dis = 1;
		CSR_WRITE(ODY_NCBX_ARBIDX_CTL(3, i), ncb_arb_ctl.u);
		/* PEM4 .. PEM7 */
		ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(4, i));
		ncb_arb_ctl.s.pr_iova_dis = 1;
		CSR_WRITE(ODY_NCBX_ARBIDX_CTL(4, i), ncb_arb_ctl.u);
		/* PEM8 .. PEM11 */
		ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(5, i));
		ncb_arb_ctl.s.pr_iova_dis = 1;
		CSR_WRITE(ODY_NCBX_ARBIDX_CTL(5, i), ncb_arb_ctl.u);
		/* PEM12 .. PEM15 */
		ncb_arb_ctl.u = CSR_READ(ODY_NCBX_ARBIDX_CTL(2, i));
		ncb_arb_ctl.s.pr_iova_dis = 1;
		CSR_WRITE(ODY_NCBX_ARBIDX_CTL(2, i), ncb_arb_ctl.u);
	}
}

void plat_ody_setup(void)
{
	int i;

	plat_ody_apply_workaround();

	init_ccs_region_map();

	plat_set_coresight_funnel();
	/* Configure PEM0 (EP) streams to use secure world access.
	 * PEM0 streams must be secure to support host remote utils' memory
	 * access while running Linux. Otherwise, any remote access
	 * will be aborted (and an event logged) due to Linux SMMU
	 * initialization.
	 */
	ody_configure_pem_ep_security(0 /* PEM0 */, 1 /* secure */);

	dump_ccs_region_config();
	ody_configure_dssreg_security();

	for (i = 0; i < 4; i++) {
		ody_smmux_gbpa_t ody_smmu;

		ody_smmu.u = CSR_READ(ODY_SMMUX_GBPA(i));
		ody_smmu.s.abrt = 0;
		ody_smmu.s.update = 1;

		CSR_WRITE(ODY_SMMUX_GBPA(i), ody_smmu.u);

		do {
			ody_smmu.u = CSR_READ(ODY_SMMUX_GBPA(i));
		} while (ody_smmu.s.update);
	}

#ifdef ENABLE_MPAM_FOR_LOWER_ELS
	/*
	 * MPAM unit on odyssey platform supports Priority Partitioning
	 * control, and provides an implementation specific bit MPAM_QOS
	 * via TAD_CMN_MPAMCFG_IMPL_PRI_NS register. Let's enable this
	 * control by writing 1 to TAD_CMN_MPAMCFG_IMPL_PRI_NS[MPAM_QOS].
	 */
	ody_write64(ODY_TAD_CMN_MPAMCFG_IMPL_PRI_NS, 0x1);
#endif

}
