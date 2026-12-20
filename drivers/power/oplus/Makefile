ccflags-y += -DOPLUS_FEATURE_CHG_BASIC
subdir-ccflags-y += -DOPLUS_FEATURE_CHG_BASIC
subdir-ccflags-y += -I$(srctree)/$(src)

MTK_PLATFORM := $(subst ",,$(CONFIG_MTK_PLATFORM))
subdir-ccflags-y += -I$(srctree)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include
subdir-ccflags-y += -I$(srctree)/drivers/misc/mediatek/include/mt-plat
subdir-ccflags-y += -I$(srctree)/drivers/misc/mediatek/pmic/include
subdir-ccflags-y += -I$(srctree)/drivers/misc/mediatek/typec/tcpc/inc
subdir-ccflags-y += -I$(srctree)/drivers/power/supply/mediatek/misc/

obj-y	+= oplus_charger.o
obj-y	+= oplus_gauge.o
obj-y	+= oplus_vooc.o
obj-y	+= oplus_adapter.o
obj-y	+= oplus_chg_track.o
obj-y	+= oplus_quirks.o
obj-y	+= oplus_wireless.o
obj-y	+= oplus_short.o
obj-y	+= oplus_debug_info.o
obj-y	+= oplus_chg_ops_manager.o
obj-y	+= oplus_pps.o
obj-y	+= oplus_pps_ops_manager.o
obj-y	+= oplus_configfs.o
obj-y	+= oplus_chg_voter.o
obj-y	+= oplus_chg_core.o
obj-y	+= oplus_chg_comm.o

obj-y	+= charger_ic/oplus_battery_mtk6833R.o
obj-y	+= charger_ic/oplus_usbtemp.o
obj-y	+= charger_ic/oplus_switching.o
obj-y	+= charger_ic/oplus_short_ic.o
obj-y	+= gauge_ic/oplus_bq27541.o
obj-y	+= voocphy/oplus_voocphy.o
obj-y	+= voocphy/oplus_sc8547.o
obj-y	+= vooc_ic/oplus_vooc_fw.o
