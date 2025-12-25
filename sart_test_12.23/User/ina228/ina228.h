/**
 * @file    ina228_driver.h
 * @brief   INA228电流监测芯片驱动头文件
 * @details 包含寄存器定义、函数声明和数据结构
 */

#ifndef __INA228_DRIVER_H
#define __INA228_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* I2C引脚定义 - 根据实际硬件连接修改 */
#define I2C_SCL_PORT        GPIOB
#define I2C_SCL_PIN         GPIO_Pin_10
#define I2C_SDA_PORT        GPIOB
#define I2C_SDA_PIN         GPIO_Pin_11

/* I2C引脚操作宏 */
#define I2C_SCL_HIGH()      GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN)
#define I2C_SCL_LOW()       GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN)
#define I2C_SDA_HIGH()      GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN)
#define I2C_SDA_LOW()       GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN)

/* SDA引脚输入输出模式切换 */
#define I2C_SDA_INPUT()     {GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = I2C_SDA_PIN; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
                             GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);}
                             
#define I2C_SDA_OUTPUT()    {GPIO_InitTypeDef GPIO_InitStructure; \
                             GPIO_InitStructure.GPIO_Pin = I2C_SDA_PIN; \
                             GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; \
                             GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; \
                             GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);}

/* INA228 I2C地址（7位） */
#define INA228_I2C_ADDR     0x40  /* ADDR引脚接地时的地址 */

/* INA228寄存器地址定义 */
#define INA228_REG_CONFIG           0x00  /* 配置寄存器 */
#define INA228_REG_ADC_CONFIG       0x01  /* ADC配置寄存器 */
#define INA228_REG_SHUNT_CAL        0x02  /* 分流校准寄存器 */
#define INA228_REG_SHUNT_TEMPCO     0x03  /* 分流温度系数寄存器 */
#define INA228_REG_VSHUNT           0x04  /* 分流电压测量值 */
#define INA228_REG_VBUS             0x05  /* 总线电压测量值 */
#define INA228_REG_DIETEMP          0x06  /* 温度测量值 */
#define INA228_REG_CURRENT          0x07  /* 电流计算结果 */
#define INA228_REG_POWER            0x08  /* 功率计算结果 */
#define INA228_REG_ENERGY           0x09  /* 能量累加器 */
#define INA228_REG_CHARGE           0x0A  /* 电荷累加器 */
#define INA228_REG_DIAG_ALRT        0x0B  /* 诊断和警报标志 */
#define INA228_REG_SOVL             0x0C  /* 分流电压过压限值 */
#define INA228_REG_SUVL             0x0D  /* 分流电压欠压限值 */
#define INA228_REG_BOVL             0x0E  /* 总线电压过压限值 */
#define INA228_REG_BUVL             0x0F  /* 总线电压欠压限值 */
#define INA228_REG_TEMP_LIMIT       0x10  /* 温度过温限值 */
#define INA228_REG_PWR_LIMIT        0x11  /* 功率过功率限值 */
#define INA228_REG_MANUFACTURER_ID  0x3E  /* 制造商ID */
#define INA228_REG_DEVICE_ID        0x3F  /* 设备ID */

/* 配置寄存器位定义 */
#define INA228_CONFIG_RST           (1 << 15)  /* 软复位 */
#define INA228_CONFIG_CONVDLY_SHIFT 6
#define INA228_CONFIG_CONVDLY_MASK  (0xFF << 6)  /* 转换延迟 */

/* ADC配置寄存器位定义 */
#define INA228_ADC_CONFIG_MODE_SHIFT 12
#define INA228_ADC_CONFIG_MODE_MASK  (0x7 << 12)  /* 操作模式 */

/* 操作模式定义 */
#define INA228_MODE_SHUTDOWN        0x0
#define INA228_MODE_TRIG_BUS        0x1
#define INA228_MODE_TRIG_SHUNT      0x2
#define INA228_MODE_TRIG_TEMP       0x3
#define INA228_MODE_TRIG_ALL        0x4
#define INA228_MODE_CONT_BUS        0x5
#define INA228_MODE_CONT_SHUNT      0x6
#define INA228_MODE_CONT_TEMP       0x7
#define INA228_MODE_CONT_ALL        0x8

/* 测量数据结构体 */
typedef struct
{
    float bus_voltage;      /* 总线电压（V） */
    float shunt_voltage;    /* 分流电压（V） */
    float current;          /* 电流（A） */
//    float power;            /* 功率（W） */
    float temperature;      /* 温度（°C） */
} INA228_Data_t;

/* 公有函数声明 */

/* I2C初始化函数 */
void I2C_GPIO_Init(void);

/* INA228驱动函数 */
uint8_t INA228_Init(float r_shunt, float max_current);
float INA228_ReadBusVoltage(void);
float INA228_ReadShuntVoltage(void);
float INA228_ReadCurrent(void);
float INA228_ReadPower(void);
float INA228_ReadTemperature(void);
void INA228_ReadAll(INA228_Data_t *data);
void INA228_Test(void);

#ifdef __cplusplus
}
#endif

#endif /* __INA228_DRIVER_H */
