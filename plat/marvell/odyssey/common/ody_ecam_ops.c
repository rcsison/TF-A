/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <platform_def.h>
#include <plat_ody.h>
#include <ody_ecam.h>
#include <plat_board_cfg.h>
#include <plat_ody_config.h>
#include <ody-arch.h>
#include <ody_utils.h>

#include "ody-csrs-ecam.h"
#include "ody-csrs-pccpf.h"
#include "ody-csrs-gic.h"
#include "ody-csrs-spi.h"

#undef DEBUG_ATF_PLAT_ECAM

#if defined(MRVL_TF_LOG_MODULE)
#  undef MRVL_TF_LOG_MODULE
#  define MRVL_TF_LOG_MODULE  MRVL_TF_LOG_MODULE_PLAT_ECAM
#  define debug_plat_ecam(...) (mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
				tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0
#elif DEBUG_ATF_PLAT_ECAM
#define debug_plat_ecam printf
#else
#define debug_plat_ecam(...) ((void) (0))
#endif

extern int disable_devmem_ns_access(struct ecam_device *dev);
extern uint64_t get_dev_config(struct ecam_device *dev);

#pragma weak ody_get_secure_devices
#pragma weak ody_get_ccpsec_devices
#pragma weak ody_get_mcpsec_devices
#pragma weak ody_get_scpsec_devices
#pragma weak ody_plat_get_ecam_probes
#pragma weak ody_plat_get_ecam_inits

/*
 * Following device's BAR0 will be hidden
 * from non-secure world.
 * Set instance to the instance number
 * you want to hide or ECAM_ALL_INSTANCES
 * if all the instances are hidden
 */

struct secure_devices secure_devs[] = {
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_GIC5, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_UAA, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_MIO_TWS, ECAM_CUSTOM_INSTANCE, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_OCLA, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_DAP, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_AVS, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_TSN, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_CCS, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_CCU, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_FUS5, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_BTS, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_NDF, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_BCH, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_PSBM, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_APA, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_DSS, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_TAD, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_EHSM, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_I3C, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_SPI, ECAM_ALL_INSTANCES, NSEC_DEVPA},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_RST5, ECAM_ALL_INSTANCES, SEC_DEVPA},
	{ECAM_INVALID_PROD_ID, ECAM_INVALID_PCC_IDL_ID, ECAM_ALL_INSTANCES, NSEC_DEVPA}
};

struct secure_devices secure_mcp_devs[] = {
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_GIC5, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_GTI, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_UAA, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_MIO_TWS, ECAM_CUSTOM_INSTANCE},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_OCLA, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_DAP, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_AVS, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_TSN, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_CCS, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_CCU, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_RST5, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_BTS, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_BCH, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_PSBM, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_EHSM, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_DSS, ECAM_ALL_INSTANCES},
	{ODY_PCC_PROD_E_GEN, ODY_PCC_DEV_IDL_E_I3C, ECAM_ALL_INSTANCES},
	{ECAM_INVALID_PROD_ID, ECAM_INVALID_PCC_IDL_ID, ECAM_ALL_INSTANCES}
};

struct secure_devices secure_ccp_devs[] = {
	{ECAM_INVALID_PROD_ID, ECAM_INVALID_PCC_IDL_ID, ECAM_ALL_INSTANCES}
};

/*
 * Currently we're not hidding anything from SCP,
 * since it's operating in secure domain
 */
struct secure_devices secure_scp_devs[] = {
	{ECAM_INVALID_PROD_ID, ECAM_INVALID_PCC_IDL_ID, ECAM_ALL_INSTANCES},
};

static int is_bus_disabled(struct ecam_device *dev)
{
	int rc = 0;

	/* FIXME for cn10ka
	 * Below buses does not exist in internal T96 topology
	 */
	if (((dev->domain == 0) && (dev->bus > 12)) ||
	    ((dev->domain == 1) && ((dev->bus > 1) && (dev->bus != 4)))  ||
	    ((dev->domain == 2) && (dev->bus > 32)))
		rc = 1;

	return rc;
}

static int skip_bus(struct ecam_device *dev)
{
	return 0;
}

static inline void enable_bus(struct ecam_device *dev)
{
	ody_ecamx_domx_busx_permit_t bus_permit;

	/* enable bus */
	bus_permit.u = CSR_READ(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam,
				   dev->domain, dev->bus));
	bus_permit.s.sec_dis = 0;
	bus_permit.s.nsec_dis = 0;
	bus_permit.s.xcp0_dis = 0;
	bus_permit.s.xcp1_dis = 0;
	bus_permit.s.xcp2_dis = 0;
	CSR_WRITE(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		     dev->bus), bus_permit.u);

	bus_permit.u = CSR_READ(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam,
				   dev->domain, dev->bus));
	bus_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		     dev->bus), bus_permit.u);
	debug_plat_ecam("%s E%d:DOM%d:B%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain, dev->bus,
		bus_permit.u,
		ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		dev->bus));
}

static inline void disable_bus(struct ecam_device *dev)
{
	ody_ecamx_domx_busx_permit_t bus_permit;

	/* disable bus */
	bus_permit.u = CSR_READ(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam,
				   dev->domain, dev->bus));
	bus_permit.s.sec_dis = 0;
	bus_permit.s.nsec_dis = 1;
	bus_permit.s.xcp0_dis = 0;
	bus_permit.s.xcp1_dis = 0;
	bus_permit.s.xcp2_dis = 0;
	CSR_WRITE(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		     dev->bus), bus_permit.u);

	bus_permit.u = CSR_READ(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam,
				   dev->domain, dev->bus));
	bus_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		     dev->bus), bus_permit.u);
	debug_plat_ecam("%s E%d:DOM%d:B%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain, dev->bus,
		bus_permit.u,
		ODY_ECAMX_DOMX_BUSX_PERMIT(dev->ecam, dev->domain,
		dev->bus));
}

static inline void enable_dev(struct ecam_device *dev)
{
	ody_ecamx_domx_devx_permit_t dev_permit;

	/* enable dev */
	dev_permit.u = CSR_READ(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam,
				   dev->domain, dev->dev));
	dev_permit.s.sec_dis = 0;
	dev_permit.s.nsec_dis = 0;
	dev_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
	dev_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
	dev_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
	CSR_WRITE(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		     dev->dev), dev_permit.u);

	dev_permit.u = CSR_READ(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam,
				   dev->domain, dev->dev));
	dev_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		     dev->dev), dev_permit.u);
	if (dev->config.s.is_sec_devpa)
		disable_devmem_ns_access(dev);

	debug_plat_ecam("%s E%d:DOM%d:D%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain, dev->dev,
		dev_permit.u,
		ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		dev->dev));
}

static inline void disable_dev(struct ecam_device *dev)
{
	ody_ecamx_domx_devx_permit_t dev_permit;

	/* enable dev */
	dev_permit.u = CSR_READ(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam,
				   dev->domain, dev->dev));
	dev_permit.s.sec_dis = 0;
	dev_permit.s.nsec_dis = 1;
	dev_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
	dev_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
	dev_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
	CSR_WRITE(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		     dev->dev), dev_permit.u);

	dev_permit.u = CSR_READ(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam,
				   dev->domain, dev->dev));
	dev_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		     dev->dev), dev_permit.u);
	if (dev->config.s.is_sec_devpa)
		disable_devmem_ns_access(dev);

	debug_plat_ecam("%s E%d:DOM%d:D%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain, dev->dev,
		dev_permit.u,
		ODY_ECAMX_DOMX_DEVX_PERMIT(dev->ecam, dev->domain,
		dev->dev));
}

static inline void enable_func(struct ecam_device *dev)
{
	ody_ecamx_domx_rslx_permit_t rsl_permit;

	/* enable func */
	rsl_permit.u = CSR_READ(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam,
				   dev->domain, dev->func + ((dev->bus - 1) * 256)));
	rsl_permit.s.sec_dis = 0;
	rsl_permit.s.nsec_dis = 0;
	rsl_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
	rsl_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
	rsl_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
	CSR_WRITE(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		     dev->func + ((dev->bus - 1) * 256)), rsl_permit.u);

	rsl_permit.u = CSR_READ(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam,
				   dev->domain, dev->func + ((dev->bus - 1) * 256)));
	rsl_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		     dev->func + ((dev->bus - 1) * 256)), rsl_permit.u);
	if (dev->config.s.is_sec_devpa)
		disable_devmem_ns_access(dev);

	debug_plat_ecam("%s E%d:DOM%d:F%d:B%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain,
		((dev->bus - 1) * 256) + dev->func, dev->bus,
		rsl_permit.u,
		ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		dev->func + ((dev->bus - 1) * 256)));
}

static inline void disable_func(struct ecam_device *dev)
{
	ody_ecamx_domx_rslx_permit_t rsl_permit;

	/* disable func */
	rsl_permit.u = CSR_READ(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam,
				   dev->domain, dev->func + ((dev->bus - 1) * 256)));
	rsl_permit.s.sec_dis = 0;
	rsl_permit.s.nsec_dis = 1;
	rsl_permit.s.xcp0_dis = dev->config.s.is_scp_secure;
	rsl_permit.s.xcp1_dis = dev->config.s.is_mcp_secure;
	rsl_permit.s.xcp2_dis = dev->config.s.is_ccp_secure;
	CSR_WRITE(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		     dev->func + ((dev->bus - 1) * 256)), rsl_permit.u);
	debug_plat_ecam("%s E%d:DOM%d:F%d:B%d Wr 0x%lx@0x%lx\n",
		__func__, dev->ecam, dev->domain,
		((dev->bus - 1) * 256) + dev->func, dev->bus,
		rsl_permit.u,
		ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		dev->func + ((dev->bus - 1) * 256)));

	rsl_permit.u = CSR_READ(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam,
				   dev->domain, dev->func + ((dev->bus - 1) * 256)));
	rsl_permit.s.lock = 1;
	CSR_WRITE(ODY_ECAMX_DOMX_RSLX_PERMIT(dev->ecam, dev->domain,
		     dev->func + ((dev->bus - 1) * 256)), rsl_permit.u);
	if (dev->config.s.is_sec_devpa)
		disable_devmem_ns_access(dev);
}

static int get_ecam_count(void)
{
	ody_ecamx_const_t ecam_const;

	ecam_const.u = CSR_READ(ODY_ECAMX_CONST(0));

	return ecam_const.s.ecams;
}

static int get_domain_count(struct ecam_device *dev)
{
	ody_ecamx_const_t ecam_const;

	ecam_const.u = CSR_READ(ODY_ECAMX_CONST(dev->ecam));

	return ecam_const.s.domains;
}

static int is_domain_present(struct ecam_device *dev)
{
	ody_ecamx_domx_const_t dom_const;

	dom_const.u = CSR_READ(ODY_ECAMX_DOMX_CONST(dev->ecam,
				  dev->domain));

	return (dom_const.s.pres && dom_const.s.permit);
}

static int matched_twsi(int instance)
{
	// HRM: " TWSI0 and TWSI1 are physically present but the outputs are unconnected
	// and so non-functional in Odyssey."
	return (instance == 0 || instance == 1) ? 1 : 0;
}

static int matched_dev(struct secure_devices *dev,
	uint32_t g_pccpf_id, uint32_t g_vsec_ctl)
{
	ody_pccpf_xxx_id_t pccpf_id;
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;

	pccpf_id.u = g_pccpf_id;
	vsec_ctl.u = g_vsec_ctl;

	// not matched product and device id
	if (ECAM_DEV_ID(dev->prodid, dev->devid) != pccpf_id.s.devid)
		return 0;

	// any instance is matching
	if (dev->instance == ECAM_ALL_INSTANCES)
		return 1;

	// given instance is matching
	if (dev->instance == vsec_ctl.s.inst_num)
		return 1;

	// custom match for specific instance
	if (dev->instance == ECAM_CUSTOM_INSTANCE) {
		debug_plat_ecam(
			"ECAM custom instance: pccpf.devid = %x instance=%d\n",
			pccpf_id.s.devid, vsec_ctl.s.inst_num);

		switch (pccpf_id.s.devid) {
		case ECAM_PROD_DEV_ID(ODY_PCC_DEV_IDL_E_MIO_TWS):
			return matched_twsi(vsec_ctl.s.inst_num);
		}
	}

	return 0;
}

static int get_secure_settings(struct ecam_device *dev, uint64_t pconfig)
{
	ody_pccpf_xxx_id_t pccpf_id;
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;
	struct secure_devices *sdev;

	/* Get secure/non-secure setting */
	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);
	vsec_ctl.u = ody_read32(pconfig + ODY_PCCPF_XXX_VSEC_CTL);
	debug_plat_ecam("%s: DeviceID=0x%04x\n", __func__, pccpf_id.s.devid);
	debug_plat_ecam("%s: InstNum=0x%04x\n", __func__, vsec_ctl.s.inst_num);

	dev->config.s.is_secure = 0;
	dev->config.s.is_sec_devpa = 0;
	dev->config.s.is_mcp_secure = 0;
	dev->config.s.is_scp_secure = 0;
	dev->config.s.is_ccp_secure = 0;

	sdev = ody_get_secure_devices();
	while (sdev->devid != ECAM_INVALID_PCC_IDL_ID) {
		if (matched_dev(sdev, pccpf_id.u, vsec_ctl.u)) {
			dev->config.s.is_secure = 1;
			dev->config.s.is_sec_devpa = sdev->secure_devpa;
			break;
		}
		sdev++;
	}

	sdev = ody_get_ccpsec_devices();
	while (sdev->devid != ECAM_INVALID_PCC_IDL_ID) {
		if (matched_dev(sdev, pccpf_id.u, vsec_ctl.u)) {
			dev->config.s.is_ccp_secure = 1;
			break;
		}
		sdev++;
	}

	sdev = ody_get_mcpsec_devices();
	while (sdev->devid != ECAM_INVALID_PCC_IDL_ID) {
		if (matched_dev(sdev, pccpf_id.u, vsec_ctl.u)) {
			dev->config.s.is_mcp_secure = 1;
			break;
		}
		sdev++;
	}

	sdev = ody_get_scpsec_devices();
	while (sdev->devid != ECAM_INVALID_PCC_IDL_ID) {
		if (matched_dev(sdev, pccpf_id.u, vsec_ctl.u)) {
			dev->config.s.is_scp_secure = 1;
			break;
		}
		sdev++;
	}

	return 1;
}

static void program_ssid(struct ecam_device *dev, uint64_t pconfig)
{
#ifdef DEBUG_ATF_PLAT_ECAM
	ody_pccpf_xxx_id_t pccpf_id;
#endif
	ody_pccpf_xxx_vsec_sctl2_t vsec_sctl2;

#ifdef DEBUG_ATF_PLAT_ECAM
	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);
	debug_plat_ecam("%s: DeviceID=0x%04x\n", __func__, pccpf_id.s.devid);
#endif
	/* Program Sub system ID with chip type */
	vsec_sctl2.u = ody_read32(pconfig + ODY_PCCPF_XXX_VSEC_SCTL2);
	vsec_sctl2.s.ssid = ((ODY_PCC_PROD_E_ODYSSEY << 8) & 0xFFFF);
	ody_write32(pconfig + ODY_PCCPF_XXX_VSEC_SCTL2, vsec_sctl2.u);
}

struct secure_devices *ody_get_secure_devices(void)
{
	return secure_devs;
}

struct secure_devices *ody_get_ccpsec_devices(void)
{
	return secure_ccp_devs;
}

struct secure_devices *ody_get_mcpsec_devices(void)
{
	return secure_mcp_devs;
}

struct secure_devices *ody_get_scpsec_devices(void)
{
	return secure_scp_devs;
}

struct ecam_probe_callback *ody_plat_get_ecam_probes(void)
{
	return NULL;
}

struct ecam_init_callback *ody_plat_get_ecam_inits(void)
{
	return NULL;
}

const struct ecam_platform_defs plat_ops = {
	.soc_type = ODYPARTNUM,
	.get_ecam_count = get_ecam_count,
	.get_domain_count = get_domain_count,
	.is_domain_present = is_domain_present,
	.get_secure_settings = get_secure_settings,
	.get_dev_config = get_dev_config,
	.is_bus_disabled = is_bus_disabled,
	.skip_bus = skip_bus,
	.enable_bus = enable_bus,
	.disable_bus = disable_bus,
	.enable_dev = enable_dev,
	.disable_dev = disable_dev,
	.enable_func = enable_func,
	.disable_func = disable_func,
	.program_ssid = program_ssid,
};
