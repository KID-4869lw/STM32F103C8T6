#ifndef __ADC_H
#define	__ADC_H


#include "stm32f10x.h"

// 注意：用作ADC采集的IO必须没有复用，否则采集电压会有影响
/********************ADC1输入通道（引脚）配置**************************/
#define    ADC_APBxClock_FUN             RCC_APB2PeriphClockCmd
#define    ADC_CLK                       RCC_APB2Periph_ADC1

#define    ADC_GPIO_APBxClock_FUN        RCC_APB2PeriphClockCmd
#define    ADC_GPIO_CLK                  RCC_APB2Periph_GPIOA  
#define    ADC_PORT                      GPIOA

// 注意
// 1-PC0 在指南者里面接的是蜂鸣器，默认被拉低
// 2-PC0 在指南者里面接的是SPI FLASH的 片选，默认被拉高
// 所以 PC0 做 ADC 转换通道的时候，结果可能会有误差

// 转换通道个数
#define    ADC_CHANNEL_COUNT										 2
#define    ADC_SAMPLE_COUNT									  	 10
#define 	 ADC_BUFFER_SIZE      (ADC_CHANNEL_COUNT * ADC_SAMPLE_COUNT) /* DMA缓冲区大小：20 */

#define    ADC_PIN1                      GPIO_Pin_1
#define    ADC_CHANNEL1                  ADC_Channel_1

#define    ADC_PIN2                      GPIO_Pin_2
#define    ADC_CHANNEL2                  ADC_Channel_2

//#define    ADC_PIN3                      GPIO_Pin_2
//#define    ADC_CHANNEL3                  ADC_Channel_12

//#define    ADC_PIN4                      GPIO_Pin_3
//#define    ADC_CHANNEL4                  ADC_Channel_13

//#define    ADC_PIN5                      GPIO_Pin_4
//#define    ADC_CHANNEL5                  ADC_Channel_14

//#define    ADC_PIN6                      GPIO_Pin_5
//#define    ADC_CHANNEL6                  ADC_Channel_15


// ADC1 对应 DMA1通道1，ADC3对应DMA2通道5，ADC2没有DMA功能
#define    ADC_x                         ADC1
#define    ADC_DMA_CHANNEL               DMA1_Channel1
#define    ADC_DMA_CLK                   RCC_AHBPeriph_DMA1

// ADC1转换的电压值通过MDA方式传到SRAM
extern __IO uint16_t ADC_ConvertedValue[ADC_SAMPLE_COUNT][ADC_CHANNEL_COUNT];
extern float ADC_ConvertedValueLocal[ADC_CHANNEL_COUNT];
/**************************函数声明********************************/
void               ADCx_Init                               (void);



extern float		NTC_idx_table[41];
extern float		NTC_table[41];

float Get_NtcTemp(uint16_t adc_value, float ntc_offset);
void Average_NtcGet(void);
void NTC_DataProcess(void);
#endif /* __ADC_H */

