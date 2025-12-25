#include "stm32f10x.h"
#include "./usart/bsp_usart.h"
#include "./led/bsp_led.h" 
#include "./ina228.h"
//#include "./adc/bsp_adc.h"
#include "./adc-ntc/adc_ntc.h"
#include "stm32f10x_it.h"
#include "stm32f10x_rcc.h"
#include "bsp_SysTick.h"
 /**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
RCC_ClocksTypeDef RCC_Clocks;
int main(void)
{
	uint8_t init_result;
  
// 中断优先级配置
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
		SysTick_Init();

		ADCx_Init();
    /* 串口初始化 */
		USART_Config();
		uart2_init(115200);
    /* 初始化I2C GPIO */
    I2C_GPIO_Init();
    
	  RCC_GetClocksFreq(&RCC_Clocks);
	
	
	
    /* 初始化INA228，使用0.1Ω分流电阻 */
    init_result = INA228_Init(0.1f, 0.4096f);
//    init_result = INA228_Init(0.000025f, 1300.0f);
//	  init_result = INA228_Init(0.0000511f, 800.0f);
//		init_result = INA228_Init(0.0000239f, 1600.0f);
		if(init_result)
	  {
        /* 初始化失败处理 */
         printf("INA228 initialization failed!\n"); 
    }

    while(1)
		{
			NTC_DataProcess();
			if(time_ina228>=1000)
			{
				time_ina228 = 0;
				INA228_Test();
			}
			
			if(time_ntc>=500)
			{
				time_ntc = 0;
				NTC_Temperature_Send();
			}
			
		}
}
/*********************************************END OF FILE**********************/
