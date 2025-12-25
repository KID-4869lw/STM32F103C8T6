/**
 * @file    ina228_driver.c
 * @brief   INA228电流监测芯片驱动（软件模拟I2C）
 * @details 基于STM32F103，使用GPIO模拟I2C总线与INA228通信
 * @version 1.0
 * @date    2024
 */

#include "ina228.h"
#include "stm32f10x.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>

/* 私有函数声明 */
static void I2C_Delay(void);
static void I2C_Start(void);
static void I2C_Stop(void);
static uint8_t I2C_Wait_Ack(void);
static void I2C_Ack(void);
static void I2C_NAck(void);
static void I2C_SendByte(uint8_t byte);
static uint8_t I2C_ReadByte(void);
static void INA228_WriteReg(uint8_t reg, uint16_t data);
static int16_t INA228_ReadReg(uint8_t reg);

/* 内部变量 */
//static float g_shunt_resistance = 0.1;  /* 默认分流电阻 */
static float current_lsb ;
//// 使用系统时钟计算延时
//#define I2C_SPEED 100000  // 100kHz
//#define I2C_DELAY ((SystemCoreClock / I2C_SPEED) / 4)  // 每个延时的循环次数

//static void I2C_Delay(void)
//{
//    volatile uint32_t i = I2C_DELAY;
//    while(i--);
//}

/**
 * @brief  I2C总线延迟函数
 * @note   根据系统时钟调整延迟时间，满足I2C时序要求 400k
 */
static void I2C_Delay(void)
{
    volatile uint32_t i = 5;  /* 延迟约5us，根据实际时钟调整 */
    while(i--);
}

/**
 * @brief  产生I2C起始信号
 */
static void I2C_Start(void)
{
    I2C_SDA_HIGH();  /* 拉高数据线 */
    I2C_SCL_HIGH();  /* 拉高时钟线 */
    I2C_Delay();
    
    I2C_SDA_LOW();   /* 在时钟高时拉低数据线，产生起始条件 */
    I2C_Delay();
    
    I2C_SCL_LOW();   /* 拉低时钟线，准备传输数据 */
    I2C_Delay();
}

/**
 * @brief  产生I2C停止信号
 */
static void I2C_Stop(void)
{
    I2C_SDA_LOW();   /* 先拉低数据线 */
    I2C_Delay();
    
    I2C_SCL_HIGH();  /* 拉高时钟线 */
    I2C_Delay();
    
    I2C_SDA_HIGH();  /* 在时钟高时拉高数据线，产生停止条件 */
    I2C_Delay();
}

/**
 * @brief  等待从机应答
 * @retval 0-应答成功，1-无应答
 */
static uint8_t I2C_Wait_Ack(void)
{
    uint8_t timeout = 0;
    
    I2C_SDA_INPUT();  /* 设置SDA为输入模式，准备读取ACK */
    I2C_Delay();
    
    I2C_SCL_HIGH();   /* 拉高时钟线，从机应在此时拉低SDA */
    I2C_Delay();
    
    /* 等待ACK，超时检测 */
    while(GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN))
    {
        timeout++;
        if(timeout > 250)  /* 超时 */
        {
            I2C_Stop();    /* 停止I2C总线 */
            I2C_SDA_OUTPUT();  /* 恢复SDA为输出模式 */
            return 1;      /* 无应答 */
        }
    }
    
    I2C_SCL_LOW();         /* 拉低时钟线，结束ACK周期 */
    I2C_Delay();
    
    I2C_SDA_OUTPUT();      /* 恢复SDA为输出模式 */
    return 0;              /* 应答成功 */
}

/**
 * @brief  发送应答信号
 */
static void I2C_Ack(void)
{
    I2C_SDA_LOW();   /* 拉低SDA表示应答 */
    I2C_Delay();
    
    I2C_SCL_HIGH();  /* 时钟脉冲 */
    I2C_Delay();
    
    I2C_SCL_LOW();   /* 拉低时钟线 */
    I2C_Delay();
    
    I2C_SDA_HIGH();  /* 释放SDA线 */
    I2C_Delay();
}

/**
 * @brief  发送非应答信号
 */
static void I2C_NAck(void)
{
    I2C_SDA_HIGH();  /* 拉高SDA表示非应答 */
    I2C_Delay();
    
    I2C_SCL_HIGH();  /* 时钟脉冲 */
    I2C_Delay();
    
    I2C_SCL_LOW();    /* 拉低时钟线 */
    I2C_Delay();
}

/**
 * @brief  通过I2C发送一个字节
 * @param  byte: 要发送的字节
 */
static void I2C_SendByte(uint8_t byte)
{
    uint8_t i;
    
    for(i = 0; i < 8; i++)
    {
        I2C_SCL_LOW();  /* 拉低时钟线，准备改变数据 */
        I2C_Delay();
        
        if(byte & 0x80)  /* 发送最高位 */
            I2C_SDA_HIGH();
        else
            I2C_SDA_LOW();
            
        byte <<= 1;      /* 左移一位，准备发送下一位 */
        I2C_Delay();
        
        I2C_SCL_HIGH();  /* 拉高时钟线，数据被采样 */
        I2C_Delay();
    }
    
    I2C_SCL_LOW();  /* 拉低时钟线，完成字节发送 */
    I2C_Delay();
}

/**
 * @brief  通过I2C读取一个字节
 * @retval 读取到的字节
 */
static uint8_t I2C_ReadByte(void)
{
    uint8_t i, byte = 0;
    
    I2C_SDA_INPUT();  /* 设置SDA为输入模式，准备读取数据 */
    I2C_Delay();
    
    for(i = 0; i < 8; i++)
    {
        I2C_SCL_LOW();  /* 拉低时钟线 */
        I2C_Delay();
        
        I2C_SCL_HIGH(); /* 拉高时钟线，读取数据位 */
        I2C_Delay();
        
        byte <<= 1;     /* 左移，准备接收下一位 */
        
        if(GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN))
            byte |= 0x01;  /* 读取到1 */
        else
            byte &= ~0x01; /* 读取到0 */
            
        I2C_Delay();
    }
    
    I2C_SCL_LOW();  /* 拉低时钟线，完成字节接收 */
    I2C_Delay();
    
    I2C_SDA_OUTPUT();  /* 恢复SDA为输出模式 */
    return byte;
}

/**
 * @brief  向INA228寄存器写入数据
 * @param  reg: 寄存器地址
 * @param  data: 要写入的数据（16位）
 */
static void INA228_WriteReg(uint8_t reg, uint16_t data)
{
    I2C_Start();  /* 发送起始条件 */
    
    /* 发送器件地址（写模式） */
    I2C_SendByte(INA228_I2C_ADDR << 1);
    if(I2C_Wait_Ack() != 0)  /* 等待ACK */
        return;
    
    /* 发送寄存器地址 */
    I2C_SendByte(reg);
    if(I2C_Wait_Ack() != 0)
        return;
    
    /* 发送数据高字节 */
    I2C_SendByte((data >> 8) & 0xFF);
    if(I2C_Wait_Ack() != 0)
        return;
    
    /* 发送数据低字节 */
    I2C_SendByte(data & 0xFF);
    if(I2C_Wait_Ack() != 0)
        return;
    
    I2C_Stop();  /* 发送停止条件 */
}

/**
 * @brief  从INA228寄存器读取数据
 * @param  reg: 寄存器地址
 * @retval 读取到的16位数据
 */
static int16_t INA228_ReadReg(uint8_t reg)
{
    int16_t data = 0;
    
    /* 先写入寄存器地址 */
    I2C_Start();
    I2C_SendByte(INA228_I2C_ADDR << 1);  /* 写模式 */
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    I2C_SendByte(reg);
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    /* 重新起始条件，准备读取数据 */
    I2C_Start();
    I2C_SendByte((INA228_I2C_ADDR << 1) | 0x01);  /* 读模式 */
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    /* 读取数据高字节 */
    data = I2C_ReadByte() << 8;
    I2C_Ack();  /* 发送ACK，继续读取 */
    
    /* 读取数据低字节 */
    data |= I2C_ReadByte();
    I2C_NAck();  /* 发送NACK，结束读取 */
    
    I2C_Stop();  /* 发送停止条件 */
    
    return data;
}

//读取到的24位数据
static int32_t INA228_ReadReg24(uint8_t reg)
{
    int32_t data = 0;
    
    /* 先写入起始寄存器地址 */
    I2C_Start();
    I2C_SendByte(INA228_I2C_ADDR << 1);  /* 写模式 */
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    I2C_SendByte(reg);
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    /* 重新起始条件，准备读取数据 */
    I2C_Start();
    I2C_SendByte((INA228_I2C_ADDR << 1) | 0x01);  /* 读模式 */
    if(I2C_Wait_Ack() != 0)
        return 0;
    
    /* 读取第一个字节（24位数据的高8位） */
    data = I2C_ReadByte() << 16;
    I2C_Ack();  /* 发送ACK，继续读取 */
    
    /* 读取第二个字节（24位数据的中8位） */
    data |= I2C_ReadByte() << 8;
    I2C_Ack();  /* 发送ACK，继续读取 */
    
    /* 读取第三个字节（24位数据的低8位） */
    data |= I2C_ReadByte();
    I2C_NAck();  /* 发送NACK，结束读取 */
    
    I2C_Stop();  /* 发送停止条件 */
    
    /* 注意：返回的32位值中，高8位为0，低24位为有效数据 */
    return data;
}

/* 公有函数实现 */

/**
 * @brief  I2C GPIO初始化
 */
void I2C_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 使能GPIO时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    /* 初始化SCL引脚（推挽输出） */
    GPIO_InitStructure.GPIO_Pin = I2C_SCL_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  /* 开漏输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_SCL_PORT, &GPIO_InitStructure);
    
    /* 初始化SDA引脚（开漏输出） */
    GPIO_InitStructure.GPIO_Pin = I2C_SDA_PIN;
    GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);
    
    /* 初始状态：两条线都拉高 */
    I2C_SCL_HIGH();
    I2C_SDA_HIGH();
}


/**
 * @brief  INA228初始化配置
 * @param  r_shunt: 分流电阻值（欧姆）
 * @param  max_current: 最大预期电流（安培）
 * @retval 0-成功，1-失败
 */
float  f_current_lsb;
uint8_t INA228_Init(float r_shunt, float max_current)
{
    uint16_t config_value, adc_config_value, shunt_cal_value, dev_id;
    
	    /* 读取设备ID验证通信 */
    dev_id = INA228_ReadReg(INA228_REG_DEVICE_ID);
    if((dev_id & 0xFFF0) != 0x2280)  /* INA228的设备ID高12位为0x228 */
    {
        return 1;  /* 设备ID不匹配，初始化失败 */
    }
		
    // 配置寄存器：设置ADC范围±163.84mV
    config_value = 0x0010;  // ADCRANGE=1, TEMPCOMP=0等默认值
    INA228_WriteReg(INA228_REG_CONFIG, config_value);

    
    // ADC配置寄存器：连续转换所有参数，转换时间1.052ms，平均128次
    adc_config_value = 0xFB6B;  // MODE=0xF(连续), VBUSCT=5, VSHCT=5, VTCT=5, AVG=4(128次平均)
    INA228_WriteReg(INA228_REG_ADC_CONFIG, adc_config_value);

    
    // 计算并设置分流校准寄存器
    current_lsb = max_current / 524288.0f;  // 2^19
    f_current_lsb = 13107.2e6 * current_lsb * r_shunt*4;
		shunt_cal_value = (uint16_t)f_current_lsb;
    INA228_WriteReg(INA228_REG_SHUNT_CAL, shunt_cal_value);

    
    return 0;
}

/**
 * @brief  读取总线电压
 * @retval 总线电压值（单位：伏特）
 */
float INA228_ReadBusVoltage(void)
{
    uint32_t reg_val;
    float voltage;
    
    reg_val = INA228_ReadReg24(INA228_REG_VBUS)>>4;
    
    /* 总线电压：195.3125μV/LSB */
    voltage = reg_val * 195.3125e-6;
    
    return voltage;
}

/**
 * @brief  读取分流电压
 * @retval 分流电压值（单位：伏特）
 */
float INA228_ReadShuntVoltage(void)
{
    int32_t reg_val;
    float voltage;
    
    reg_val = INA228_ReadReg24(INA228_REG_VSHUNT)>>4;
    
    /* 分流电压：78.125nV/LSB */
    voltage = reg_val * 78.125e-9;
    
    return voltage;
}

/**
 * @brief  读取电流
 * @retval 电流值（单位：安培）
 */
float INA228_ReadCurrent(void)
{
    int32_t reg_val;
    float current;
    
    /* 电流寄存器是20位，存储在24位寄存器中 */
    reg_val = INA228_ReadReg24(INA228_REG_CURRENT)>>4;
    
    /* 根据校准寄存器计算实际电流值 */
    /* 简化的计算方法，实际应根据校准寄存器值计算 */
    current = reg_val * current_lsb;
    
    /* 更精确的计算：current = shunt_voltage / shunt_resistance */
    /* 这里使用分流电压除以分流电阻计算 */
//    current = INA228_ReadShuntVoltage() / g_shunt_resistance;
    
    return current;
}

/**
 * @brief  读取功率
 * @retval 功率值（单位：瓦特）
 */
float INA228_ReadPower(void)
{
    uint32_t reg_val;
    float power;
    
    /* 读取功率寄存器（24位） */
    reg_val = INA228_ReadReg24(INA228_REG_POWER);

    power = 3.2 * reg_val * current_lsb;
    
    return power;
}

/**
 * @brief  读取温度
 * @retval 温度值（单位：摄氏度）
 */
float INA228_ReadTemperature(void)
{
    int16_t reg_val;
    float temperature;
    
    reg_val = INA228_ReadReg(INA228_REG_DIETEMP);
    
    /* 温度：7.8125m°C/LSB */
    temperature = reg_val * 7.8125e-3;
    
    return temperature;
}

/**
 * @brief  测试函数：读取所有测量值
 * @param  data: 存储测量数据的结构体指针
 */
void INA228_ReadAll(INA228_Data_t *data)
{
    if(data == NULL)
        return;
    
    data->bus_voltage = INA228_ReadBusVoltage();
    data->shunt_voltage = INA228_ReadShuntVoltage();
    data->current = INA228_ReadCurrent();
//    data->power = INA228_ReadPower();
    data->temperature = INA228_ReadTemperature();
}
INA228_Data_t measurements;
/**
 * @brief  测试函数：演示INA228基本功能
 */
void INA228_Test(void)
{
//    INA228_Data_t measurements;


		/* 读取所有测量值 */
		INA228_ReadAll(&measurements);
		
		/* 在实际项目中，这里可以将数据通过串口输出或显示在屏幕上 */
		/* 由于是示例，我们只是读取数据，实际使用时需要添加输出代码 */
		
		/* 示例：在调试中查看这些值 */
		 printf("Bus Voltage: %.3f V\n", measurements.bus_voltage);
		 printf("Current: %.3f A\n", measurements.current);
//		 printf("Power: %.3f W\n", measurements.power);
		 //printf("Temperature: %.2f °C\n", measurements.temperature); 

}
