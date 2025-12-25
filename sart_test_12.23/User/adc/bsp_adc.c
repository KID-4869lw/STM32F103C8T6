#include "bsp_adc.h"
#include "stm32f10x_it.h"

__IO uint16_t ADC_ConvertedValue[ADC_SAMPLE_COUNT][ADC_CHANNEL_COUNT]={0,0};

float ADC_ConvertedValueLocal[ADC_CHANNEL_COUNT];
float NTC1_Value,NTC2_Value;
float NTC1_Temperature,NTC2_Temperature;


float		NTC_idx_table[41] = {
	-50
	,-45
	,-40
	,-35
	,-30
	,-25
	,-20
	,-15
	,-10
	,-5
	,0
	,5
	,10
	,15
	,20
	,25
	,30
	,35
	,40
	,45
	,50
	,55
	,60
	,65
	,70
	,75
	,80
	,85
	,90
	,95
	,100
	,105
	,110
	,115
	,120
	,125
	,130
	,135
	,140
	,145
	,150
};

/*this is the lookup table to convert NTC ADC reading to temperature*/
float		NTC_table[41] = {
	/*-50 */
	997
	/*-45 */
	,989	
	/*-40 */
	,977	
	/*-35 */
	,963
	/*-30 */
	,945
	/*-25 */
	,924	
	/*-20 */
	,898	
	/*-15 */
	,868	
	/*-10 */
	,834	
	/*-5 */
	,795	
	/*0 */
	,753	
	/*5 */
	,708	
	/*10 */
	,661
	/*15 */
	,611	
	/*20 */
	,562	
	/*25 */
	,512	
	/*30 */
	,464	
	/*35 */
	,418	
	/*40 */
	,375	
	/*45 */
	,336	
	/*50 */
	,300
	/*55 */
	,267	
	/*60 */
	,237	
	/*65 */
	,210
	/*70 */
	,186	
	/*75 */
	,165
	/*80 */
	,146	
	/*85 */
	,130	
	/*90 */
	,115
	/*95 */
	,102
	/*100 */
	,91	
	/*105 */
	,81	
	/*110 */
	,73	
	/*115 */
	,65	
	/*120 */
	,58	
	/*125 */
	,52
	/*130 */
	,47
	/*135 */
	,43
	/*140 */
	,39
	/*145 */
	,35
	/*150 */
	,32
};

/**
  * @brief  ADC GPIO 初始化
  * @param  无
  * @retval 无
  */
static void ADCx_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 打开 ADC IO端口时钟
	ADC_GPIO_APBxClock_FUN ( ADC_GPIO_CLK, ENABLE );
	
	// 配置 ADC IO 引脚模式
	GPIO_InitStructure.GPIO_Pin = 	ADC_PIN1|ADC_PIN2;//

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	
	// 初始化 ADC IO
	GPIO_Init(ADC_PORT, &GPIO_InitStructure);			
	
}

/**
  * @brief  配置ADC工作模式
  * @param  无
  * @retval 无
  */
static void ADCx_Mode_Config(void)
{
	DMA_InitTypeDef DMA_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	// 打开DMA时钟
	RCC_AHBPeriphClockCmd(ADC_DMA_CLK, ENABLE);
	// 打开ADC时钟
	ADC_APBxClock_FUN ( ADC_CLK, ENABLE );
	
	// 复位DMA控制器
	DMA_DeInit(ADC_DMA_CHANNEL);
	
	// 配置 DMA 初始化结构体
	// 外设基址为：ADC 数据寄存器地址
	DMA_InitStructure.DMA_PeripheralBaseAddr = ( u32 ) ( & ( ADC_x->DR ) );
	
	// 存储器地址
	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)&ADC_ConvertedValue;
	
	// 数据源来自外设
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;
	
	// 缓冲区大小，应该等于数据目的地的大小
	DMA_InitStructure.DMA_BufferSize = ADC_BUFFER_SIZE;
	
	// 外设寄存器只有一个，地址不用递增
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;

	// 存储器地址递增
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable; 
	
	// 外设数据大小为半字，即两个字节
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
	
	// 内存数据大小也为半字，跟外设数据大小相同
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
	
	// 循环传输模式
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;	

	// DMA 传输通道优先级为高，当使用一个DMA通道时，优先级设置不影响
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;
	
	// 禁止存储器到存储器模式，因为是从外设到存储器
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
	
	// 初始化DMA
	DMA_Init(ADC_DMA_CHANNEL, &DMA_InitStructure);
	
	// 使能 DMA 通道
	DMA_Cmd(ADC_DMA_CHANNEL , ENABLE);
	
		// 配置DMA中断
	// 1. 清除DMA中断标志
	DMA_ClearITPendingBit(DMA1_IT_TC1);
	
	// 2. 使能传输完成中断
	DMA_ITConfig(ADC_DMA_CHANNEL, DMA_IT_TC, ENABLE);
	
	// 3. 配置DMA中断优先级
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel1_IRQn;  // 根据实际DMA通道设置
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
		
		
	// ADC 模式配置
	// 只使用一个ADC，属于单模式
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	
	// 扫描模式
	ADC_InitStructure.ADC_ScanConvMode = ENABLE ; 

	// 连续转换模式
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;

	// 不用外部触发转换，软件开启即可
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;

	// 转换结果右对齐
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	
	// 转换通道个数
	ADC_InitStructure.ADC_NbrOfChannel = ADC_CHANNEL_COUNT;	
		
	// 初始化ADC
	ADC_Init(ADC_x, &ADC_InitStructure);
	
	// 配置ADC时钟Ｎ狿CLK2的6分频，即12MHz
	RCC_ADCCLKConfig(RCC_PCLK2_Div6); 
	
	// 配置ADC 通道的转换顺序和采样时间
	ADC_RegularChannelConfig(ADC_x, ADC_CHANNEL1, 1, ADC_SampleTime_239Cycles5);
	ADC_RegularChannelConfig(ADC_x, ADC_CHANNEL2, 2, ADC_SampleTime_239Cycles5);
	
	// 使能ADC DMA 请求
	ADC_DMACmd(ADC_x, ENABLE);
	
	// 开启ADC ，并开始转换
	ADC_Cmd(ADC_x, ENABLE);
	
	// 初始化ADC 校准寄存器  
	ADC_ResetCalibration(ADC_x);
	// 等待校准寄存器初始化完成
	while(ADC_GetResetCalibrationStatus(ADC_x));
	
	// ADC开始校准
	ADC_StartCalibration(ADC_x);
	// 等待校准完成
	while(ADC_GetCalibrationStatus(ADC_x));
	
	// 由于没有采用外部触发，所以使用软件触发ADC转换 
	ADC_SoftwareStartConvCmd(ADC_x, ENABLE);
}

/**
  * @brief  ADC初始化
  * @param  无
  * @retval 无
  */
void ADCx_Init(void)
{
	ADCx_GPIO_Config();
	ADCx_Mode_Config();
}

void Average_NtcGet(void)
{
    float sum1 = 0.0f;
		float sum2 = 0.0f;
		int i;
	
    for(i = 0; i < 10; i++) {
        sum1 += ADC_ConvertedValue[i][0];
    }	
		NTC1_Value = sum1 / 10.0f;
		
		
		for(i = 0; i < 10; i++) {
        sum2 += ADC_ConvertedValue[i][1];
    }
    NTC2_Value = sum2 / 10.0f;
}

float Get_NtcTemp(uint16_t adc_value, float ntc_offset)
{
	float		ntc_value = 0;
	int ix;
	
	for(ix = 0; ix < sizeof(NTC_table)/sizeof(float); ix++){
		if(adc_value >= NTC_table[ix])
		{
			break;
		}
	}

	if(ix > 0) {
		ntc_value = (5 / (NTC_table[ix] - NTC_table[ix-1])) * 
			(adc_value - NTC_table[ix-1] ) + NTC_idx_table[ix-1] + ntc_offset;
	}
	else
	{
		ntc_value = (-5 * (adc_value - NTC_table[0]) / 8) + 
			NTC_idx_table[0] + ntc_offset;
	}
	
	return ntc_value;
}


void NTC_DataProcess(void)
{
	if(ADC_DMA_TransferCompleteFlag)
	{
		ADC_DMA_TransferCompleteFlag = 0;
		
		Average_NtcGet();
		
		NTC1_Temperature = Get_NtcTemp(NTC1_Value/4, 0);
//		NTC2_Temperature = Get_NtcTemp(NTC2_Value/4, 0);
	}
}


/*********************************************END OF FILE**********************/
