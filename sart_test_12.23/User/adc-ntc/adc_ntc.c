#include "adc_ntc.h"
#include "stm32f10x_it.h"
#include "math.h"
#include "./usart/bsp_usart.h"

__IO uint16_t ADC_ConvertedValue[ADC_SAMPLE_COUNT][ADC_CHANNEL_COUNT]={0,0};

__IO float ADC_ConvertedValueLocal[ADC_CHANNEL_COUNT];
__IO uint16_t NTC1_Value,NTC2_Value;
__IO float NTC1_Temperature,NTC2_Temperature;

/*this is the lookup table to convert NTC ADC reading to temperature*/
uint16_t NTC_rt_table[166] = {
	3609,	//-40	0
	3578,	//-39	1
	3546,	//-38	2
	3513,	//-37	3
	3478,	//-36	4
	3442,	//-35	5
	3404,	//-34	6
	3365,	//-33	7
	3325,	//-32	8
	3283,	//-31	9
	3240,	//-30	10
	3196,	//-29	11
	3150,	//-28	12
	3103,	//-27	13
	3055,	//-26	14
	3006,	//-25	15
	2955,	//-24	16
	2904,	//-23	17
	2852,	//-22	18
	2799,	//-21	19
	2745,	//-20	20
	2690,	//-19	21
	2635,	//-18	22
	2579,	//-17	23
	2523,	//-16	24
	2466,	//-15	25
	2409,	//-14	26
	2352,	//-13	27
	2295,	//-12	28
	2238,	//-11	29
	2181,	//-10	30
	2124,	//-9	31
	2068,	//-8	32
	2011,	//-7	33
	1956,	//-6	34
	1900,	//-5	35
	1846,	//-4	36
	1792,	//-3	37
	1739,	//-2	38
	1686,	//-1	39
	1635,	//0	40
	1584,	//1	41
	1534,	//2	42
	1485,	//3	43
	1437,	//4	44
	1391,	//5	45
	1345,	//6	46
	1300,	//7	47
	1257,	//8	48
	1214,	//9	49
	1173,	//10	50
	1133,	//11	51
	1094,	//12	52
	1056,	//13	53
	1019,	//14	54
	983	,	//15	55
	948	,	//16	56
	915	,	//17	57
	882	,	//18	58
	851	,	//19	59
	820	,	//20	60
	791	,	//21	61
	762	,	//22	62
	735	,	//23	63
	708	,	//24	64
	683	,	//25	65
	658	,	//26	66
	634	,	//27	67
	611	,	//28	68
	589	,	//29	69
	568	,	//30	70
	547	,	//31	71
	527	,	//32	72
	508	,	//33	73
	490	,	//34	74
	472	,	//35	75
	455	,	//36	76
	439	,	//37	77
	423	,	//38	78
	408	,	//39	79
	393	,	//40	80
	379	,	//41	81
	365	,	//42	82
	352	,	//43	83
	340	,	//44	84
	328	,	//45	85
	316	,	//46	86
	305	,	//47	87
	295	,	//48	88
	284	,	//49	89
	274	,	//50	90
	265	,	//51	91
	256	,	//52	92
	247	,	//53	93
	238	,	//54	94
	230	,	//55	95
	222	,	//56	96
	215	,	//57	97
	207	,	//58	98
	200	,	//59	99
	194	,	//60	100
	187	,	//61	101
	181	,	//62	102
	175	,	//63	103
	169	,	//64	104
	164	,	//65	105
	158	,	//66	106
	153	,	//67	107
	148	,	//68	108
	143	,	//69	109
	139	,	//70	110
	134	,	//71	111
	130	,	//72	112
	126	,	//73	113
	122	,	//74	114
	118	,	//75	115
	114	,	//76	116
	111	,	//77	117
	107	,	//78	118
	104	,	//79	119
	101	,	//80	120
	98	,	//81	121
	95	,	//82	122
	92	,	//83	123
	89	,	//84	124
	86	,	//85	125
	84	,	//86	126
	81	,	//87	127
	79	,	//88	128
	77	,	//89	129
	74	,	//90	130
	72	,	//91	131
	70	,	//92	132
	68	,	//93	133
	66	,	//94	134
	64	,	//95	135
	62	,	//96	136
	61	,	//97	137
	59	,	//98	138
	57	,	//99	139
	56	,	//100	140
	54	,	//101	141
	53	,	//102	142
	51	,	//103	143
	50	,	//104	144
	48	,	//105	145
	47	,	//106	146
	46	,	//107	147
	45	,	//108	148
	43	,	//109	149
	42	,	//110	150
	41	,	//111	151
	40	,	//112	152
	39	,	//113	153
	38	,	//114	154
	37	,	//115	155
	36	,	//116	156
	35	,	//117	157
	34	,	//118	158
	33	,	//119	159
	33	,	//120	160
	32	,	//121	161
	31	,	//122	162
	30	,	//123	163
	29	,	//124	164
	29	,	//125	165
};

uint16_t NTC_rt_10k_table[146] = {
	3966, //	-40	0
	3958, //	-39	1
	3949, //	-38	2
	3940, //	-37	3
	3930, //	-36	4
	3920, //	-35	5
	3909, //	-34	6
	3898, //	-33	7
	3886, //	-32	8
	3873, //	-31	9
	3860, //	-30	10
	3847, //	-29	11
	3832, //	-28	12
	3817, //	-27	13
	3802, //	-26	14
	3786, //	-25	15
	3769, //	-24	16
	3751, //	-23	17
	3732, //	-22	18
	3713, //	-21	19
	3693, //	-20	20
	3673, //	-19	21
	3651, //	-18	22
	3629, //	-17	23
	3606, //	-16	24
	3582, //	-15	25
	3557, //	-14	26
	3532, //	-13	27
	3505, //	-12	28
	3478, //	-11	29
	3450, //	-10	30
	3421, //	-9	31
	3391, //	-8	32
	3360, //	-7	33
	3329, //	-6	34
	3296, //	-5	35
	3263, //	-4	36
	3229, //	-3	37
	3194, //	-2	38
	3159, //	-1	39
	3122, //	0	40
	3085, //	1	41
	3047, //	2	42
	3009, //	3	43
	2970, //	4	44
	2930, //	5	45
	2889, //	6	46
	2848, //	7	47
	2806, //	8	48
	2764, //	9	49
	2721, //	10	50
	2678, //	11	51
	2634, //	12	52
	2590, //	13	53
	2546, //	14	54
	2501, //	15	55
	2456, //	16	56
	2411, //	17	57
	2366, //	18	58
	2320, //	19	59
	2275, //	20	60
	2230, //	21	61
	2184, //	22	62
	2139, //	23	63
	2094, //	24	64
	2048, //	25	65
	2004, //	26	66
	1960, //	27	67
	1915, //	28	68
	1871, //	29	69
	1828, //	30	70
	1785, //	31	71
	1742, //	32	72
	1700, //	33	73
	1659, //	34	74
	1618, //	35	75
	1577, //	36	76
	1537, //	37	77
	1498, //	38	78
	1459, //	39	79
	1421, //	40	80
	1384, //	41	81
	1347, //	42	82
	1311, //	43	83
	1276, //	44	84
	1241, //	45	85
	1207, //	46	86
	1174, //	47	87
	1142, //	48	88
	1110, //	49	89
	1079, //	50	90
	1049, //	51	91
	1020, // 	52	92
	991	, //  53	93
	963	, //  54	94
	935	, //  55	95
	908	, //  56	96
	882	, //  57	97
	857	, //  58	98
	832	, //  59	99
	808	, //  60	100
	785	, //  61	101
	762	, //  62	102
	740	, //  63	103
	719	, //  64	104
	698	, //  65	105
	678	, //  66	106
	658	, //  67	107
	639	, //  68	108
	620	, //  69	109
	602	, //  70	110
	584	, //  71	111
	567	, //  72	112
	551	, //  73	113
	535	, //  74	114
	519	, //  75	115
	504	, //  76	116
	490	, //  77	117
	475	, //  78	118
	462	, //  79	119
	448	, //  80	120
	435	, //  81	121
	423	, //  82	122
	411	, //  83	123
	399	, //  84	124
	388	, //  85	125
	376	, //  86	126
	366	, //  87	127
	355	, //  88	128
	345	, //  89	129
	335	, //  90	130
	326	, //  91	131
	316	, //  92	132
	307	, //  93	133
	299	, //  94	134
	290	, //  95	135
	282	, //  96	136
	274	, //  97	137
	267	, //  98	138
	259	, //  99	139
	252	, //  100	140
	245	, //  101	141
	238	, //  102	142
	231	, //  103	143
	225	, //  104	144
	219	, //  105	145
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


float ADC1Resistance(uint32_t adc_value) {
  return (adc_value / (4095.0f - adc_value)) * 10000.0f;
}

float Resistance2Temperature(float R1) {
  float B = 3950.0f;
  float R2 = 10000.0f;
  float T2 = 25.0f;
  return (1.0 / ((1.0 / B) * log(R1 / R2) + (1.0 / (T2 + 273.15))) - 273.15);
}

void Average_NtcGet(void)
{
    float sum1 = 0.0f;
		float sum2 = 0.0f;
		int i;
	
    for(i = 0; i < 10; i++) {
        sum1 += ADC_ConvertedValue[i][0];
    }	
		NTC1_Value = sum1 / 10;
		
		
		for(i = 0; i < 10; i++) {
        sum2 += ADC_ConvertedValue[i][1];
    }
    NTC2_Value = sum2 / 10;
}

float Get_NtcTemp_V1(uint16_t adc_value, float ntc_offset)
{
	float		R_ntc_value = 0.0;
	float		T_ntc_value = 0.0;
	
	R_ntc_value = ADC1Resistance(adc_value);
	
	T_ntc_value = Resistance2Temperature(R_ntc_value);
	
	return T_ntc_value;
}



float Get_NtcTemp_V2(uint16_t adc_value, float ntc_offset)
{
	uint8_t i = 0;
	float		tmp = 0.0;
	float		T_ntc_value = 0.0;
	
	if((adc_value > NTC_rt_table[0]) || (adc_value < NTC_rt_table[165]))
	{
		return -32768;
	}
	else
	{
		for(i = 0; i < sizeof(NTC_rt_table)/sizeof(uint16_t); i++)
		{
			if(adc_value == NTC_rt_table[i])
			{
				T_ntc_value = (i - 40);
				break;
			}
			else if(adc_value > NTC_rt_table[i])
			{
				tmp = NTC_rt_table[i-1] - adc_value;
				tmp = tmp / (NTC_rt_table[i-1] - NTC_rt_table[i]);
				tmp += (i - 41);
				T_ntc_value = tmp;
				break;
			}
		}
	}

	
	return T_ntc_value + ntc_offset;
}


float Get_NtcTemp_V3(uint16_t adc_value, float ntc_offset)
{
	uint8_t i = 0;
	float		tmp = 0.0;
	float		T_ntc_value = 0.0;
	
	if((adc_value > NTC_rt_10k_table[0]) || (adc_value < NTC_rt_10k_table[145]))
	{
		return -32768;
	}
	else
	{
		for(i = 0; i < sizeof(NTC_rt_10k_table)/sizeof(uint16_t); i++)
		{
			if(adc_value == NTC_rt_10k_table[i])
			{
				T_ntc_value = (i - 40);
				break;
			}
			else if(adc_value > NTC_rt_10k_table[i])
			{
				tmp = NTC_rt_10k_table[i-1] - adc_value;
				tmp = tmp / (NTC_rt_10k_table[i-1] - NTC_rt_10k_table[i]);
				tmp += (i - 41);
				T_ntc_value = tmp;
				break;
			}
		}
	}

	
	return T_ntc_value + ntc_offset;
}

void NTC_DataProcess(void)
{
	if(ADC_DMA_TransferCompleteFlag)
	{
		ADC_DMA_TransferCompleteFlag = 0;
		
		Average_NtcGet();
		
		NTC1_Temperature = Get_NtcTemp_V2(NTC1_Value, 0);
		//NTC1_Temperature = Get_NtcTemp_V3(NTC1_Value, 0);
//		NTC2_Temperature = Get_NtcTemp(NTC2_Value/4, 0);
	}
}


/*********************************************END OF FILE**********************/
