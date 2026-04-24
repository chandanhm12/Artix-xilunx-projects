/*
 * ii2c.c

 *
 *  Created on: 22-Apr-2026
 *      Author: Chandan
 */

#include "xiic.h"
#include "xparameters.h"
#include "xil_printf.h"
#include "ii2c.h"

XIic IicInstance;

int IIC_Init()
{
    int Status;

    Status = XIic_Initialize(&IicInstance, XPAR_IIC_0_DEVICE_ID);
    if (Status != XST_SUCCESS)
        return XST_FAILURE;

    XIic_Start(&IicInstance);

    return XST_SUCCESS;
}

int EEPROM_Write(u8 dev_addr, u16 mem_addr, u8 *data, int length)
{
    u8 buffer[258];
    int i;

    buffer[0] = (mem_addr >> 8);   // High byte
    buffer[1] = (mem_addr & 0xFF); // Low byte

    for (i = 0; i < length; i++)
        buffer[i + 2] = data[i];

    return XIic_Send(XPAR_IIC_0_BASEADDR,
                     dev_addr,
                     buffer,
                     length + 2,
                     XIIC_STOP);
}

int EEPROM_Read(u8 dev_addr, u16 mem_addr, u8 *data, int length)
{
    u8 addr_buf[2];

    addr_buf[0] = (mem_addr >> 8);
    addr_buf[1] = (mem_addr & 0xFF);

    // Send memory address
    XIic_Send(XPAR_IIC_0_BASEADDR,
              dev_addr,
              addr_buf,
              2,
              XIIC_REPEATED_START);

    // Read data
    return XIic_Recv(XPAR_IIC_0_BASEADDR,
                     dev_addr,
                     data,
                     length,
                     XIIC_STOP);
}



void IIC_Run()
{
    u8 write_data[4] = {10,20,30,40};
    u8 read_data[4];

    IIC_Init();

    EEPROM_Write(0x50, 0x0000, write_data, 4);
    sleep(1);
    EEPROM_Read(0x50, 0x0000, read_data, 4);

    xil_printf("Data: %d %d %d %d\r\n",
               read_data[0],
               read_data[1],
               read_data[2],
               read_data[3]);
}
