#include"lcd.h"
#include<stdio.h>
#include<stdlib.h>

void player1(void);
void player2(void);
void start(void);
void segment1(unsigned int);
void segment2(unsigned int);

unsigned char seg[]={0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90};

unsigned char customChar[6][8]={{0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00}, //1
																{0x00, 0x00, 0x00, 0x08, 0x00, 0x02, 0x00, 0x00},//2
																{0x00, 0x00, 0x00, 0x08, 0x04, 0x02, 0x00, 0x00},//3
																{0x00, 0x00, 0x00, 0x0a, 0x00, 0x0a, 0x00, 0x00},//4
																{0x00, 0x00, 0x00, 0x0a, 0x04, 0x0a, 0x00, 0x00},//5
																{0x00, 0x00, 0x00, 0x0a, 0x0a, 0x0a, 0x00, 0x00}//6
																};
																
unsigned char i=0,j=0;
unsigned char dice1=0;
volatile char flag=1;
volatile unsigned char p1_count=0;
volatile unsigned char p2_count=0;
volatile unsigned char match=1;																															
volatile unsigned char player=1;
volatile unsigned char m[15];
volatile unsigned char p[10];																																															
volatile unsigned int p1=0;
volatile unsigned int p2=0;	
																
void sw1(void) __irq
{
	EXTINT=1<<1;
	if(player!=2)
		flag=2;
	VICVectAddr=0;
}
void sw2(void) __irq
{
	EXTINT=1<<2;
	if(player!=1)
		flag=3;
	VICVectAddr=0;
}

																
int main()
{
	PINSEL0 |=0xA00C0000;
	PINSEL1 &= ~(0x3FF << 22);
	
	IODIR0 |= (0x7F<<16) | (1<<23) | (1<<24);
	

	IODIR1 |= (0x7F<<16) | (1<<23) | (1<<24);
	
	T1PR=15000-1;
	T1TCR=0x01;
	srand(T1TC);
	init();
	
	VICVectCntl0=(1<<5)|15;            //ext1
	VICVectAddr0=(unsigned long)sw1;
	EXTMODE=0X01;
	EXTPOLAR=0X00;
	VICIntEnable=1<<15;
	
	VICVectCntl1=(1<<5)|16;             //ext2
	VICVectAddr1=(unsigned long)sw2;
	EXTMODE=0X01;
	EXTPOLAR=0X00;
	VICIntEnable=1<<16;
	
	lcd_cmd(0x40);
	for(i=0;i<6;i++)
	{
		for(j=0;j<8;j++)
			data(customChar[i][j]);
	}
	start();
	while(1)
	{
		segment1(p1);
		segment2(p2);
		if(flag!=1)
		{
			if(flag==2)
			{
				player1();
				flag=0;
			}
			else if(flag==3)
			{
				player2();
				flag=0;
			}
			else if(flag==0)
			{
				if((p1_count ==1)&&(p2_count==1))
				{
					match++;
					p1_count=0;
					p2_count=0;
					if(match==6)
					{
						if(p1>p2)
						{
							lcd_cmd(0x01);
							lcd_cmd(0x80); 
							segment1(0);
							segment2(0);
							lcd_str((unsigned char *)"Player 1 win ");
							lcd_cmd(0xc0);
							sprintf((char *)p,"P1 : %d P2 : %d ",p1,p2);
							lcd_str((unsigned char *)p);
							delay_ms(5);
							break;
						}
						else if(p1==p2)
						{
							lcd_cmd(0x01);
							lcd_cmd(0x80);
							segment1(0);
							segment2(0);
							lcd_str((unsigned char *)"Match Draw ");
							lcd_cmd(0xc0);
							sprintf((char *)p,"P1 : %d P2 : %d ",p1,p2);
							lcd_str((unsigned char *)p);							
							delay_ms(5);
							break;
						}
						else
						{
							lcd_cmd(0x01);
							lcd_cmd(0x80);
							segment1(0);
							segment2(0);	
							lcd_str((unsigned char *)"Player 2 win ");
							lcd_cmd(0xc0);
							sprintf((char *)p,"P1 : %d P2 : %d ",p1,p2);
							lcd_str((unsigned char *)p);
							delay_ms(5);
							break;
						}		
					}	
				}
				lcd_cmd(0x01);
				lcd_cmd(0x80); 
				sprintf((char *)m,"ROUND %d...",match);
				lcd_str((unsigned char *)m);
				lcd_cmd(0xc0);
				sprintf((char *)p,"Player %d Start...",player);
				lcd_str((unsigned char *)p);
				flag=1;
			}
		}
	}
}

void player1()
{
	p1_count=1;
	lcd_cmd(0x01);
	lcd_cmd(0x80); 
	lcd_str((unsigned char *)"Player 1 : ");
	delay_ms(10);
	dice1 = (rand() % 6) + 1;
	data(dice1-1);
	
	p1 += dice1;
	segment1(p1);
	
	lcd_cmd(0xc0); 
	lcd_str((unsigned char *)"Point : ");	
	data(dice1+48);
	while(1)
	{
		T1TCR=0X03;
		T1TCR=0X00;
		T1PR=15000000-1;
		T1TCR=0X01;
		while(T1TC<6)
		{
			segment1(p1);
			segment2(p2);
			lcd_cmd(0x8f); 
			data((unsigned char)T1TC+48);
		}
		flag=0;
		player=2;
		T1TCR=0X03;
		T1TCR=0X00;
		T1PR=15000-1;
		T1TCR=0x01;
		break;
	}
}
void player2()
{
	p2_count=1;
	lcd_cmd(0x01);
	lcd_cmd(0x80); 
	lcd_str((unsigned char *)"Player 2 : ");
	delay_ms(10);
	dice1 = (rand() % 6) + 1;
	data(dice1-1);
	p2 +=dice1;
	
	segment2(p2);
	lcd_cmd(0xc0); 
	lcd_str((unsigned char *)"Point : ");	
	data(dice1+48);
	while(1)
	{
		T1TCR=0X03;
		T1TCR=0X00;
		T1PR=15000000-1;
		T1TCR=0X01;
		while(T1TC<6)
		{
			segment2(p2);
			segment1(p1);
			lcd_cmd(0x8f); 
			data((unsigned char)T1TC+48);
		}
		flag=0;
		player=1;
		T1TCR=0X03;
		T1TCR=0X00;
		T1PR=15000-1;
		T1TCR=0x01;
		break;
	}
}
void start()
{		
	lcd_cmd(0x80); 
	lcd_str((unsigned char *)"Player 1 : 0");
	lcd_cmd(0xc0); 
	lcd_str((unsigned char *)"PLAYER 2 : 0");	
	delay_sec(1);
	lcd_cmd(0x01);
	lcd_cmd(0x80); 
	lcd_str((unsigned char *)"ROUND 1...");
	lcd_cmd(0xc0);
	lcd_str((unsigned char *)"Player 1 Start");
//	delay_sec(2);
	flag=1;
}

void segment1(unsigned int p1)
{
    if(p1 <= 9)
    {
        IOCLR0 = (0x7F<<16) | (1<<23) | (1<<24);
        IOSET0 |= ((unsigned int)(*(seg+p1) & 0x7F)) << 16;
        IOSET0 |= 1<<23;
        delay_ms(5);
    }
    else
    {
        // TENS
        IOCLR0 = (0x7F<<16) | (1<<23) | (1<<24);
        IOSET0 |= ((unsigned int)(*(seg+(p1/10)) & 0x7F)) << 16;
        IOSET0 |= 1<<23;
        delay_ms(5);

        // UNITS
        IOCLR0 = (0x7F<<16) | (1<<23) | (1<<24);
        IOSET0 |= ((unsigned int)(*(seg+(p1%10)) & 0x7F)) << 16;
        IOSET0 |= 1<<24;
        delay_ms(5);
    }
}	
void segment2(unsigned int p2)
{
	if(p2 <= 9)
  {          
    IOCLR1 = (0x7F<<16) | (1<<23) | (1<<24);  			
		IOSET1 |= ((unsigned int)((*(seg+p2) & 0x7f))) << 16;
  
		IOSET1 |= 1<<23;
    delay_ms(5);
  }
  else
  {                   
    IOCLR1 = (0x7F<<16) | (1<<23) | (1<<24);  			
		
		IOSET1 |= ((unsigned int)((*(seg+(p2/10)) & 0x7f))) << 16;
		IOSET1 |= 1<<23;
    delay_ms(5);
		
    // UNITS                   
    IOCLR1 = (0x7F<<16) | (1<<23) | (1<<24); 
		
    IOSET1 |=((unsigned int)(*(seg+(p2%10)) & 0x7f))<<16;    
		IOSET1 |= 1<<24;
    delay_ms(5);
  }
}	
