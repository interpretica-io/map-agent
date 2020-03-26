/*
 * default_steer.h - default steering rules header and definitions
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef DEFAULT_RULES_H
#define DEFAULT_RULES_H

#define RSSI_LOW_STEER_THRESHOLD	-68	/* in dBm */
#define RSSI_HYSTERESIS                 5	/* counter */
#define NBR_SNR_DIFF_8DB                8	/* in dB */
#define RSSI_LOW_MARGIN                 3	/* in +-dBm */

struct steer_param_rssi {
	int low;    /** maps to config name: rssi.threshold */
	int margin; /** low rssi +-range */
	int H;      /** hysteresis (num times rssi in low margin) */
	int diffsnr;/** steer if target BSS better by this dB */
};

#define BSSLOAD_HIGH_STEER_THRESHOLD	70      /* in % */
#define BSSLOAD_NUM_STAS		15	/* count */
#define BSSLOAD_STA_TXPER		5	/* in % */
#define BSSLOAD_STA_RXPER		5	/* in % */
#define BSSLOAD_STA_THPUT		3	/* in Mbps */
#define BSSLOAD_HYSTERESIS		10	/* in secs */
#define BSSLOAD_STEER_INVERVAL		600     /* in secs */

struct steer_param_bssload {
	int high;        /** maps to config name: bssload.threshold */
	int numstas;     /** number of stas */
	int txper;       /** Tx PER % */
	int rxper;       /** Rx PER % */
	int thput;       /** STA's latest estimated throughput max(tx,rx) */
	int H;           /** hysteresis (how long above params continuously true) */
	int diffsnr;     /** steer if target BSS within this dB range */
};

#endif /* DEFAULT_RULES_H */
