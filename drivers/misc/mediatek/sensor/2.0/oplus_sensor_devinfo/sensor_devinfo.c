/* SPDX-License-Identifier: GPL-2.0-only  */
/*
 * Copyright (C) 2018-2020 Oplus. All rights reserved.
 */
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/slab.h>
#include <linux/libfdt.h>
#include "sensor_devinfo.h"
#include "hf_sensor_type.h"
#include "mtk_nanohub.h"
#include "scp.h"

extern int mtk_nanohub_set_cmd_to_hub(uint8_t sensor_id, enum CUST_ACTION action, void *data);
extern int mtk_nanohub_cfg_to_hub(uint8_t sensor_id, uint8_t *data, uint8_t count);

#define DEV_TAG                     "[sensor_devinfo] "
#define DEVINFO_LOG(fmt, args...)   pr_err(DEV_TAG"%s %d : "fmt, __func__, __LINE__, ##args)

#define UINT2Ptr(n)     (uint32_t *)(n)
#define Ptr2UINT32(p)   (uint32_t)(p)

#define IS_SUPPROT_HWCALI           (0x01)
#define IS_IN_FACTORY_MODE          (0x02)
#define IS_SUPPORT_NEW_ARCH         (0x03)
#define GYRO_CALI_VERSION           (0x04)
#define ACC_CALI_RANGE              (0x05)
#define GYRO_CALI_ADAPT_Q           (0x0C)
#define ACC_CALI_ADAPT_Q            (0x0D)
#define IS_SUPPORT_MTK_ORIGIN_CALI  (0x0E)
#define GOLD_ALS_FACTOR             (0x0F)

#define RED_MAX_LUX                 (0x01)
#define GREEN_MAX_LUX               (0x02)
#define BLUE_MAX_LUX                (0x03)
#define WHITE_MAX_LUX               (0x04)
#define CALI_COE                    (0x05)
#define ROW_COE                     (0x06)

#define OPLUSCUSTOM_FILE "/dev/block/by-name/oplus_custom"

#define SOURCE_NUM 6

static struct delayed_work parameter_work;

static struct cali_data *g_cali_data = NULL;

static bool is_support_new_arch = false;
static bool is_support_mtk_origin_cali = false;
static bool gyro_cali_adapt_q = false;
static bool acc_cali_adapt_q = false;
static struct oplus_als_cali_data *gdata = NULL;
static struct proc_dir_entry *sensor_proc_dir = NULL;
static int gyro_cali_version = 1;
static char acc_cali_range[11] = {0};
static int gold_als_factor = 1001;

struct sensorlist_info_t {
	char name[16];
};

enum {
	accel,
	gyro,
	als,
	ps,
	maxhandle,
};

static struct sensorlist_info_t sensorlist_info[maxhandle];

typedef struct {
    unsigned int        nMagicNum1;
    unsigned int        nMagicNum2;
    unsigned int        nOther1[2];
    unsigned char       nOther2[64];
    unsigned char       Sensor[256];
} sensor_config_info_t;

static const struct fdt_property* oplus_get_dts_feature(int handle, char* node_name, char* feature_name)
{
	int index = 0;
	int offset = 0;
	int len = 0;
	char node[16];
	char *device_name = NULL;
	const struct fdt_property *prop = NULL;
	void *fdt = initial_boot_params;

	if (handle >= maxhandle) {
		DEVINFO_LOG("ivalid sensor handle %d\n", handle);
		return NULL;
	}

	for (index = 1; index <= SOURCE_NUM; index++) {
		sprintf(node, "%s_%d", node_name, index);
		offset = fdt_path_offset(fdt, node);
		if (offset < 0) {
			DEVINFO_LOG("get %s fail", node);
			return NULL;
		}

		device_name = (char *) fdt_getprop(fdt, offset, "device_name", &len);
		if (device_name == NULL) {
			DEVINFO_LOG("get device_name prop fail \n");
			return NULL;
		} else {
			DEVINFO_LOG("device_name = %s", device_name);
		}

		if (!strcmp(device_name, sensorlist_info[handle].name)) {
			prop = fdt_get_property(fdt, offset, feature_name, &len);
			if (!prop) {
				DEVINFO_LOG("get prop fail \n");
				return NULL;
			}
			break;
		}
	}
	return prop;
}

static void get_new_arch_info(void)
{
	void *fdt = initial_boot_params;
	int offset = 0;
	int is_support = 0;
	int len = 0;
	char *data = NULL;

	offset = fdt_path_offset(fdt, "/odm/cali_arch");
	if (offset < 0) {
		DEVINFO_LOG("get cali_arch fail");
		return;
	}

	data = (char *)fdt_getprop(fdt, offset, "new-arch-supported", &len);
	if (NULL == data) {
		DEVINFO_LOG("get new-arch-supported fail");
		return;
	} else {
		is_support = fdt32_to_cpu(*(int *)data);
		DEVINFO_LOG("get new-arch-supported = %d", is_support);
	}

	if (1 == is_support) {
		is_support_new_arch = true;
	} else {
		is_support_new_arch = false;
	}
}

static void get_mtk_cali_origin_info(void)
{
	void *fdt = initial_boot_params;
	int offset = 0;
	int mtk_cali_is_support = 0;
	int len = 0;
	char *data = NULL;

	offset = fdt_path_offset(fdt, "/odm/mtk_cali");
	if (offset < 0) {
		DEVINFO_LOG("get cali_arch fail");
		return;
	}

	data = (char *)fdt_getprop(fdt, offset, "mtk-cali-supported", &len);
	if (NULL == data) {
		DEVINFO_LOG("get mtk-cali-supported fail");
		return;
	} else {
		mtk_cali_is_support = fdt32_to_cpu(*(int *)data);
		DEVINFO_LOG("get mtk-cali-supported = %d", mtk_cali_is_support);
	}

	if (1 == mtk_cali_is_support) {
		is_support_mtk_origin_cali = true;
	} else {
		is_support_mtk_origin_cali = false;
	}
}

static void get_acc_gyro_cali_nv_adapt_q_flag(void)
{
	void *fdt = initial_boot_params;
	int offset = 0;
	int is_support = 0;
	int len = 0;
	char *data = NULL;

	offset = fdt_path_offset(fdt, "/odm/cali_nv_adapt_q");
	if (offset < 0) {
		DEVINFO_LOG("get cali_nv_adapt_q fail");
		return;
	}

	data = (char *)fdt_getprop(fdt, offset, "cali_nv_adapt_q", &len);
	if (NULL == data) {
		DEVINFO_LOG("get cali_nv_adapt_q fail");
		return;
	} else {
		is_support = fdt32_to_cpu(*(int *)data);
		DEVINFO_LOG("get cali_nv_adapt_q = %d", is_support);
	}

	if (1 == is_support) {
		acc_cali_adapt_q = true;
		if (!strcmp(sensorlist_info[gyro].name, "bmi160")) {
			gyro_cali_adapt_q = false;
		} else {
			gyro_cali_adapt_q = true;
		}
	} else {
		acc_cali_adapt_q = false;
		gyro_cali_adapt_q = false;
	}
}

static inline int handle_to_sensor(int handle)
{
	int sensor = -1;

	switch (handle) {
	case accel:
		sensor = ID_ACCELEROMETER;
		break;
	case gyro:
		sensor = ID_GYROSCOPE;
		break;
	case als:
		sensor = ID_LIGHT;
		break;
	case ps:
		sensor = ID_PROXIMITY;
		break;
	}
	return sensor;
}

static int read_oplus_custom(void *data)
{
	int ret = -1;
	loff_t pos = 0;
	mm_segment_t fs;
	struct file* pfile = NULL;
	sensor_config_info_t config_info;
	sensor_cali_file_v1_t *data_v1 = NULL;
	sensor_cali_file_v2_t *data_v2 = NULL;

	fs = get_fs();
	set_fs(KERNEL_DS);

	pfile = filp_open(OPLUSCUSTOM_FILE, O_RDONLY | O_TRUNC, 0);
	if (IS_ERR(pfile)) {
		set_fs(fs);
		DEVINFO_LOG("failed to open file %s %p %d\n", OPLUSCUSTOM_FILE, pfile, ret);
		return ret;
	}

	if (!is_support_new_arch) {
		data_v1 = (sensor_cali_file_v1_t *)data;
		if (!data_v1) {
			DEVINFO_LOG("data_v1 NULL\n");
			filp_close(pfile, NULL);
			set_fs(fs);
			return ret;
		}

		ret = vfs_read(pfile, (void *)(&config_info), sizeof(config_info), &pos);
		if (ret != sizeof(sensor_config_info_t)) {
			DEVINFO_LOG("failed to read file %s %p\n", OPLUSCUSTOM_FILE, pfile);
			filp_close(pfile, NULL);
			set_fs(fs);
			return ret;
		}
		filp_close(pfile, NULL);
		set_fs(fs);

		memcpy(data_v1, config_info.Sensor, 256);
	} else {
		data_v2 = (sensor_cali_file_v2_t *)data;
		if (!data_v2) {
			DEVINFO_LOG("data_v2 NULL\n");
			filp_close(pfile, NULL);
			set_fs(fs);
			return ret;
		}

		ret = vfs_read(pfile, (void *)(&config_info), sizeof(config_info), &pos);
		if (ret != sizeof(sensor_config_info_t)) {
			DEVINFO_LOG("failed to read file %s %p\n", OPLUSCUSTOM_FILE, pfile);
			filp_close(pfile, NULL);
			set_fs(fs);
			return ret;
		}
		filp_close(pfile, NULL);
		set_fs(fs);

		memcpy(data_v2, config_info.Sensor, 256);
	}
	DEVINFO_LOG("read success = %d\n", ret);

	return 0;
}

static int sensor_read_oplus_custom(struct cali_data *data)
{
	int ret = 0;
	int index = 0;
	sensor_cali_file_v1_t data_v1;
	sensor_cali_file_v2_t data_v2;

	if (!is_support_new_arch) {
		ret = read_oplus_custom(&data_v1);
		if (ret) {
			DEVINFO_LOG("read_oplus_custom error = %d\n", ret);
			return -EINVAL;
		}
		for (index = 0; index < 3; index++) {
			data->acc_data[index] = data_v1.GsensorData[index];
			data->gyro_data[index] = data_v1.GyroData[index];
		}
		for (index = 0; index < 6; index++) {
			data->ps_cali_data[index] = data_v1.ps_data[index];
		}
		data->als_factor = data_v1.gain_als;
	} else {
		ret = read_oplus_custom(&data_v2);
		if (ret) {
			DEVINFO_LOG("read_oplus_custom error = %d\n", ret);
			return -EINVAL;
		}
		for (index = 0; index < 3; index++) {
			data->acc_data[index] = data_v2.gsensor_data[index];
			data->gyro_data[index] = data_v2.gyro_data[index];
		}
		for (index = 0; index < 6; index++) {
			data->ps_cali_data[index] = data_v2.ps_data[index];
		}
		data->als_factor = data_v2.als_gain;
	}
	DEVINFO_LOG("acc[%d,%d,%d],gyro[%d,%d,%d],ps[%d,%d,%d,%d,%d,%d],als[%d]\n",
		data->acc_data[0], data->acc_data[1], data->acc_data[2],
		data->gyro_data[0], data->gyro_data[1], data->gyro_data[2],
		data->ps_cali_data[0], data->ps_cali_data[1], data->ps_cali_data[2],
		data->ps_cali_data[3], data->ps_cali_data[4], data->ps_cali_data[5],
		data->als_factor);
	return 0;
}

static int init_sensorlist_info(void)
{
	int err = 0;
	int handle = -1;
	int sensor = -1;
	int ret = -1;
	struct sensorInfo_t devinfo;

	for (handle = accel; handle < maxhandle; ++handle) {
		sensor = handle_to_sensor(handle);
		if (sensor < 0) {
			continue;
		}
		err = mtk_nanohub_set_cmd_to_hub(sensor,
				CUST_ACTION_GET_SENSOR_INFO, &devinfo);
		if (err < 0) {
			DEVINFO_LOG("sensor(%d) not register\n", sensor);
			strlcpy(sensorlist_info[handle].name,
				"NULL",
				sizeof(sensorlist_info[handle].name));
			continue;
		}

		DEVINFO_LOG("sensor(%s) register\n", devinfo.name);
		strlcpy(sensorlist_info[handle].name,
			devinfo.name,
			sizeof(sensorlist_info[handle].name));
		ret = 0;
	}
	return ret;
}

static int als_cali_read_func(struct seq_file *s, void *v)
{
	void *p = s->private;

	switch (Ptr2UINT32(p)) {
	case RED_MAX_LUX:
		seq_printf(s, "%d", gdata->red_max_lux);
		break;
	case GREEN_MAX_LUX:
		seq_printf(s, "%d", gdata->green_max_lux);
		break;
	case BLUE_MAX_LUX:
		seq_printf(s, "%d", gdata->blue_max_lux);
		break;
	case WHITE_MAX_LUX:
		seq_printf(s, "%d", gdata->white_max_lux);
		break;
	case CALI_COE:
		seq_printf(s, "%d", gdata->cali_coe);
		break;
	case ROW_COE:
		seq_printf(s, "%d", gdata->row_coe);
		break;
	default:
		seq_printf(s, "not support\n");
	}
	return 0;
}

static ssize_t als_cali_write(struct file *filp, const char *ubuf, size_t cnt, loff_t *data)
{
	char buf[64] = {0};
	void *buf_str = buf;
	long val = 0;
	int ret = 0;
	struct seq_file *s = filp->private_data;
	void *p = s->private;
	int node = Ptr2UINT32(p);

	if (cnt >= sizeof(buf)) {
		return -EINVAL;
	} else {
		if (copy_from_user(buf_str, ubuf, cnt)) {
			return -EFAULT;
		}
	}

	ret = kstrtoul(buf, 0, (unsigned long *)&val);

	switch (node) {
	case RED_MAX_LUX:
		gdata->red_max_lux = val;
		break;
	case GREEN_MAX_LUX:
		gdata->green_max_lux = val;
		break;
	case BLUE_MAX_LUX:
		gdata->blue_max_lux = val;
		break;
	case WHITE_MAX_LUX:
		gdata->white_max_lux = val;
		break;
	case CALI_COE:
		gdata->cali_coe = val;
		break;
	case ROW_COE:
		gdata->row_coe = val;
		break;
	default:
		DEVINFO_LOG("ivalid node type\n");
	}
	return cnt;
}

static int als_cali_open(struct inode *inode, struct file *file)
{
	return single_open(file, als_cali_read_func, PDE_DATA(inode));
}

static const struct file_operations als_cali_para_fops = {
	.owner = THIS_MODULE,
	.open  = als_cali_open,
	.write = als_cali_write,
	.read  = seq_read,
	.release = single_release,
};

static void get_accgyro_cali_version(void)
{
	const struct fdt_property *accgyro_prop = NULL;
	uint32_t acc_thrd_x;
	uint32_t acc_thrd_y;
	uint32_t acc_thrd_z;

	accgyro_prop = oplus_get_dts_feature(accel, "/odm/gsensor", "gyro_cali_version");
	if (accgyro_prop == NULL) {
		gyro_cali_version = 1;
	} else {
		gyro_cali_version = fdt32_to_cpu(*(uint32_t *)accgyro_prop->data);
	}
	DEVINFO_LOG("gyro_cali_version = %d", gyro_cali_version);

	accgyro_prop = oplus_get_dts_feature(accel, "/odm/gsensor", "acc_cali_range");
	if (accgyro_prop == NULL) {
		return;
	} else {
		acc_thrd_x = fdt32_to_cpu(*((uint32_t *)accgyro_prop->data));
		acc_thrd_y = fdt32_to_cpu(*((uint32_t *)accgyro_prop->data + 1));
		acc_thrd_z = fdt32_to_cpu(*((uint32_t *)accgyro_prop->data + 2));
		DEVINFO_LOG("acc range x y z [%u, %u, %u]", acc_thrd_x, acc_thrd_y, acc_thrd_z);
		sprintf(acc_cali_range, "%u %u %u", acc_thrd_x, acc_thrd_y, acc_thrd_z);
	}
}

static void oplus_als_cali_data_init(void)
{
	struct proc_dir_entry *pentry;
	struct oplus_als_cali_data *data = NULL;
	const struct fdt_property *als_ratio_prop = NULL;
	const struct fdt_property *gold_als_factor_prop = NULL;

	if (gdata) {
		DEVINFO_LOG("has been inited\n");
		return;
	}

	data = kzalloc(sizeof(struct oplus_als_cali_data), GFP_KERNEL);
	if (data == NULL) {
		DEVINFO_LOG("kzalloc fail\n");
		return;
	}
	gdata = data;

	als_ratio_prop = oplus_get_dts_feature(als, "/odm/light", "als_ratio");
	if (als_ratio_prop == NULL) {
		gdata->row_coe = 1000;
	} else {
		gdata->row_coe = fdt32_to_cpu(*(int *)als_ratio_prop->data);
	}
	DEVINFO_LOG("row_coe = %d\n", gdata->row_coe);

	gold_als_factor_prop = oplus_get_dts_feature(als, "/odm/light", "gold_als_factor");
	if (gold_als_factor_prop == NULL) {
		gold_als_factor = 1001;
	} else {
		gold_als_factor = fdt32_to_cpu(*(int *)gold_als_factor_prop->data);
	}
	DEVINFO_LOG("gold_als_factor = %d\n", gold_als_factor);

	sensor_proc_dir = proc_mkdir("sensor", NULL);
	if (!sensor_proc_dir) {
		DEVINFO_LOG("can't create proc_sensor proc\n");
		return;
	}

	gdata->proc_oplus_als =  proc_mkdir("als_cali", sensor_proc_dir);
	if (!gdata->proc_oplus_als) {
		DEVINFO_LOG("can't create proc_oplus_als proc\n");
		return;
	}

	pentry = proc_create_data("red_max_lux", S_IRUGO | S_IWUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(RED_MAX_LUX));
	if (!pentry) {
		DEVINFO_LOG("create red_max_lux proc failed.\n");
		return;
	}

	pentry = proc_create_data("green_max_lux", S_IRUGO | S_IWUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(GREEN_MAX_LUX));
	if (!pentry) {
		DEVINFO_LOG("create green_max_lux proc failed.\n");
		return;
	}

	pentry = proc_create_data("blue_max_lux", S_IRUGO | S_IWUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(BLUE_MAX_LUX));
	if (!pentry) {
		DEVINFO_LOG("create blue_max_lux proc failed.\n");
		return;
	}

	pentry = proc_create_data("white_max_lux", S_IRUGO | S_IWUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(WHITE_MAX_LUX));
	if (!pentry) {
		DEVINFO_LOG("create white_max_lux proc failed.\n");
		return;
	}

	pentry = proc_create_data("cali_coe", S_IRUGO | S_IWUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(CALI_COE));
	if (!pentry) {
		DEVINFO_LOG("create cali_coe proc failed.\n");
		return;
	}

	pentry = proc_create_data("row_coe", S_IRUGO, gdata->proc_oplus_als,
		&als_cali_para_fops, UINT2Ptr(ROW_COE));
	if (!pentry) {
		DEVINFO_LOG("create row_coe proc failed.\n");
		return;
	}
}

static void sensor_devinfo_work(struct work_struct *dwork)
{
	int ret = 0;
	int count = 10;
	int index = 0;
	int cfg_data[12] = {0};

	do {
		ret = sensor_read_oplus_custom(g_cali_data);
		if (ret) {
			DEVINFO_LOG("try %d\n", count);
			count--;
			msleep(1000);
		}
	} while (ret && count > 0);

	if (ret) {
		DEVINFO_LOG("fail!\n");
		return;
	}

	/*to make sure scp is up*/
	count = 5;
	do {
		ret = init_sensorlist_info();
		if (ret < 0) {
			DEVINFO_LOG("scp access err , try %d\n", count);
			count--;
			msleep(1000);
		}
	} while (ret < 0 && count > 0);

	/* send cfg to scp*/
	/* dynamic bias: cfg_data[0] ~ cfg_data[2] */
	/* static bias: cfg_data[3] ~ cfg_data[5], now cfg static bias */
	for (index = 3; index < 6; index++) {
		cfg_data[index] = g_cali_data->acc_data[index-3];
	}
	if (!is_support_mtk_origin_cali) {
		ret = mtk_nanohub_cfg_to_hub(ID_ACCELEROMETER, (uint8_t *)cfg_data, sizeof(cfg_data));
		if (ret < 0) {
			DEVINFO_LOG("send acc config fail\n");
		}
	}
	memset(cfg_data, 0, sizeof(int) * 12);

	/*gyro*/
	/* dynamic bias: cfg_data[0] ~ cfg_data[2] */
	/* static bias: cfg_data[3] ~ cfg_data[5], now cfg static bias */
	for (index = 3; index < 6; index++) {
		cfg_data[index] = g_cali_data->gyro_data[index-3];
	}
	if (!is_support_mtk_origin_cali) {
		ret = mtk_nanohub_cfg_to_hub(ID_GYROSCOPE, (uint8_t *)cfg_data, sizeof(cfg_data));
		if (ret < 0) {
			DEVINFO_LOG("send gyro config fail\n");
		}
	}
	memset(cfg_data, 0, sizeof(int) * 12);

	/*ps*/
	for (index = 0; index < 6; index++) {
		cfg_data[index] = g_cali_data->ps_cali_data[index];
	}
	if (!is_support_mtk_origin_cali) {
		ret = mtk_nanohub_cfg_to_hub(ID_PROXIMITY, (uint8_t *)cfg_data, sizeof(cfg_data));
		if (ret < 0) {
			DEVINFO_LOG("send ps config fail\n");
		}
	}
	memset(cfg_data, 0, sizeof(int) * 12);

	/*light*/
	cfg_data[0] = g_cali_data->als_factor;
	if (!is_support_mtk_origin_cali) {
		ret = mtk_nanohub_cfg_to_hub(ID_LIGHT, (uint8_t *)cfg_data, sizeof(cfg_data));
		if (ret < 0) {
			DEVINFO_LOG("send light config fail\n");
		}
	}

	oplus_als_cali_data_init();
	get_accgyro_cali_version();
	get_acc_gyro_cali_nv_adapt_q_flag();

	DEVINFO_LOG("success \n");
}

static int sensor_feature_read_func(struct seq_file *s, void *v)
{
	void *p = s->private;

	switch (Ptr2UINT32(p)) {
	case IS_SUPPROT_HWCALI:
		if (!strcmp(sensorlist_info[ps].name, "tcs3701")) {
			seq_printf(s, "%d", 1);
		} else if (!strcmp(sensorlist_info[ps].name, "tmd2755x12")) {
			seq_printf(s, "%d", 1);
		} else {
			seq_printf(s, "%d", 0);
		}
		break;
	case IS_IN_FACTORY_MODE:
		seq_printf(s, "%d", 1);
		break;
	case IS_SUPPORT_NEW_ARCH:
		seq_printf(s, "%d", is_support_new_arch);
		break;
	case IS_SUPPORT_MTK_ORIGIN_CALI:
		seq_printf(s, "%d", is_support_mtk_origin_cali);
		break;
	case GYRO_CALI_VERSION:
		seq_printf(s, "%d", gyro_cali_version);
		break;
	case ACC_CALI_RANGE:
		seq_printf(s, "%s", acc_cali_range);
		break;
	case GYRO_CALI_ADAPT_Q:
		seq_printf(s, "%d", gyro_cali_adapt_q);
		break;
	case ACC_CALI_ADAPT_Q:
		seq_printf(s, "%d", acc_cali_adapt_q);
		break;
	case GOLD_ALS_FACTOR:
		seq_printf(s, "%d", gold_als_factor);
		break;
	default:
		seq_printf(s, "not support chendai\n");
	}
	return 0;
}

static int sensor_feature_open(struct inode *inode, struct file *file)
{
	return single_open(file, sensor_feature_read_func, PDE_DATA(inode));
}

static const struct file_operations Sensor_info_fops = {
	.owner = THIS_MODULE,
	.open  = sensor_feature_open,
	.read  = seq_read,
	.release = single_release,
};

static int oplus_sensor_feature_init(void)
{
	static const struct {
		const char *name;
		int node;
	} nodes[] = {
		{ "is_support_hwcali", IS_SUPPROT_HWCALI },
		{ "is_support_new_arch", IS_SUPPORT_NEW_ARCH },
		{ "is_support_mtk_origin_cali", IS_SUPPORT_MTK_ORIGIN_CALI },
		{ "is_in_factory_mode", IS_IN_FACTORY_MODE },
		{ "gyro_cali_version", GYRO_CALI_VERSION },
		{ "acc_cali_range", ACC_CALI_RANGE },
		{ "gyro_cali_adapt_q", GYRO_CALI_ADAPT_Q },
		{ "acc_cali_adapt_q", ACC_CALI_ADAPT_Q },
		{ "gold_als_factor", GOLD_ALS_FACTOR },
	};
	struct proc_dir_entry *oplus_sensor;
	int i;

	oplus_sensor = proc_mkdir("oplusSensorFeature", NULL);
	if (!oplus_sensor) {
		DEVINFO_LOG("proc_mkdir err\n ");
		return -ENOMEM;
	}

	for (i = 0; i < ARRAY_SIZE(nodes); i++) {
		if (!proc_create_data(nodes[i].name, S_IRUGO, oplus_sensor,
				&Sensor_info_fops, UINT2Ptr(nodes[i].node))) {
			DEVINFO_LOG("%s err\n ", nodes[i].name);
			return -ENOMEM;
		}
	}
	return 0;
}

static int scp_ready_event(struct notifier_block *this,
    unsigned long event, void *ptr)
{

	if (event == SCP_EVENT_READY) {
		DEVINFO_LOG(" receiver SCP_EVENT_READY event send cfg data\n ");
		schedule_delayed_work(&parameter_work, msecs_to_jiffies(100));
	}

	return NOTIFY_DONE;
}

static struct notifier_block scp_ready_notifier = {
	.notifier_call = scp_ready_event,
};

static int __init sensor_devinfo_init(void)
{
	int ret = 0;

	get_new_arch_info();
	get_mtk_cali_origin_info();

	ret = oplus_sensor_feature_init();
	if (ret != 0) {
		DEVINFO_LOG("oplus_sensor_feature_init err\n ");
		return -ENOMEM;
	}

	g_cali_data = kzalloc(sizeof(struct cali_data), GFP_KERNEL);
	if (!g_cali_data) {
		DEVINFO_LOG("kzalloc err\n ");
		return -ENOMEM;
	}
	/*init parameter*/
	INIT_DELAYED_WORK(&parameter_work, sensor_devinfo_work);
	schedule_delayed_work(&parameter_work, msecs_to_jiffies(100));
	scp_A_register_notify(&scp_ready_notifier);

	return 0;
}

late_initcall(sensor_devinfo_init);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Murphy");
