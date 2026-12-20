obj-y     +=  oplus_fp_common.o fingerprint_event.o
ccflags-$(CONFIG_OPLUS_FINGERPRINT_GKI_DISABLE) += -DFINGERPRINT_GKI_DISABLE
### Platform marco
ifeq ($(CONFIG_OPLUS_FINGERPRINT_MTK),y)
ccflags-y += -DMTK_PLATFORM
endif
