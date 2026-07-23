#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>

#include "rfid.h"
#include "rfidCmd.h"


unsigned char KEYA_BUF[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};//默认初始密码为全为1
unsigned char KEYB_BUF[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};//默认初始密码为全为1




/*
	rfid_ready 完成 请求 防碰撞 选择 挂起 证实等一系列操作，使卡进入就绪态(成功就可以就行读写数据了)
	
*/
int readyRfid(unsigned char block_num)
{
	int ret, i;
	int fd;


	fd = open(DEV_PATH, O_RDWR | O_NOCTTY | O_NONBLOCK);
	if (fd < 0)
	{
		fprintf(stderr, "Open Gec6818_ttySAC1 fail!\n");
		return -1;
	}
	//初始化串口
	init_tty(fd);

  //选择将数据写到哪个块
	//block_num = 4;
	while(1)
	{
		printf("Start.............. (fd=%d)\n", fd); fflush(stdout);
		//请求天线范围的卡
		if ( PiccRequest(fd) ) //成功  ---》0
		{
			sleep(2);
			printf("1 The request failed!\n");
			continue;
		}
		usleep(30*1000);
		//进行防碰撞，获取天线范围内最大的ID
		if( PiccAnticoll(fd) )
		{
			printf("2 RFID PiccAnticoll failed\n");
			continue;
		}

		usleep(30*1000);

		if( PiccSelect(fd) )
		{
			printf("3 PiccSelect failed\n");
			continue;
		}

		usleep(30*1000);

		if( PiccAuthKey( fd,  block_num, KEYA))
		{
			printf("4 PiccAuthKey KEYA failed now try KEYB\n");
				
			//请求天线范围的卡
			if ( PiccRequest(fd) )
			{
				printf("5 The request failed!\n");
				continue;
			}
			//进行防碰撞，获取天线范围内最大的ID
			if( PiccAnticoll(fd) )
			{
				printf("6 RFID PiccAnticoll failed\n");
				continue;
			}
			if( PiccSelect(fd) )
			{
				printf("7 PiccSelect failed\n");
				continue;
			}
			if( PiccAuthKey( fd,  block_num, KEYB) )
			{
				printf("8 PiccAuthKey failed\n");
				continue;
			}
		}

		return fd;	
	}   
	
}



int RFID_ReadData(unsigned char *ReadDataBuf,unsigned char block_num)
{
	int fd,r;
	while(1)
	{
		fd = readyRfid(block_num);
		if(fd == -1)
		{
			continue;
		}	
		usleep(3000);
		
		
		r = PiccRead(fd , block_num,ReadDataBuf);
		usleep(3000);
		if(r == -1)
		{
			continue;
		}
			
		
		close(fd);
		return 0;
	}
}

int RFID_WriteData(unsigned char *WriteDataBuf,unsigned char block_num)
{
	int fd,r;
	while(1)
	{
		fd = readyRfid(block_num);
		if(fd == -1)
		{
			continue;
		}	
		usleep(3000);
		
		
		r = PiccWrite(fd,block_num,WriteDataBuf);
		usleep(3000);
		if(r == -1)
		{
			continue;
		}
			
		
		close(fd);
		return 0;
	}
}

int RFID_Get_ID(void)
{
	unsigned char ReadBuf[16]={0};
	RFID_ReadData(ReadBuf,1);
	return (cardid[3]<<24) | (cardid[2]<<16) | (cardid[1]<<8) | cardid[0];
}

// 写姓名（全拼）到块4，自动填充 '\0' 至16字节
int RfidWriteName(unsigned char *name)
{
    unsigned char buf[16];
    int len = strlen((char*)name);
    memset(buf, 0, 16);
    if (len > 16) len = 16;
    memcpy(buf, name, len);
    return RFID_WriteData(buf, 4);
}

// 写余额（单位：分）到块5的前2字节（小端模式）
int RfidWriteBalance(unsigned short balance)
{
    unsigned char buf[16] = {0};
    buf[0] = balance & 0xFF;      // 低字节
    buf[1] = (balance >> 8) & 0xFF; // 高字节
    return RFID_WriteData(buf, 5);
}

// 读姓名（从块4读取，返回字符串）
int RfidReadName(unsigned char *name)
{
    unsigned char buf[16];
    int ret = RFID_ReadData(buf, 4);
    if (ret == 0)
    {
        memcpy(name, buf, 16);
        name[15] = '\0'; // 确保字符串结束
    }
    return ret;
}

// 读余额（从块5前2字节，单位：分）
unsigned short RfidReadBalance(void)
{
    unsigned char buf[16];
    if (RFID_ReadData(buf, 5) == 0)
    {
        return (unsigned short)(buf[0] | (buf[1] << 8));
    }
    return 0;
}


