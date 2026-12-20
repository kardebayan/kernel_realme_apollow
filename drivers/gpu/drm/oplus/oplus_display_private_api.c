/***************************************************************
** Copyright (C),  2018,  OPLUS Mobile Comm Corp.,  Ltd
** File : oplus_display_private_api.h
** Description : oplus display private api implement
** Version : 1.0
** Date : 2018/03/20
**
** ------------------------------- Revision History: -----------
**  <author>        <data>        <version >        <desc>
**   Hu.Jie          2018/03/20        1.0           Build this moudle
**   Guo.Ling        2018/10/11        1.1           Modify for SDM660
**   Guo.Ling        2018/11/27        1.2           Modify for mt6779
**   Li.Ping         2019/11/18        1.3           Modify for mt6885
******************************************************************/
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/sysfs.h>
#include <drm/drmP.h>
#include <drm/drm_crtc.h>

extern struct drm_device *get_drm_device(void);
extern int mtk_crtc_mipi_freq_switch(struct drm_crtc *crtc, unsigned int en,
			unsigned int userdata);
extern int mtk_crtc_osc_freq_switch(struct drm_crtc *crtc, unsigned int en,
			unsigned int userdata);

unsigned long osc_mode = 0;
unsigned long mipi_hopping_mode = 0;

static ssize_t oplus_display_get_osc(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
        printk(KERN_INFO "osc_mode = %lu\n", osc_mode);

        return sprintf(buf, "%lu\n", osc_mode);
}

static ssize_t oplus_display_set_osc(struct kobject *kobj,
                struct kobj_attribute *attr,
                const char *buf, size_t count) {
	struct drm_crtc *crtc = NULL;
	unsigned int temp_save = 0;
	int ret = 0;
	struct drm_device *ddev = get_drm_device();
	if (!ddev) {
		printk(KERN_ERR "find ddev fail\n");
		return 0;
	}

	ret = kstrtouint(buf, 10, &temp_save);
	printk(KERN_INFO "osc mode = %d\n", temp_save);

	crtc = list_first_entry(&(ddev)->mode_config.crtc_list,
				typeof(*crtc), head);
	if (IS_ERR_OR_NULL(crtc)) {
		printk(KERN_ERR "find crtc fail\n");
		return 0;
	}

	mtk_crtc_osc_freq_switch(crtc, temp_save, 0);
	osc_mode = temp_save;

	return count;
}

static ssize_t oplus_display_get_mipi_hopping(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
        printk(KERN_INFO "mipi_hopping_mode = %lu\n", mipi_hopping_mode);

        return sprintf(buf, "%lu\n", mipi_hopping_mode);
}

static ssize_t oplus_display_set_mipi_hopping(struct kobject *kobj,
                struct kobj_attribute *attr,
                const char *buf, size_t count) {
	struct drm_crtc *crtc = NULL;
	unsigned int temp_save = 0;
	int ret = 0;
	struct drm_device *ddev = get_drm_device();
	if (!ddev) {
		printk(KERN_ERR "find ddev fail\n");
		return 0;
	}

	ret = kstrtouint(buf, 10, &temp_save);
	printk(KERN_INFO "mipi_hopping_mode = %d\n", temp_save);

	crtc = list_first_entry(&(ddev)->mode_config.crtc_list,
				typeof(*crtc), head);
	if (IS_ERR_OR_NULL(crtc)) {
		printk(KERN_ERR "find crtc fail\n");
		return 0;
	}

	mtk_crtc_mipi_freq_switch(crtc, temp_save, 0);
	mipi_hopping_mode = temp_save;
	mtk_crtc_osc_freq_switch(crtc, mipi_hopping_mode, 0);
	return count;
}
static struct kobject *oplus_display_kobj;
static struct kobj_attribute dev_attr_osc = __ATTR(osc, S_IRUGO|S_IWUSR, oplus_display_get_osc, oplus_display_set_osc);
static struct kobj_attribute dev_attr_mipi_hopping = __ATTR(mipi_hopping, S_IRUGO|S_IWUSR, oplus_display_get_mipi_hopping, oplus_display_set_mipi_hopping);

static struct attribute *oplus_display_attrs[] = {
	&dev_attr_osc.attr,
	&dev_attr_mipi_hopping.attr,
	NULL,	/* need to NULL terminate the list of attributes */
};

static struct attribute_group oplus_display_attr_group = {
	.attrs = oplus_display_attrs,
};

static int __init oplus_display_private_api_init(void)
{
	int retval = 0;

	oplus_display_kobj = kobject_create_and_add("oplus_display", kernel_kobj);
	if (!oplus_display_kobj)
		return -ENOMEM;

	/* Create the files associated with this kobject */
	retval = sysfs_create_group(oplus_display_kobj, &oplus_display_attr_group);
	if (retval)
		kobject_put(oplus_display_kobj);

	return retval;
}

static void __exit oplus_display_private_api_exit(void)
{
	kobject_put(oplus_display_kobj);
}

module_init(oplus_display_private_api_init);
module_exit(oplus_display_private_api_exit);
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Hujie <hujie@oplus.com>");
