/* Broadcom BTE component, licensed under the Apache License, Version 2.0 (see NOTICE in this directory). */
#line 1
#ifndef BTE_BTA_PBC_API_H
#define BTE_BTA_PBC_API_H

/*******************************************************************************
 * types
 */

#ifdef __cplusplus
	extern "C" {
#endif

typedef struct
{
	char unsigned	at_0x00[4];	// size 0x04, offset 0x00
	void			*at_0x04;	// size 0x04, offset 0x04
	char unsigned	at_0x08[4]; // size 0x04, offset 0x08
} tBTA_PBC_CFG;

#ifdef __cplusplus
	}
#endif

#endif // BTE_BTA_PBC_API_H
