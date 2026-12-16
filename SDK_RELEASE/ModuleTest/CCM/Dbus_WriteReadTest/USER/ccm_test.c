#include "ccm_test.h"

void CCM_Test(void)
{
	/******************************* CCM1 0x1000_0000 - 0x1000_FFFF 64K	***********************************/	
	bsp_log_info("\nCCM1( 0x10000000 - 0x1000FFFF)64K区域测试 \n\r");			
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,BYTE_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,BYTE_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,BYTE_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,BYTE_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,BYTE_WITCH, RANDOM_MODE);
	
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,HALFWORD_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,HALFWORD_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,HALFWORD_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,HALFWORD_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,HALFWORD_WITCH, RANDOM_MODE);

	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,WORD_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,WORD_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,WORD_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,WORD_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM,END_ADDRESS_CCM,WORD_WITCH, RANDOM_MODE);
	
	/******************************* CCM2 0x1001_0000 - 0x1001_FFFF 64K	***********************************/	
	bsp_log_info("\nCCM2( 0x10010000 - 0x1001FFFF)64K区域测试 \n\r");
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,BYTE_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,BYTE_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,BYTE_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,BYTE_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,BYTE_WITCH, RANDOM_MODE);
	
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,HALFWORD_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,HALFWORD_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,HALFWORD_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,HALFWORD_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,HALFWORD_WITCH, RANDOM_MODE);

	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,WORD_WITCH, INCREMENTAL_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,WORD_WITCH, DECREASE_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,WORD_WITCH, FIXED_0x5A_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,WORD_WITCH, FIXED_0xA5_MODE);
	CCM_ValueWriteReadTest(START_ADDRESS_CCM2,END_ADDRESS_CCM2,WORD_WITCH, RANDOM_MODE);
}

void CCM_ValueWriteReadTest(uint32_t StartAddr,uint32_t EndAddr,uint8_t ValueWitch,uint8_t ValueMode)
{
	uint32_t index = 0;
	uint32_t valuetest  = 0;
	uint32_t addrtest  = 0;
	uint32_t num = 0;
	
	num = EndAddr - StartAddr;
	
	if(ValueWitch == BYTE_WITCH)//字节访问
	{
		bsp_log_info(">>>Byte Wirte & Read Test\n");
		switch(ValueMode)
		{
			case INCREMENTAL_MODE:
			{
				bsp_log_info(">>>>>>Write 递增数据(0x00~0xFF)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint8_t *) (StartAddr+index) = (uint8_t)valuetest;
					index +=1;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0;
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint8_t *) (StartAddr+index) != (uint8_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=1;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");	
				
				break;
			}
			
			case DECREASE_MODE:
			{
				bsp_log_info(">>>>>>Write 递减数据(0xFF~0x00)\n");
				valuetest = 0xFF;
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x00)valuetest=0xFF;
					*(__IO uint8_t *) (StartAddr+index) = (uint8_t)valuetest;
					index +=1;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0xFF;				
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x00)valuetest=0xFF;
					if(*(__IO uint8_t *) (StartAddr+index) != (uint8_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=1;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0x5A_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0x5A)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint8_t *) (StartAddr+index) = (uint8_t)0x5A;
					index +=1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint8_t *) (StartAddr+index) != (uint8_t)0x5A)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0x5A);
						while(1);
					}
					index +=1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0xA5_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0xA5)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint8_t *) (StartAddr+index) = (uint8_t)0xA5;
					index +=1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint8_t *) (StartAddr+index) != (uint8_t)0xA5)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0xA5);
						while(1);
					}
					index +=1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case RANDOM_MODE:
			{
				bsp_log_info(">>>>>>Write 随机地址,随机值\n");
				for( index = 0; index < num; index++) 
				{
					srand(index);
					addrtest = (rand()%(num-1));
					valuetest = (rand()%0xFF);
					*(__IO uint8_t *) (StartAddr+addrtest) = valuetest;
					
					if(*(__IO uint8_t *) (StartAddr+addrtest) != valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",addrtest,*(__IO uint32_t *) (StartAddr+addrtest),valuetest);
						
						while(1);
					}
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}				
		}
	}
	/////////////////////////////////////////////////////////////////////
	if(ValueWitch == HALFWORD_WITCH)//半字访问
	{
		bsp_log_info(">>>HalfWord Wirte & Read Test\n");
		switch(ValueMode)
		{
			case INCREMENTAL_MODE:
			{
				bsp_log_info(">>>>>>Write 递增数据(0x0000~0xFFFF)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint16_t *) (StartAddr+index) = (uint16_t)valuetest;
					index +=2;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0;
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint16_t *) (StartAddr+index) != (uint16_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=2;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");	
				
				break;
			}
			
			case DECREASE_MODE:
			{
				bsp_log_info(">>>>>>Write 递减数据(0xFFFF~0x0000)\n");
				valuetest = 0xFFFF;
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x00)valuetest=0xFFFF;
					*(__IO uint16_t *) (StartAddr+index) = (uint16_t)valuetest;
					index +=2;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0xFFFF;				
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x0000)valuetest=0xFFFF;
					if(*(__IO uint16_t *) (StartAddr+index) != (uint16_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=2;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0x5A_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0x5A5A)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint16_t *) (StartAddr+index) = (uint16_t)0x5A5A;
					index +=2;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint16_t *) (StartAddr+index) != (uint16_t)0x5A5A)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0x5A5A);
						while(1);
					}
					index +=2;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0xA5_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0xA5A5)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint16_t *) (StartAddr+index) = (uint16_t)0xA5A5;
					index +=2;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint16_t *) (StartAddr+index) != (uint16_t)0xA5A5)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0xA5A5);
						while(1);
					}
					index +=2;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case RANDOM_MODE:
			{
				bsp_log_info(">>>>>>Write 随机地址,随机值\n");
				for( index = 0; index < num; index = index+2) 
				{
					srand(index);
					addrtest = (rand()%(num-1));
					valuetest = (rand()%0xFFFF);
					*(__IO uint16_t *) (StartAddr+addrtest) = valuetest;
					
					if(*(__IO uint16_t *) (StartAddr+addrtest) != valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",addrtest,*(__IO uint32_t *) (StartAddr+addrtest),valuetest);
						
						while(1);
					}
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}				
		}
	}
	
	/////////////////////////////////////////////////////////////////////
	if(ValueWitch == WORD_WITCH)//字访问
	{
		bsp_log_info(">>>Word Wirte & Read Test\n");
		switch(ValueMode)
		{
			case INCREMENTAL_MODE:
			{
				bsp_log_info(">>>>>>Write 递增数据(0x00000000~0xFFFFFFFF)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint32_t *) (StartAddr+index) = (uint32_t)valuetest;
					index +=4;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0;
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint32_t *) (StartAddr+index) != (uint32_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=4;
					valuetest+=1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");	
				
				break;
			}
			
			case DECREASE_MODE:
			{
				bsp_log_info(">>>>>>Write 递减数据(0xFFFF~0x0000)\n");
				valuetest = 0xFFFFFFFF;
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x00)valuetest=0xFFFFFFFF;
					*(__IO uint32_t *) (StartAddr+index) = (uint32_t)valuetest;
					index +=4;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");	
				valuetest = 0xFFFFFFFF;				
				for( index = 0; index < num; ) 
				{	
					if(valuetest == 0x0000)valuetest=0xFFFFFFFF;
					if(*(__IO uint32_t *) (StartAddr+index) != (uint32_t)valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),valuetest);
						while(1);
					}
					index +=4;
					valuetest = valuetest-1;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0x5A_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0x5A5A5A5A)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint32_t *) (StartAddr+index) = (uint32_t)0x5A5A5A5A;
					index +=4;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint32_t *) (StartAddr+index) != (uint32_t)0x5A5A5A5A)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0x5A5A5A5A);
						while(1);
					}
					index +=4;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case FIXED_0xA5_MODE:
			{
				bsp_log_info(">>>>>>Write 固定值(0xA5A5A5A5)\n");
				for( index = 0; index < num; ) 
				{	
					*(__IO uint32_t *) (StartAddr+index) = (uint32_t)0xA5A5A5A5;
					index +=4;
				}
				bsp_log_info(">>>>>>Read Check... \n\r");				
				for( index = 0; index < num; ) 
				{	
					if(*(__IO uint32_t *) (StartAddr+index) != (uint32_t)0xA5A5A5A5)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",(uint32_t)(StartAddr+index),*(__IO uint32_t *) (StartAddr+index),0xA5A5A5A5);
						while(1);
					}
					index +=4;
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}
			
			case RANDOM_MODE:
			{
				bsp_log_info(">>>>>>Write 随机地址,随机值\n");
				for( index = 0; index < num; index = index+4) 
				{
					srand(index);
					addrtest = (rand()%(num-1));
					
					if(addrtest>0xFFFC)addrtest=0xFFFC;//CCM2会进hardfault
					
					valuetest = (rand()%0xFFFFFFFF);
					
//					bsp_log_info("addrtest:0x%x\n",addrtest);
//					bsp_log_info("valuetest:0x%x\n",valuetest);

					*(__IO uint32_t *) (StartAddr+addrtest) = valuetest;
					
					if(*(__IO uint32_t *) (StartAddr+addrtest) != valuetest)
					{
						bsp_log_info(">>>>>>Read Check Fail!!!\n");
						bsp_log_info(">>>>>>Addr:0x%x; Fail Vaule:0x%x; Success Vaule:0x%x\n",addrtest,*(__IO uint32_t *) (StartAddr+addrtest),valuetest);
						
						while(1);
					}
				}
				bsp_log_info(">>>>>>Read Check Success \n\r");
				
				break;
			}				
		}
	}		
}
