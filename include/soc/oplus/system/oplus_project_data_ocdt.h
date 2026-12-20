/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2018-2020 Oplus. All rights reserved.
 */
#ifndef OPLUS_PROJECT_DATA_OCDT_H
#define OPLUS_PROJECT_DATA_OCDT_H

#define MAX_OCP	6
#define MAX_LEN 8
#define FEATURE_COUNT 10
#define OCDT_VERSION_1_0	(1)
#define OCDT_VERSION_2_0	(2)

enum PCB_VERSION {
	PCB_UNKNOWN,
	PCB_VERSION_EVB1,
	PCB_VERSION_T0,
	PCB_VERSION_T1,
	PCB_VERSION_EVT1,
	PCB_VERSION_EVT2,
	PCB_VERSION_EVT3,
	PCB_VERSION_DVT1,
	PCB_VERSION_DVT2,
	PCB_VERSION_DVT3,
	PCB_VERSION_PVT1,
	PCB_VERSION_MP1,
	PCB_VERSION_MP2,
	PCB_VERSION_MP3,
	PCB_VERSION_MAX,
};

enum OPLUS_ENG_VERSION {
    OEM_RELEASE             = 0x00,
    AGING                   = 0x01,
    CTA                     = 0x02,
    PERFORMANCE             = 0x03,
    PREVERSION              = 0x04,
    ALL_NET_CMCC_TEST       = 0x05,
    ALL_NET_CMCC_FIELD      = 0x06,
    ALL_NET_CU_TEST         = 0x07,
    ALL_NET_CU_FIELD        = 0x08,
    ALL_NET_CT_TEST         = 0x09,
    ALL_NET_CT_FIELD        = 0x0A,
    HIGH_TEMP_AGING         = 0x0B,
	FACTORY					= 0x0C,
};

typedef  struct
{
	unsigned int ProjectNo;
	unsigned int DtsiNo;
	unsigned int AudioIdx;
	unsigned int Feature[FEATURE_COUNT];
} ProjectDataBCDT;

typedef  struct
{
	unsigned int	 Version;
	unsigned int	 Is_confidential;
} ProjectDataECDT;

typedef  struct
{
	unsigned int	  OplusBootMode;
	unsigned int	  RF;
	unsigned int	  PCB;
	unsigned char	  PmicOcp[MAX_OCP];
	unsigned char	  Operator;
	unsigned char	  Reserved[15];
} ProjectDataSCDT;

typedef  struct
{
  unsigned int	 Version;
  ProjectDataBCDT nDataBCDT;
  ProjectDataSCDT nDataSCDT;
  ProjectDataECDT nDataECDT;
} ProjectInfoOCDT;
#endif
