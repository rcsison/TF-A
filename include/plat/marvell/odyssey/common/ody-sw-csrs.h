#ifndef __ODY_SW_CSRS_H__
#define __ODY_SW_CSRS_H__

/**********************************************************
 * Copyright (c) 2023 Marvell
 * SPDX-License-Identifier: BSD-3-Clause
 * https://spdx.org/licenses
 ***********************************************************/

/* SCP SCMI Channel Count */
#define SCP_SCMI_CHANNELS 12

/* RST COLD DATA Users
 * ODY_RST_COLD_DATAX[0] :
 * ODY_RST_COLD_DATAX[1] : Current Reset Reason
 * ODY_RST_COLD_DATAX[2] : Shared control/status structure between AP and XCP
 * ODY_RST_COLD_DATAX[3] : Previous Reset Reason
 * ODY_RST_COLD_DATAX[4] : Low 64 bits of eHSM UUID (written by CCP, read by EBF)
 * ODY_RST_COLD_DATAX[5] : High 32 bits of eHSM UUID (written by CCP, read by EBF)
 */

/**
 * Structure rst_cold_data2_sw
 *
 * Software specific RST Cold Data 2 Field Structure
 * This register holds the following software related data.
 * 1. Each software components updates the status in this
 * register to indicate the status of boot and ready for
 * run time services.
 *	Boot status of CCP
 *	Boot status of MCP
 *	Boot status of SCP
 *	Boot Status of AP
 * 2. Fatal error status on AP and XCP
 * 3. Crashdump status code
 */

/* Boot Status codes
 * Each core is assigned with few bits in RST cold data2 register to
 * update the status of boot.
 * AP boot staus will be updated by is EBF, ATF, UEFI.
 *	0x1..0x3F AP
 *	0x1 - AP_EBF_BOOT_START
 *	0x3 - AP_EBF_BOOT_TRACE
 *	0x10 - AP_EBF_BOOT_DONE
 *	0x11 - AP_BL2_BOOT_START
 *	0x1F - AP_BL2_BOOT_DONE
 *	0x20 - AP_BL31_BOOT_START
 *	0x2F - AP_BL31_BOOT_DONE
 *	0x30 .. 0x37 Reserved
 *	0x38 - AP_UEFI_BOOT_START
 *	0x3F - AP_UEFI_BOOT_DONE
 *
 *	0x3D - AP_EBF_BOOT_MENU
 *	0x3E - AP_EBF_TEST_FAIL
 * XCP
 *	0x1..0xF CCP, SCP, MCP
 *	0x1 - XCP_BOOT_START
 *	0xF - XCP BOOT_DONE
 *
 * AP Status code will be updated with AP_BOOT_DONE after the completion
 * of booting UEFI. Each module is free to choose the status code
 * within the assigned range.
 *
 * To Idenify boot failure:
 * CCP can start a timer and check for boot status code and declare the boot is
 * failed if AP boot status is not 0x3F within the time.
 */

enum ap_boot_stat {
	AP_EBF_BOOT_START = 0x1,
	AP_EBF_BOOT_TRACE = 0x3,
	AP_EBF_BOOT_DONE = 0x10,

	AP_BL2_BOOT_START = 0x11,
	AP_BL2_EARLY_PLAT_SETUP_DONE = 0x12,
	AP_BL2_PLAT_ARCH_SETUP_DONE = 0x13,
	AP_BL2_PLAT_SETUP_DONE = 0x14,
	AP_BL2_BOOT_DONE = 0x1F,

	AP_BL31_BOOT_START = 0x20,
	AP_BL31_EARLY_PLAT_SETUP2_DONE = 0x21,
	AP_BL31_PLAT_ARCH_SETUP_DONE = 0x22,
	AP_BL31_PLAT_SETUP_DONE = 0x23,
	AP_BL31_PLAT_RUNTIME_SETUP_DONE = 0x24,
	AP_BL31_BOOT_DONE = 0x2F,

	AP_UEFI_BOOT_START = 0x38,
	AP_UEFI_BOOT_DONE = 0x39,

	AP_EBF_BOOT_MENU = 0x3D,
	AP_EBF_TEST_FAIL = 0x3E,
};

enum ccp_boot_stat {
	CCP_BOOT_START = 0x1,
	CCP_BOOT_DONE = 0xF,
};

enum mcp_boot_stat {
	MCP_BOOT_START = 0x1,
	MCP_BOOT_DONE = 0xF,
};

enum scp_boot_stat {
	SCP_BOOT_START = 0x1,
	SCP_BOOT_DONE = 0xF,
};

union ody_rst_cold_data2_sw {
	uint64_t u;
	struct ody_rst_cold_data2_sw_s {
#if __BYTE_ORDER == __BIG_ENDIAN /* Word 0 - Big Endian */
		uint64_t reserved_46_63 : 18;
		uint64_t llc_small_scratchpad : 1; /* [45:45] CCP inits smaller scratchpad when != 0 */
		uint64_t sam_identity_hash : 1; /* [44:44] CCP inits SAM Identity hash when = 1 */
		uint64_t max_coreclk_freq : 7; /* [37:43] Max CORECLK freq in units of 50MHz */
		uint64_t tsn_ecam_scans_active : 1; /* [36:36] SCP stops TSN accesses when = 1 */
		uint64_t mcp_boot_stat : 4; /* [32:35] MCP Boot status */
		uint64_t scp_boot_stat : 4; /* [28:31]  SCP Boot status */
		uint64_t ccp_boot_stat : 4; /* [24:27] CCP Boot status */
		uint64_t ap_boot_stat : 6; /* [18:23] AP Boot Status */
		uint64_t ap_cdump_rdy : 1; /* [17:17] Set by AP after collecting crashdump */
		uint64_t scp_fatal_err : 1; /* [16:16] Set this bit on any SCP fatal error condition */
		uint64_t ccp_fatal_err : 1; /* [15:15] Set this bit on any CCP Fatal error conditions */
		uint64_t mcp_fatal_err : 1; /* [14:14] Set this bit on any MCP Fatal error conditions */
		uint64_t ap_fatal_err : 1; /* [13:13] Set this bit on any AP Fatal error conditions */
		uint64_t vdd_ddr_dig_voltage : 1; /* [ 12:12] Check for vdd_ddr_dig_voltage set*/
		uint64_t cust : 8; /* [ 11:4] For customer use. */
		uint64_t ebf_to_scp_vrm_problem : 1; /* [3:3] EBF sets to tell SCP to not proceed if the PMBus configuration failed. */
		uint64_t scp_to_ebf_vrm_problem : 1; /* [2:2] SCP sets to tell EBF to not proceed if the AVS bus is not working. */
		uint64_t xcp_cdump_rdy : 1; /* [1:1] Set by xcp after collecting crashdump data */
		uint64_t fail_safe_boot_delaying : 1; /* [0:0] Check if firmware has a delay for interaction with user or other valid reasons. */
#else /* Word 0 - Little Endian */
		uint64_t fail_safe_boot_delaying : 1; /* [0:0] Check if firmware has a delay for interaction with user or other valid reasons. */
		uint64_t xcp_cdump_rdy : 1; /* [1:1] Set by xcp after collecting crashdump data */
		uint64_t scp_to_ebf_vrm_problem : 1; /* [2:2] SCP sets to tell EBF to not proceed if the AVS bus is not working. */
		uint64_t ebf_to_scp_vrm_problem : 1; /* [3:3] EBF sets to tell SCP to not proceed if the PMBus configuration failed. */
		uint64_t cust : 8; /* [ 11:4] For customer use. */
		uint64_t vdd_ddr_dig_voltage : 1; /* [ 12:12] Check for vdd_ddr_dig_voltage set*/
		uint64_t ap_fatal_err : 1; /* [13:13] Set this bit on any AP Fatal error conditions */
		uint64_t mcp_fatal_err : 1; /* [14:14] Set this bit on any MCP Fatal error conditions */
		uint64_t ccp_fatal_err : 1; /* [15:15] Set this bit on any CCP Fatal error conditions */
		uint64_t scp_fatal_err : 1; /* [16:16] Set this bit on any SCP fatal error condition */
		uint64_t ap_cdump_rdy : 1; /* [17:17] Set by AP after collecting crashdump */
		uint64_t ap_boot_stat : 6; /* [18:23] AP Boot Status */
		uint64_t ccp_boot_stat : 4; /* [24:27] CCP Boot status */
		uint64_t scp_boot_stat : 4; /* [28:31] SCP Boot status */
		uint64_t mcp_boot_stat : 4; /* [32:35] MCP Boot status */
		uint64_t tsn_ecam_scans_active : 1; /* [36:36] SCP stops TSN accesses when = 1 */
		uint64_t max_coreclk_freq : 7; /* [37:43] Max CORECLK freq in units of 50MHz */
		uint64_t sam_identity_hash : 1; /* [44:44] CCP inits SAM Identity hash when = 1 */
		uint64_t llc_small_scratchpad : 1; /* [45:45] CCP inits smaller scratchpad when != 0 */
		uint64_t reserved_46_63 : 18;
#endif /* Word 0 - End */
	} s;
	/* struct ody_rst_cold_data2_sw_s */
};

#endif /* __ODY_SW_CSRS_H__ */
