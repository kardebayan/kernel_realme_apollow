/* SPDX-License-Identifier: GPL-2.0-only  */
/*
 * Copyright (C) 2018-2020 Oplus. All rights reserved.
 */
#ifndef SENSOR_DEVINFO_H
#define SENSOR_DEVINFO_H

typedef struct {//old struct
    int prox_ne;
    int prox_sw;
    int ges_offset_n;
    int ges_offset_e;
    int ges_offset_s;
    int ges_offset_w;
    int GsensorData[3];
    int prox_offset_L;
    int prox_offset_H;
    int gain_als;
    int GyroData[3];
    union {
        struct {
            int ps0_offset;
            int ps0_value;
            int ps0_distance_delta;
            int ps1_offset;
            int ps1_value;
            int ps1_distance_delta;
        };
        struct {
            int ps_low_offset;
            int ps_normal_offset;
            int ps_low;
            int ps_normal;
            int dump1;
            int dump2;
        };
        int ps_data[6];
    };
	int baro_cali_offset;
	int nReserve[42];
} sensor_cali_file_v1_t;

typedef struct {//new struct
    union {
        struct {
            int ps0_offset;
            int ps0_mean;
            int ps0_distance_delta;
            int ps1_offset;
            int ps1_mean;
            int ps1_distance_delta;
            int double_ps_reserve[4];
        };
        struct {
            int ps_low_offset;
            int ps_normal_offset;
            int ps_low;
            int ps_normal;
            int underlcd_ps_reserve[6];
        };
        int ps_data[10];
    };
    int als_gain;
    int als_reserve[9];
    int gsensor_data[3];
    int gsensor_reserve[7];
    int gyro_data[3];
    int gyro_reserve[7];
    int cct_cali_data[6];
    int cct_reserve[4];
    int rear_als_gain;
    int rear_als_reserve[9];
	int baro_cali_offset;
	int nReserve[13];
} sensor_cali_file_v2_t;


struct cali_data {
    int acc_data[6];
    int gyro_data[6];
    union {
        struct {
            int ps0_offset;
            int ps0_value;
            int ps0_distance_delta;
            int ps1_offset;
            int ps1_value;
            int ps1_distance_delta;
        };
        struct {
            int ps_low_offset;
            int ps_normal_offset;
            int ps_low;
            int ps_normal;
            int nReserve[2];
        };
        int ps_cali_data[6];
    };
    int als_value;
    int als_factor;
    int cct_cali_data[6];
    int rear_als_value;
    int rear_als_factor;
	int baro_cali_offset;
};

struct oplus_als_cali_data {
    int red_max_lux;
    int green_max_lux;
    int blue_max_lux;
    int white_max_lux;
    int cali_coe;
    int row_coe;
    struct proc_dir_entry         *proc_oplus_als;
};

#endif //SENSOR_DEVINFO_H
