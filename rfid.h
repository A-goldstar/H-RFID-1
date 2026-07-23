#ifndef __RFID_H__
#define __RFID_H__

//å®å®šä¹?
#define DEV_PATH   "/dev/ttySAC1"
#define KEYA		0x60
#define KEYB		0x61


/*
	rfid_ready å®Œæˆ è¯·æ±‚ é˜²ç¢°æ’?é€‰æ‹© æŒ‚èµ· è¯å®ç­‰ä¸€ç³»åˆ—æ“ä½œï¼Œä½¿å¡è¿›å…¥å°±ç»ªæ€?æˆåŠŸå°±å¯ä»¥å°±è¡Œè¯»å†™æ•°æ®äº†)
	
*/
int readyRfid(unsigned char block_num);


//æ‰“å¼€ä¸²å£ï¼Œå¹¶åˆå§‹åŒ?
int ttyInit();

int RFID_Get_ID(void);
int RFID_ReadData(unsigned char *ReadDataBuf,unsigned char block_num);
int RFID_WriteData(unsigned char *WriteDataBuf,unsigned char block_num);
int RfidWriteName(unsigned char *name);          // Ğ´ĞÕÃûµ½¿é4
int RfidWriteBalance(unsigned short balance);    // Ğ´Óà¶îµ½¿é5£¨µ¥Î»£º·Ö£©
int RfidReadName(unsigned char *name);           // ¶ÁĞÕÃû
unsigned short RfidReadBalance(void);            // ¶ÁÓà¶î

#endif