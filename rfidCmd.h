#ifndef __RFIDCMD_H__
#define __RFIDCMD_H__

//头文件添加
#include <stdio.h>
#include <fcntl.h> 
#include <unistd.h>
#include <termios.h> 
#include <sys/types.h>
#include <sys/select.h>
#include <stdlib.h>

#include <netdb.h>
#include <string.h>
#include <errno.h>


//定义全局变量
extern unsigned char cardid[4];
extern unsigned char DataBfr[16];
extern unsigned char KEYA_BUF[6];
extern unsigned char KEYB_BUF[6];




/* 初始化串口 */
void init_tty(int fd);
/*计算校验和*/
unsigned char CalBCC(unsigned char *buf, int n);
//“请求”
int PiccRequest(int fd);
/*防碰撞，获取范围内最大ID*/
int PiccAnticoll(int fd);
//选择
int PiccSelect(int fd);
//挂起
int PiccHalt(int fd);
//证实
int PiccAuthKey(int fd,int block_num,unsigned char KeyAB);
int PiccRead(int fd,unsigned char block_num,unsigned char DataReadBuf[]);
int PiccWrite(int fd,unsigned char block_num,unsigned char DataWriteBuf[]);


#endif