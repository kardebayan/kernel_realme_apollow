/************************************************************************************
 **OPLUS Mobile Comm Corp
 ** File: - kernel-4.4\drivers\soc\oplus\oplus_custom\oplus_custom.c
 ** OPLUS_BUG_STABILITY
 ** Copyright (C), 2008-2017, OPLUS Mobile Comm Corp., Ltd
 **
 ** Description:
 **      oplus_custom.c (sw23)
 **
 ** Version: 1.0
 ** Date created: 18:03:11,07/02/2017
 ** TAG: BSP.bootloader.bootflow
 ** --------------------------- Revision History: --------------------------------
 **  <author>      <data>            <desc>
 **  Bin.Li       2017/05/25        create the file
 **  Bin.Li       2017/05/27        Add for 6763 oplus_custom path
 ************************************************************************************/
#include <linux/sched.h>
#include <asm/uaccess.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/syscalls.h>
#include <linux/unistd.h>

#include <soc/oplus/oplus_custom.h>


/////////////////////////////////////////////////////////////

#define OPLUSCUSTOM_FILE "/dev/block/by-name/oplus_custom"

#define OPLUSCUSTOM_SYNC_TIME 1000

struct opluscustom_data{
	struct delayed_work 		sync_work;
	//struct mutex 				wr_lock;
	int 						change_flag;
	int 						inited;
	unsigned int				tryTime;
	struct proc_dir_entry 		*proc_oplusCustom;
	TOplusCustConfigInf 			ConfigInf;
};

static struct opluscustom_data *gdata = NULL;

static int opluscustom_read(struct opluscustom_data *data)
{
    struct file* pfile = NULL;
	TOplusCustConfigInf *pConfigInf = &data->ConfigInf;
	loff_t pos = 0;
	mm_segment_t fs;
	int rc = -1;

	fs = get_fs();
	set_fs(KERNEL_DS);

	if(NULL == pfile){
		//pfile = filp_open(OPLUSCUSTOM_FILE, O_RDONLY|O_TRUNC, 0);
		pfile = filp_open(OPLUSCUSTOM_FILE, O_RDWR|O_TRUNC, 0);
	}
	if(IS_ERR(pfile)){
		printk("error occured while opening file %s %p\n",OPLUSCUSTOM_FILE,pfile);
		set_fs(fs);
		rc = (int)IS_ERR(pfile);
		return rc;
	}
	//char * buf;
	rc = vfs_read(pfile, (void *)pConfigInf, sizeof(*pConfigInf), &pos);
	if(rc != sizeof(*pConfigInf))
	{
		filp_close(pfile, NULL);
		set_fs(fs);
		return rc;
	}
	filp_close(pfile, NULL);
	set_fs(fs);

	if(D_OPLUS_CUST_PART_MAGIC_NUM != pConfigInf->nMagicNum1)
	{
		printk("opluscustom_read OPLUS_CUSTOM partition is illegal nMagicNum1:0x%x!\n", pConfigInf->nMagicNum1);
#if 0	//lfc del for new cdt
		rc = -2;
		return rc;
#endif
	}
	if(D_OPLUS_CUST_PART_CONFIG_MAGIC_NUM != pConfigInf->nMagicNum2)
	{
		printk("opluscustom_read OPLUS_CUSTOM partition with error config magic number nMagicNum2:0x%x!\n", pConfigInf->nMagicNum1);
#if 0	//lfc del for new cdt
		rc = -3;
		return rc;
#endif
	}
	return 0;
}

static int opluscustom_write(struct opluscustom_data *data)
{
    struct file* pfile = NULL;
	TOplusCustConfigInf *pConfigInf = &data->ConfigInf;
	loff_t pos = 0;
	mm_segment_t fs;
	int rc = -1;

	if(D_OPLUS_CUST_PART_MAGIC_NUM != pConfigInf->nMagicNum1)
	{
		printk("opluscustom_write magic num is illegal nMagicNum1:0x%x!\n", pConfigInf->nMagicNum1);
#if 0	//lfc del for new cdt
		rc = -2;
		return rc;
#endif
	}
	if(D_OPLUS_CUST_PART_CONFIG_MAGIC_NUM != pConfigInf->nMagicNum2)
	{
		printk("opluscustom_write magic num is illegal nMagicNum2:0x%x!\n", pConfigInf->nMagicNum2);
#if 0	//lfc del for new cdt
		rc = -3;
		return rc;
#endif
	}

	fs = get_fs();
	set_fs(KERNEL_DS);

	if(NULL == pfile){
		pfile = filp_open(OPLUSCUSTOM_FILE, O_RDWR, 0);
	}
	if(IS_ERR(pfile)){
		printk("error occured while opening file %s\n",OPLUSCUSTOM_FILE);
		set_fs(fs);
		return rc;
	}

	rc = vfs_write(pfile, (void *)pConfigInf, sizeof(*pConfigInf), &pos);
	if(rc != sizeof(*pConfigInf))
	{
		filp_close(pfile, NULL);
		set_fs(fs);
		return rc;
	}
	filp_close(pfile, NULL);
	set_fs(fs);
	return 0;
}

static void oplus_custome_sync_work(struct work_struct *work)
{
	int change_flag_old = 0;
	int rc = 0;
	struct delayed_work *dwork = to_delayed_work(work);
	struct opluscustom_data *data =
		container_of(dwork, struct opluscustom_data, sync_work);

	printk("oplus_custome_sync_work is called\n");
	if(!data->inited){
		if(data->tryTime > 100){
			printk("oplus_custome_sync_work:timeout tryTime = %d\n",data->tryTime);
			return;
		}
		if(ksys_access(OPLUSCUSTOM_FILE, 0) != 0) {
			printk("oplus_custome_sync_work: file %s is no exit",OPLUSCUSTOM_FILE);

			data->tryTime++;
			schedule_delayed_work(&data->sync_work, msecs_to_jiffies(OPLUSCUSTOM_SYNC_TIME));
			return;
		}
		rc = opluscustom_read(data);
		printk("oplus_custome_sync_work:rc = %d\n",rc);
		if(rc == 0){
			data->inited = 1;
		}else {
			data->tryTime++;
			schedule_delayed_work(&data->sync_work, msecs_to_jiffies(OPLUSCUSTOM_SYNC_TIME));
			return;
		}
	}
	if(data->change_flag > 0){
		change_flag_old = data->change_flag;
		opluscustom_write(data); //sync back
		data->change_flag -= change_flag_old;
		if(data->change_flag < 0){
			printk("oplus_custome_sync_work erro data->change_flag can not < 0 \n");
		}
	}
	if(data->change_flag > 0)
		schedule_delayed_work(&data->sync_work, msecs_to_jiffies(OPLUSCUSTOM_SYNC_TIME));
}

static int opluscustom_sync_init(void)
{
	int rc = -1;
	struct opluscustom_data *data = NULL;

	if(gdata){
		printk("%s:just can be call one time\n",__func__);
		return 0;
	}

	data = kzalloc(sizeof(struct opluscustom_data),GFP_KERNEL);
	if(data == NULL)
	{
		rc = -ENOMEM;
		printk("%s:kzalloc fail %d\n",__func__,rc);
		return rc;
	}
	//mutex_init(&data->wr_lock);
	INIT_DELAYED_WORK(&data->sync_work, oplus_custome_sync_work);
	gdata = data;
	schedule_delayed_work(&data->sync_work, msecs_to_jiffies(OPLUSCUSTOM_SYNC_TIME));
	return 0;
}

////////////////////////////////////////////////////////////

static ssize_t Sensor_read_proc(struct file *file, char __user *buf,
		size_t count,loff_t *off)
{
	char page[256] = {0};
	int len = 0;

	if(!gdata){
		return -ENOMEM;
	}

	if(!gdata->inited){
		return -ENOENT;
	}

	if((SENSOR_BUF_SIZE - *off > 256) || (SENSOR_BUF_SIZE - *off < 0)){
		return len;
	}

	len = SENSOR_BUF_SIZE;

	if(len > *off)
		len -= *off;
	else{
		len = 0;
		return len;
	}
	if(SENSOR_BUF_SIZE - *off > 0){
		memcpy(page,&gdata->ConfigInf.Sensor[*off],SENSOR_BUF_SIZE - *off);
		if(copy_to_user(buf,page,(len < count ? len : count))){
			return -EFAULT;
		}
	}
	*off += len < count ? len : count;
	return (len < count ? len : count);
}


static ssize_t Sensor_write_proc(struct file *file, const char __user *buf,
		size_t count, loff_t *off)

{
	char page[256] = {0};
	int i;

	if(!gdata){
		return -ENOMEM;
	}

	if(!gdata->inited){
		return -ENOENT;
	}

	if((SENSOR_BUF_SIZE - *off > 256) || (SENSOR_BUF_SIZE - *off < 0)){
		return 0;
	}

	if (count > 256)
		count = 256;

	if(count > *off)
		count -= *off;
	else{
		count = 0;
		return count;
	}

 	if( count > 0){
		if (copy_from_user(page, buf, count))
			return -EFAULT;
		for(i = *off;i < SENSOR_BUF_SIZE;i++){
			if(gdata->ConfigInf.Sensor[i] != page[i]){
				memcpy(&gdata->ConfigInf.Sensor[*off],page,count);
				gdata->change_flag++;
				if(gdata->change_flag == 1){
					schedule_delayed_work(&gdata->sync_work, msecs_to_jiffies(OPLUSCUSTOM_SYNC_TIME));
				}
				break;
			}
		}
		*off += count;
 	}

	return count;
}


static struct file_operations Sensor_proc_fops = {
	.read = Sensor_read_proc,
	.write = Sensor_write_proc,
};

static int __init opluscustom_init(void)
{
	int rc = 0;
	struct proc_dir_entry *pentry;

	rc = opluscustom_sync_init();
	if(rc < 0)
		return rc;



	if(gdata == NULL)
	{
		return rc;
	}

	if(gdata->proc_oplusCustom){
		printk("proc_oplusCustom has alread inited\n");
		return 0;
	}

	gdata->proc_oplusCustom = proc_mkdir("oplusCustom", NULL);
	if(!gdata->proc_oplusCustom) {
		pr_err("can't create oplusCustom proc\n");
		rc = -EFAULT;
		return rc;
	}
	pentry = proc_create("Sensor", 0664, gdata->proc_oplusCustom,
		&Sensor_proc_fops);
	if(!pentry) {
		pr_err("create Sensor proc failed.\n");
		rc = -EFAULT;
		return rc;
	}
	return 0;

}



//module_init(opluscustom_init);

late_initcall(opluscustom_init);

MODULE_DESCRIPTION("OPLUS custom version");
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Joshua <gyx@oplus.com>");
