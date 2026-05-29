#include <stm32f10x.h>
#include <stm32f10x_rcc.h>
#include <stm32f10x_i2c.h>
#include <stm32f10x_gpio.h>

/**************************** Macros ****************************/
#define PCA9685_DeviceAddress  0x80
/****************************************************************/

/****************** Function Decleration **********************/
void GPIO_SETUP(void);
void I2C_SETUP(void);
void PCA9685_Reset(I2C_TypeDef * I2Cx);
void PCA9685_Transmit(I2C_TypeDef * I2Cx, uint8_t bit7_address, uint8_t mem_address, uint8_t data);
uint16_t PCA9685_Receive(I2C_TypeDef* I2CX, uint8_t Bit7_Address);
void Delay(uint32_t nTime);
/*****************************************************************/

/************************* Variables ****************************/
volatile uint32_t TimeDelay = 0;
/****************************************************************/

int main(void){

    SysTick_Config(720000);
    GPIO_SETUP();
    I2C_SETUP();



    /* PCA9685 can be reset to power-up state by transmitting 0x00
       and 0x06
    */
    PCA9685_Reset(I2C1);
    /*************************************************************/


    /* in 0xFE mem_address we can load prescaler value to change output 
       frequency. The prescale value is determined with the following 
       formula:

            prescale value = round(osc_clock/(4096*update_rate))-1

            osc_clock = 25 MHz(25000000 Hz), update_rate = desired frequency
        
       NOTE:The prescale value must be an integer value. The result needs
       to be rounded up or down.
       
       in this instance we need 50 Hz output frequency. This gives us
       122 decimal value whiich is 0x7Ah in hexadecimal value.
    */
    PCA9685_Transmit(I2C1, PCA9685_DeviceAddress, 0xFE, 0x7A);
    /*************************************************************/
    


    /* PCA9685 has 16 different LED drivers. Each LED drivers has two 12-bit registers 
       that controls PWM output. These registers are: LED_ON_H, LED_ON_L, LED_OFF_H and
       LED_OFF_L. The first two registers are used for delayin PWM output. Others
       are used for length of the PWM duty cycle.

       In order to get 1.5ms duty cycle we require to calculate the percentage
       of the PWM duty cycle. The percentage of 1.5ms is:

        1.5/20 * 100 = %7.5

       After determining the percentage, we need to figure out how many of the PWM 
       steps will be logic 1. Each LEDn driver port have 4096 PWM steps. In this 
       instance our step amount is?:

        round(%7.5 * 4096) = 307d = 0x133h
    
       Since the counter starts at 0 and ends at 4095, we will subtract 1, so 
       PWM Duty cycle time is 132h counts.

       LED_OFF_H(0x09h mem_address) = 0x01h, LED_OFF_L(0x08h mem_address) = 0x32h
    */
    PCA9685_Transmit(I2C1, PCA9685_DeviceAddress, 0x09, 0x01);
    PCA9685_Transmit(I2C1, PCA9685_DeviceAddress, 0x08, 0x32);

    while(1){

        GPIOC->ODR ^= GPIO_ODR_ODR13;
		Delay(100);
    }
}

/*************************** Delay ****************************/
void SysTick_Handler(void){
	if(TimeDelay > 0)
		TimeDelay--;
}

void Delay(uint32_t nTime){
	TimeDelay = nTime;
	while(TimeDelay != 0);
}
/************************************************************/

/************************** SETUP ***************************/
void GPIO_SETUP(void){

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

}

void I2C_SETUP(void){

    I2C_InitTypeDef I2C_InitStructure;
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_ClockSpeed = 200000;
    //I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    
    RCC_APB1PeriphClockCmd(RCC_APB1ENR_I2C1EN, ENABLE);
    I2C_Init(I2C1, &I2C_InitStructure);
    I2C_Cmd(I2C1, ENABLE);

}
/*************************************************************/

/******************** PCA9685 Functions ****************************/
void PCA9685_Reset(I2C_TypeDef* I2CX){

    uint8_t tmp = 0;

    I2C_GenerateSTART(I2CX, ENABLE);
    while(!(I2CX->SR1 & I2C_SR1_SB));
    I2C_Send7bitAddress(I2CX, 0x00, I2C_Direction_Transmitter);
    while(!(I2CX->SR1 & I2C_SR1_ADDR));
    tmp = I2CX->SR1;
    tmp = I2CX->SR2;
    I2C_SendData(I2CX, 0x06);
    while(!(I2CX->SR1 & I2C_SR1_TXE));
    I2C_GenerateSTOP(I2CX, ENABLE);

}

void PCA9685_Transmit(I2C_TypeDef* I2CX, uint8_t Bit7_Address,uint8_t mem_address, uint8_t Data){

    uint8_t tmp = 0;

    I2C_GenerateSTART(I2CX, ENABLE);
    while(!(I2CX->SR1 & I2C_SR1_SB));

    I2C_Send7bitAddress(I2CX, Bit7_Address, I2C_Direction_Transmitter);
    while(!(I2CX->SR1 & I2C_SR1_ADDR));
    tmp = I2CX->SR1;
    tmp = I2CX->SR2;

    while (!(I2C1->SR1 & I2C_SR1_TXE)); 
    I2C_SendData(I2CX, mem_address);
    while(!(I2CX->SR1 & I2C_SR1_BTF));

    while (!(I2C1->SR1 & I2C_SR1_TXE)); 
    I2C_SendData(I2CX, Data);
    while(!(I2CX->SR1 & I2C_SR1_BTF));
    
    I2C_GenerateSTOP(I2CX, ENABLE);

}

uint16_t PCA9685_Receive(I2C_TypeDef* I2CX, uint8_t Bit7_Address){

    uint8_t tmp = 0;
    uint16_t Return_Value = 0;

    I2C_GenerateSTART(I2CX, ENABLE);
    while(!(I2CX->SR1 & I2C_SR1_SB));
    I2C_Send7bitAddress(I2CX, Bit7_Address, I2C_Direction_Receiver);
    while(!(I2CX->SR1 & I2C_SR1_ADDR));
    tmp = I2CX->SR1;
    tmp = I2CX->SR2;
    Return_Value = I2C_ReceiveData(I2CX);
    while(!(I2CX->SR1 & I2C_SR1_RXNE));
    I2C_GenerateSTOP(I2CX, ENABLE);
}
/***********************************************************/