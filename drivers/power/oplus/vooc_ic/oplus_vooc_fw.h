/* SPDX-License-Identifier: GPL-2.0-only  */
/*
 * Copyright (C) 2018-2020 Oplus. All rights reserved.
 */


#ifndef __OPLUS_VOOC_FW_H__

#define __OPLUS_VOOC_FW_H__

#ifdef CONFIG_OPLUS_CHARGER_MTK
#include <linux/interrupt.h>
#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/irq.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <linux/workqueue.h>
#include <linux/kobject.h>
#include <linux/platform_device.h>
#include <asm/atomic.h>
#include <linux/version.h>
#if (LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0))
#endif
//#include <upmu_common.h>
//#include <mt-plat/mtk_gpio.h>
//#include <linux/irqchip/mtk-eic.h>
#else
#include <linux/i2c.h>
#include <linux/debugfs.h>
#include <linux/gpio.h>
#include <linux/errno.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/slab.h>
#include <linux/power_supply.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/bitops.h>
#include <linux/mutex.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/of_regulator.h>
#include <linux/regulator/machine.h>

#endif

#include "../oplus_charger.h"
#include "../oplus_gauge.h"
#include "../oplus_vooc.h"

/*
enum {
	VOOC_CHARGER_MODE,
	HEADPHONE_MODE,
	NORMAL_CHARGER_MODE,
};
*/

#define OPLUS_VOOC_RESET_MCU_EN			83
#define OPLUS_VOOC_MCU_AP_CLK			13
#define OPLUS_VOOC_MCU_AP_DATA			14
#define OPLUS_VOOC_SW_CTRL_EVT			42
#define OPLUS_VOOC_SW_CTRL_DVT			42
#define CUST_EINT_MCU_AP_DATA 			14
#define FW_VERSION_OFFSET 			4

#ifndef CONFIG_OPLUS_CHARGER_MTK
enum {
	HW_VERSION_UNKNOWN,
	HW_VERSION__EVT,
	HW_VERSION__DVT,
	HW_VERSION__MCU,
	HW_VERSION__15041,
};
#endif
enum {
	VOOC_FW_TYPE_INVALID,
	VOOC_FW_TYPE_STM8S_4350,
	VOOC_FW_TYPE_STM8S_4400_ORI,
	VOOC_FW_TYPE_STM8S_4400_AVOID_FAKE_ADAPTER,
	VOOC_FW_TYPE_STM8S_4400_AVOID_FG_I2C_ERR,
	VOOC_FW_TYPE_STM8S_4400_AVOID_OVER_TEMP,
	VOOC_FW_TYPE_STM8S_4400_AVOID_OVER_TEMP_NTC61C,
	VOOC_FW_TYPE_STM8S_4400_VOOC_FFC_09C,
	VOOC_FW_TYPE_STM8S_4400_VOOC_FFC_15C,//FV4430mV
	VOOC_FW_TYPE_STM8S_4400_VOOC_FFC_15C_FV4450,
	VOOC_FW_TYPE_STM8S_4450_FFC = 10,
	VOOC_FW_TYPE_STM8S_4450_FFC_5V6A,
	VOOC_FW_TYPE_STM8S_4400_VOOC_FFC_15C_TI411,
	VOOC_FW_TYPE_STM8S_4450_FFC_5C_VOOC,
	VOOC_FW_TYPE_STM8S_4400_FFC_5V5P9A,
	VOOC_FW_TYPE_STM8S_4450_FFC_5V6A_VOOC_4052MA_3BIT,
	VOOC_FW_TYPE_STM8S_4450_FFC_5V4A_VOOC_4052MA_3BIT,
	VOOC_FW_TYPE_STM8S_4400_VOOC_FFC_15C_18041,//FV4430mV
	VOOC_FW_TYPE_STM8S_4450_VOOC_FFC_5V6A_19365,
	VOOC_FW_TYPE_STM8S_4450_FFC_SHORT_RESET_WINDOW,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_3500MA = 0x20,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_1000MA = 0x21,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_5000MA = 0x22,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_6500MA = 0x23,
	VOOC_FW_TYPE_STM8S_4450_SVOOC_6500MA = 0x24,
	VOOC_FW_TYPE_STM8S_4450_SVOOC_6500MA_FV4490 = 0x25,
	VOOC_FW_TYPE_STM8S_4450_SVOOC_6500MA_disableI2C = 0x26,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_6500MA_8250 = 0x27,
	VOOC_FW_TYPE_STM8S_4450_SVOOC_6500MA_8250 = 0x28,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_6500MA_8250_LINK = 0x29,
	VOOC_FW_TYPE_STM8S_4400_SVOOC_6500MA_8250_LINK_LITE = 0x2A,
};

enum {
	VOOC_FW_TYPE_N76E_INVALID,
	VOOC_FW_TYPE_N76E_4400_AVOID_OVER_TEMP_NTC61C,
	VOOC_FW_TYPE_N76E_4400_VOOC_FFC_15C,//FV4430mV
	VOOC_FW_TYPE_N76E_4400_VOOC_FFC_15C_FV4450,
};

enum {
	VOOC_FW_TYPE_RK826_INVALID,
	VOOC_FW_TYPE_RK826_4400_VOOC_FFC_15C,//FV4430
	VOOC_FW_TYPE_RK826_4450_VOOC_FFC_5V6A_4BIT,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_5V6A_CHAKA,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_6300MA_HIMA,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_6300MA_HOREE,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_5V6A_DALI,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_6300MA_LEMON,
	VOOC_FW_TYPE_RK826_4450_VOOC_FFC_5V6A_7BIT_DARWIN,
	VOOC_FW_TYPE_RK826_4450_SVOOC_FFC_5V6A_WALLE,
	VOOC_FW_TYPE_RK826_4450_SVOOC_6300MA = 0x20,
};

enum {
	VOOC_FW_TYPE_OP10_INVALID,
	VOOC_FW_TYPE_OP10_4400_VOOC_FFC_15C,//FV4430
	VOOC_FW_TYPE_OP10_4450_VOOC_FFC_5V4A_4BIT,
	VOOC_FW_TYPE_OP10_4250_VOOC_FFC_10V6A_4BIT,
	VOOC_FW_TYPE_OP10_4450_VOOC_FFC_5V6A_4BIT,
};

enum {
	VOOC_FW_TYPE_RT5125_INVALID,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_15C,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_5V6A_7BIT,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_10V5A_7BIT,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_10V6P5A_7BIT,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_5V6A_4BIT,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_5V6A_7BIT_ZEUS,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_5V6A_7BIT_DARWIN,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_10V5A_7BIT_LUNA,
	VOOC_FW_TYPE_RT5125_4450_VOOC_FFC_10V6P5A_7BIT_JIN,
	VOOC_FW_TYPE_RT5125_4500_VOOC_FFC_10V6P5A_7BIT_20817,
	VOOC_FW_TYPE_RT5125_4500_VOOC_FFC_5V6A_7BIT_walle,
};

enum {
	BCC_BATT_SOC_0_TO_50,
	BCC_BATT_SOC_50_TO_75,
	BCC_BATT_SOC_75_TO_85,
	BCC_BATT_SOC_85_TO_90,
	BCC_BATT_SOC_90_TO_100,
};

enum {
	BATT_BCC_CURVE_TEMP_LITTLE_COLD,
	BATT_BCC_CURVE_TEMP_COOL,
	BATT_BCC_CURVE_TEMP_LITTLE_COOL,
	BATT_BCC_CURVE_TEMP_NORMAL_LOW,
	BATT_BCC_CURVE_TEMP_NORMAL_HIGH,
	BATT_BCC_CURVE_TEMP_WARM,
	BATT_BCC_CURVE_MAX,
};

extern int g_hw_version;
extern void init_hw_version(void);
extern int get_vooc_mcu_type(struct oplus_vooc_chip *chip);
extern bool chargin_hw_init_done_vooc;



int oplus_vooc_gpio_dt_init(struct oplus_vooc_chip *chip);

void opchg_set_clock_active(struct oplus_vooc_chip *chip);
void opchg_set_clock_sleep(struct oplus_vooc_chip *chip);

void opchg_set_data_active(struct oplus_vooc_chip *chip);
void opchg_set_data_sleep(struct oplus_vooc_chip *chip);

bool is_allow_fast_chg_real(struct oplus_vooc_chip *chip);
int opchg_get_gpio_ap_data(struct oplus_vooc_chip *chip);
int opchg_read_ap_data(struct oplus_vooc_chip *chip);
void opchg_reply_mcu_data(struct oplus_vooc_chip *chip, int ret_info,
	int device_type);
void opchg_reply_mcu_data_4bits(struct oplus_vooc_chip *chip, int ret_info,
	int device_type);
void opchg_set_reset_active(struct oplus_vooc_chip *chip);
void opchg_set_reset_active_force(struct oplus_vooc_chip *chip);
void opchg_set_reset_sleep(struct oplus_vooc_chip *chip);
void opchg_set_vooc_chargerid_switch_val(struct oplus_vooc_chip *chip,
	int value);
int oplus_vooc_get_reset_gpio_val(struct oplus_vooc_chip *chip);
int oplus_vooc_get_switch_gpio_val(struct oplus_vooc_chip *chip);
int oplus_vooc_get_ap_clk_gpio_val(struct oplus_vooc_chip *chip);
int opchg_get_clk_gpio_num(struct oplus_vooc_chip *chip);
int opchg_get_data_gpio_num(struct oplus_vooc_chip *chip);

bool oplus_is_power_off_charging(struct oplus_vooc_chip *chip);
bool oplus_is_charger_reboot(struct oplus_vooc_chip *chip);

void switch_fast_chg(struct oplus_vooc_chip *chip);
void oplus_vooc_delay_reset_mcu_init(struct oplus_vooc_chip *chip);
extern void opchg_set_switch_mode(struct oplus_vooc_chip *chip, int mode);

extern void reset_fastchg_after_usbout(struct oplus_vooc_chip *chip);

void oplus_vooc_eint_register(struct oplus_vooc_chip *chip);
void oplus_vooc_eint_unregister(struct oplus_vooc_chip *chip);

void oplus_vooc_set_mcu_pps_mode(struct oplus_vooc_chip *chip, bool mode);
int oplus_vooc_get_mcu_pps_mode(struct oplus_vooc_chip *chip);

int oplus_mcu_bcc_svooc_batt_curves(struct oplus_vooc_chip *chip);
int oplus_mcu_bcc_stop_curr_dt(struct oplus_vooc_chip *chip);
int oplus_chg_bcc_get_stop_curr(struct oplus_vooc_chip *chip);
void oplus_vooc_bcc_curves_init(struct oplus_vooc_chip *chip);

// Add for vooc batt 4.40
void oplus_vooc_fw_type_dt(struct oplus_vooc_chip *chip);

#endif	/* __OPLUS_VOOC_FW_H__ */

