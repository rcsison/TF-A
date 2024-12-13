/***********************license start***********************************
 * Copyright (c) 2023 Marvell.
 * SPDX-License-Identifier: BSD-3-Clause
 * https://spdx.org/licenses
 ***********************license end**************************************/

/*
 * NOTE: In order to edit this file, you have to edit the file within
 * sdk: <sdk>/target/data/scmi_file_handle/scmi_file_handle.h
 * Do not edit the scmi_file_handle.h file found in atf, ebf, ccp_mcp
 * and uefi repo
 *
 * Add new ODY_FW_HANDLE at the end only
 */

#pragma once

#define ODY_FW_HANDLE_FW_START     1
#define ODY_FW_HANDLE_TIM0         (ODY_FW_HANDLE_FW_START)                 // 1
#define ODY_FW_HANDLE_PIE_IMAGE    (ODY_FW_HANDLE_TIM0 + 1)                 // 2
#define ODY_FW_HANDLE_CCP_BL1_TIM  (ODY_FW_HANDLE_PIE_IMAGE + 1)            // 3
#define ODY_FW_HANDLE_CCP_BL1      (ODY_FW_HANDLE_CCP_BL1_TIM + 1)          // 4
#define ODY_FW_HANDLE_CCP_BL2_TIM  (ODY_FW_HANDLE_CCP_BL1 + 1)              // 5
#define ODY_FW_HANDLE_CCP_BL2      (ODY_FW_HANDLE_CCP_BL2_TIM + 1)          // 6
#define ODY_FW_HANDLE_RSVD_1       (ODY_FW_HANDLE_CCP_BL2 + 1)              // 7
#define ODY_FW_HANDLE_RSVD_2       (ODY_FW_HANDLE_RSVD_1 + 1)               // 8
#define ODY_FW_HANDLE_SCP_TIM      (ODY_FW_HANDLE_RSVD_2 + 1)               // 9
#define ODY_FW_HANDLE_SCP          (ODY_FW_HANDLE_SCP_TIM + 1)              // 10
#define ODY_FW_HANDLE_RSVD_3       (ODY_FW_HANDLE_SCP + 1)                  // 11
#define ODY_FW_HANDLE_RSVD_4       (ODY_FW_HANDLE_RSVD_3 + 1)               // 12
#define ODY_FW_HANDLE_MCP_TIM      (ODY_FW_HANDLE_RSVD_4 + 1)               // 13
#define ODY_FW_HANDLE_MCP          (ODY_FW_HANDLE_MCP_TIM + 1)              // 14
#define ODY_FW_HANDLE_RSVD_5       (ODY_FW_HANDLE_MCP + 1)                  // 15
#define ODY_FW_HANDLE_RSVD_6       (ODY_FW_HANDLE_RSVD_5 + 1)               // 16
#define ODY_FW_HANDLE_EBF_TIM      (ODY_FW_HANDLE_RSVD_6 + 1)               // 17
#define ODY_FW_HANDLE_EBF          (ODY_FW_HANDLE_EBF_TIM + 1)              // 18
#define ODY_FW_HANDLE_RSVD_7       (ODY_FW_HANDLE_EBF + 1)                  // 19
#define ODY_FW_HANDLE_ATF_BL2_TIM  (ODY_FW_HANDLE_RSVD_7 + 1)               // 20
#define ODY_FW_HANDLE_ATF_BL2      (ODY_FW_HANDLE_ATF_BL2_TIM + 1)          // 21
#define ODY_FW_HANDLE_RSVD_8       (ODY_FW_HANDLE_ATF_BL2 + 1)              // 22
#define ODY_FW_HANDLE_ATF_BL31_TIM (ODY_FW_HANDLE_RSVD_8 + 1)               // 23
#define ODY_FW_HANDLE_ATF_BL31     (ODY_FW_HANDLE_ATF_BL31_TIM + 1)         // 24
#define ODY_FW_HANDLE_RSVD_9       (ODY_FW_HANDLE_ATF_BL31 + 1)             // 25
#define ODY_FW_HANDLE_EDK2_TIM     (ODY_FW_HANDLE_RSVD_9 + 1)               // 26
#define ODY_FW_HANDLE_EDK          (ODY_FW_HANDLE_EDK2_TIM + 1)             // 27
#define ODY_FW_HANDLE_RSVD_10      (ODY_FW_HANDLE_EDK + 1)                  // 28
#define ODY_FW_HANDLE_FW_END       (ODY_FW_HANDLE_RSVD_10)                  // 28

/*EBF special files*/
#define ODY_FW_HANDLE_EBF_START       (ODY_FW_HANDLE_FW_END + 1)            // 29
#define ODY_FW_HANDLE_EBF_CONFIG_DATA (ODY_FW_HANDLE_EBF_START)             // 29
#define ODY_FW_HANDLE_BOARD_MFG_DATA  (ODY_FW_HANDLE_EBF_CONFIG_DATA + 1)   // 30
#define ODY_FW_HANDLE_PPR_HEADER      (ODY_FW_HANDLE_BOARD_MFG_DATA + 1)    // 31
#define ODY_FW_HANDLE_PPR_REGION      (ODY_FW_HANDLE_PPR_HEADER + 1)        // 32
#define ODY_FW_HANDLE_DDR_PARA        (ODY_FW_HANDLE_PPR_REGION + 1)        // 33
#define ODY_FW_HANDLE_PCIE_CFG        (ODY_FW_HANDLE_DDR_PARA + 1)          // 34
#define ODY_FW_HANDLE_AUTO_TEST_DATA  (ODY_FW_HANDLE_PCIE_CFG + 1)          // 35
#define ODY_FW_HANDLE_EBF_3_RSVD      (ODY_FW_HANDLE_AUTO_TEST_DATA + 1)    // 36
#define ODY_FW_HANDLE_EBF_4_RSVD      (ODY_FW_HANDLE_EBF_3_RSVD + 1)        // 37
#define ODY_FW_HANDLE_EBF_END         (ODY_FW_HANDLE_EBF_4_RSVD)            // 37

/*ATF special files*/
#define ODY_FW_HANDLE_ATF_START     (ODY_FW_HANDLE_EBF_END + 1)             // 38
#define ODY_FW_HANDLE_BERT          (ODY_FW_HANDLE_ATF_START)               // 38
#define ODY_FW_HANDLE_ERST          (ODY_FW_HANDLE_BERT + 1)                // 39
#define ODY_FW_HANDLE_ATF_MCP_CE    (ODY_FW_HANDLE_ERST + 1)                // 40
#define ODY_FW_HANDLE_ATF_MCP_UER   (ODY_FW_HANDLE_ATF_MCP_CE + 1)          // 41
#define ODY_FW_HANDLE_ATF_MCP_UEU   (ODY_FW_HANDLE_ATF_MCP_UER + 1)         // 42
#define ODY_FW_HANDLE_ATF_MCP_INFO  (ODY_FW_HANDLE_ATF_MCP_UEU + 1)         // 43
#define ODY_FW_HANDLE_ATF_RAS_CNTR  (ODY_FW_HANDLE_ATF_MCP_INFO + 1)        // 44
#define ODY_FW_HANDLE_ATF_2_RSVD    (ODY_FW_HANDLE_ATF_RAS_CNTR + 1)        // 45
#define ODY_FW_HANDLE_ATF_3_RSVD    (ODY_FW_HANDLE_ATF_2_RSVD + 1)          // 46
#define ODY_FW_HANDLE_ATF_4_RSVD    (ODY_FW_HANDLE_ATF_3_RSVD + 1)          // 47
#define ODY_FW_HANDLE_ATF_END       (ODY_FW_HANDLE_ATF_4_RSVD)              // 47

/*UEFI special files*/
#define ODY_FW_HANDLE_UEFI_START    (ODY_FW_HANDLE_ATF_END + 1)             // 48
#define ODY_FW_HANDLE_EDK2_DATA     (ODY_FW_HANDLE_UEFI_START)              // 48
#define ODY_FW_HANDLE_SMBIOS        (ODY_FW_HANDLE_EDK2_DATA + 1)           // 49
#define ODY_FW_HANDLE_UEFI_1_RSVD   (ODY_FW_HANDLE_SMBIOS + 1)              // 50
#define ODY_FW_HANDLE_UEFI_2_RSVD   (ODY_FW_HANDLE_UEFI_1_RSVD + 1)         // 51
#define ODY_FW_HANDLE_UEFI_3_RSVD   (ODY_FW_HANDLE_UEFI_2_RSVD + 1)         // 52
#define ODY_FW_HANDLE_UEFI_4_RSVD   (ODY_FW_HANDLE_UEFI_3_RSVD + 1)         // 53
#define ODY_FW_HANDLE_UEFI_END      (ODY_FW_HANDLE_UEFI_4_RSVD)             // 53

/*CCP/MCP special files - crashdump*/
#define ODY_FW_HANDLE_MCP_CRASH     (ODY_FW_HANDLE_UEFI_END + 1)            // 54
#define ODY_FW_HANDLE_CCP_CRASH     (ODY_FW_HANDLE_MCP_CRASH + 2)            // 55
