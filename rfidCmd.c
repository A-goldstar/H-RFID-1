#include"rfidCmd.h"
#include<stdio.h>
#include<errno.h>


//定义全局变量
unsigned char cardid[4];
unsigned char KEYA_BUF[6];
unsigned char KEYB_BUF[6];
unsigned char DataBfr[16];

/* 初始化串口 */
void init_tty(int fd)
{    
	//声明设置串口的结构体
	struct termios termios_new;
	//先清空该结构体
	bzero( &termios_new, sizeof(termios_new));
	//	cfmakeraw()设置终端属性，就是设置termios结构中的各个参数。
	cfmakeraw(&termios_new);
	//设置波特率
	//termios_new.c_cflag=(B9600);
	cfsetispeed(&termios_new, B9600);
	cfsetospeed(&termios_new, B9600);
	//CLOCAL和CREAD分别用于本地连接和接受使能，因此，首先要通过位掩码的方式激活这两个选项。    
	termios_new.c_cflag |= CLOCAL | CREAD;
	//通过掩码设置数据位为8位
	termios_new.c_cflag &= ~CSIZE;
	termios_new.c_cflag |= CS8; 
	//设置无奇偶校验
	termios_new.c_cflag &= ~PARENB;
	//一位停止位
	termios_new.c_cflag &= ~CSTOPB;
	tcflush(fd,TCIFLUSH);
	// 可设置接收字符和等待时间，无特殊要求可以将其设置为0
	termios_new.c_cc[VTIME] = 10;
	termios_new.c_cc[VMIN] = 1;
	// 用于清空输入/输出缓冲区
	tcflush (fd, TCIFLUSH);
	//完成配置后，可以使用以下函数激活串口设置
	if(tcsetattr(fd,TCSANOW,&termios_new) )
		printf("Setting the serial1 failed!\n");

}


/*计算校验和*/
unsigned char CalBCC(unsigned char *buf, int n)
{
	int i;
	unsigned char bcc=0;
	for(i = 0; i < n; i++)
	{
		bcc ^= *(buf+i);
	}
	return (~bcc);
}

//“请求”
int PiccRequest(int fd)
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i;
	fd_set rdfd;
	static struct timeval timeout;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x07;	//帧长= 7 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'A';	//命令= 'A'
	WBuf[3] = 0x01;	//信息长度= 1
	WBuf[4] = 0x52;	//请求模式:  ALL=0x52
	WBuf[5] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[6] = 0x03; 	//结束标志

        timeout.tv_sec = 300;
        timeout.tv_usec = 0;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);

	write(fd, WBuf, 7);
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
 	printf("3 PiccRequest......................\n");
	switch(ret)
	{
		case -1:
			perror("PiccRequest select error\n");
			break;
		case  0:
			printf("PiccRequest timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 8);
			if (ret < 0)
			{
				printf("PiccRequest ret = %d\n",ret);
				break;
			}
			if (RBuf[2] == 0x00)	 	//应答帧状态部分为0 则请求成功  返回卡的类型
			{
			        DataBfr[0] = RBuf[4];
			        DataBfr[1] = RBuf[5];
			        FD_CLR(fd,&rdfd);
			        printf("PiccRequest success\n");
				return 0;
			}
			break;
	}
	FD_CLR(fd,&rdfd);
	return 1;
}


/*防碰撞，获取范围内最大ID*/
int PiccAnticoll(int fd)
{
	unsigned char WBuf[128], RBuf[128];
	int ret, i;
	fd_set rdfd;
	struct timeval timeout;
	unsigned int ID;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x08;	//帧长= 8 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'B';	//命令= 'B'
	WBuf[3] = 0x02;	//信息长度= 2
	WBuf[4] = 0x93;	//防碰撞0x93 --一级防碰撞
	WBuf[5] = 0x00;	//位计数0
	WBuf[6] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[7] = 0x03; 	//结束标志

	timeout.tv_sec = 300;
	timeout.tv_usec = 0;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);
	write(fd, WBuf, 8);

	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	switch(ret)
	{
		case -1:
			perror("PiccAnticoll select error\n");
			break;
		case  0:
			perror("PiccAnticoll Timeout:");
			break;
		default:
			ret = read(fd, RBuf, 10);
			if (ret < 0)
			{
				printf("PiccAnticoll ret = %d\n", ret);
				break;
			}
			if (RBuf[2] == 0x00) //应答帧状态部分为0 则获取ID 成功
			{
				ID = (RBuf[7]<<24) | (RBuf[6]<<16) | (RBuf[5]<<8) | RBuf[4];
				
				memcpy(cardid,&RBuf[4],4);
				printf("PiccAnticoll The card ID is %x\n",ID);
				return 0;
			}
	}
	return -1;
}


//选择
int PiccSelect(int fd)
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i;
	fd_set rdfd;
	static struct timeval timeout;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x0B;	//帧长= 7 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'C';	//命令= 'C
	WBuf[3] = 0x05;	//信息长度= 5
	WBuf[4] = 0x93;	//请求模式:  ALL=0x52
    memcpy(&WBuf[5],cardid,4);
	WBuf[9] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[10] = 0x03; 	//结束标志

	timeout.tv_sec = 300;
	timeout.tv_usec = 0;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);
	
	write(fd, WBuf, WBuf[0]);
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	switch(ret)
	{
		case -1:
			perror("PiccSelect error\n");
			break;
		case  0:
			printf("PiccSelect timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 7);
			if (ret < 0)
			{
				printf("PiccSelect  ret = %d\n", ret);
				break;
			}
			if (RBuf[2] == 0x00)	 	//应答帧状态部分为0 则请求成功
			{
			        printf("PiccSelect success\n");
				return 0;
			}
			break;
	}
	return -1;
}

//挂起
int PiccHalt(int fd)
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i;
	fd_set rdfd;
	static struct timeval timeout;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x06;	//帧长= 6 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'D';	//命令= 'D
	WBuf[3] = 0x00;	//信息长度= 0
	WBuf[4] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[5] = 0x03; 	//结束标志

    timeout.tv_sec = 300;
    timeout.tv_usec = 0;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);
	
	write(fd, WBuf, WBuf[0]);
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	switch(ret)
	{
		case -1:
			perror("PiccHalt error\n");
			break;
		case  0:
			printf("PiccHalt timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 7);
			if (ret < 0)
			{
				printf("PiccHalt  ret = %d\n", ret);
				break;
			}
			if (RBuf[2] == 0x00)	 	//应答帧状态部分为0 则请求成功
			{
			        printf("PiccHalt success\n");
				return 0;
			}
			break;
	}
	return -1;
}

//证实
int PiccAuthKey(int fd,int block_num,unsigned char KeyAB)
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i;
	fd_set rdfd;
	static struct timeval timeout;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x12;	//帧长= 17 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'F';	//命令= 'F'
	WBuf[3] = 12;	//信息长度= 0x0c
	WBuf[4] = KeyAB;
	memcpy(&WBuf[5],cardid,4);
	memcpy(&WBuf[9],KEYA_BUF,6);
	WBuf[15]=block_num;   //读写哪个区
	WBuf[16] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[17] = 0x03; 	//结束标志

	timeout.tv_sec = 300;
	timeout.tv_usec = 0;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);

	write(fd, WBuf, WBuf[0]);
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	switch(ret)
	{
		case -1:
			perror("PiccAuthKey error\n");
			break;
		case  0:
			printf("PiccAuthKey timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 7);
			if (ret < 0)
			{
				printf("PiccAuthKey  ret = %d\n", ret);
				break;
			}
			if (RBuf[2] == 0x00)	 	//应答帧状态部分为0 则请求成功
			{
			        printf("PiccAuthKey success\n");
				return 0;
			}
			break;
	}
	return -1;
}



/*
	读取卡片的数据 
	fd ：文件描述符
	block_num :扇区
	DataReadBuf:用来保存读取的数据
	成功返回0，失败返回-1
*/
int PiccRead(int fd,unsigned char block_num,unsigned char DataReadBuf[])
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i ;
	fd_set rdfd;
	static struct timeval timeout;

	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 0x07;	//帧长= 7 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'G';	//命令= 'g
	WBuf[3] = 0x01;	//信息长度= 1
	WBuf[4] = block_num;	//读哪个扇区
	WBuf[5] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[6] = 0x03; 	//结束标志

    timeout.tv_sec = 0;
    timeout.tv_usec = 1000*200;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);

	write(fd, WBuf, WBuf[0]);
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	switch(ret)
	{
		case -1:
			perror("PiccRead error\n");
			break;
		case  0:
			printf("PiccRead timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 22);
			if (ret < 0)
			{
				printf("PiccRead  ret = %d\n", ret);
				break;
			}
			if (RBuf[2] == 0x00)	 	//应答帧状态部分为0 则请求成功
			{
					printf("PiccRead  ret = %d\n", ret);
			        usleep(10*1000);
			        read(fd,&RBuf[ret],6);//???
			        memcpy(DataReadBuf,&RBuf[4],16); //读取到该扇区的数据
			        for(i=0;i<16;i++)
			        {
			            printf("PiccRead RBuf[%d]=>%x\n",i,DataReadBuf[i]);
			        }
				return 0;
			}
			break;
	}
	return -1;
}

/*
	写入数据到卡片
	fd ：文件描述符
	block_num :扇区
	DataReadBuf:用来保存要写入的数据
	成功返回0，失败返回-1
*/

int PiccWrite(int fd,unsigned char block_num,unsigned char DataWriteBuf[])
{
	unsigned char WBuf[128], RBuf[128];
	int  ret, i;
	fd_set rdfd;
	static struct timeval timeout;
	
	memset(WBuf, 0, 128);
	memset(RBuf,0,128);
	WBuf[0] = 23;	//帧长= 23 Byte
	WBuf[1] = 0x02;	//包号= 0 , 命令类型= 0x02
	WBuf[2] = 'H';	//命令= 'H
	WBuf[3] = 0X11;	//信息长度= 17
	WBuf[4] = block_num;   //写哪个扇区
    memcpy(&WBuf[5],DataWriteBuf,16);
	WBuf[21] = CalBCC(WBuf, WBuf[0]-2);		//校验和
	WBuf[22] = 0x03; 	//结束标志
	
	for(i=5;i<21;i++)
	{
		printf("%d ",WBuf[i]);
	}
	printf("\n");
	
	timeout.tv_sec = 0;
	timeout.tv_usec = 1000*200;
	FD_ZERO(&rdfd);
	FD_SET(fd,&rdfd);
        
	write(fd, WBuf, 23);
	printf("write 1\n");
	ret = select(fd + 1,&rdfd, NULL,NULL,&timeout);
	printf("write 2\n");
	switch(ret)
	{
		case -1:
			perror("PiccWrite error\n");
			break;
		case  0:
			printf("PiccWrite timed out.\n");
			break;
		default:
			ret = read(fd, RBuf, 6);
			if (ret < 0)
			{
				printf("PiccWrite  ret = %d\n", ret);
				
				break;
			}
			if (RBuf[2] == 0x00)//应答帧状态部分为0 则请求成功
			{
			    printf("PiccWrite card success\n");
				return 0;
			}
			break;
	}
	printf("write end\n");
	return -1;
}
