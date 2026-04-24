/*
 * i2c_full_write_read.c

 *
 *  Created on: 22-Apr-2026
 *      Author: Chandan
 */

//#define EEPROM_SIZE   4096     // change based on your chip
//#define PAGE_SIZE     16


#include "xiic.h"
#include "xparameters.h"
#include "xil_printf.h"
#include "ii2c.h"
#include "sleep.h"

#include "xuartlite.h"

XUartLite UartInstance;

int UART_Init()
{
    int Status;

    Status = XUartLite_Initialize(&UartInstance, XPAR_UARTLITE_0_DEVICE_ID);
    if (Status != XST_SUCCESS)
        return XST_FAILURE;

    return XST_SUCCESS;
}

XIic IicInstance;

//#define IIC_DEVICE_ID   XPAR_IIC_0_DEVICE_ID
#define EEPROM_ADDR     0x50
#define EEPROM_SIZE     4096
#define PAGE_SIZE       32

int IIC_Init_1()
{
    int Status;

    Status = XIic_Initialize(&IicInstance, XPAR_IIC_0_DEVICE_ID);
    if (Status != XST_SUCCESS)
        return XST_FAILURE;

    XIic_Start(&IicInstance);

    return XST_SUCCESS;
}

int EEPROM_Write_Page(u8 dev_addr, u16 mem_addr, u8 *data, u8 length)
{
    u8 buffer[PAGE_SIZE + 2];

    /* 16-bit memory address */
    buffer[0] = (mem_addr >> 8) & 0xFF;  // High byte
    buffer[1] = mem_addr & 0xFF;         // Low byte

    /* Copy data */
    for (int i = 0; i < length; i++)
    {
        buffer[i + 2] = data[i];
    }

    int Status = XIic_Send(IicInstance.BaseAddress,dev_addr,buffer,length + 2,XIIC_STOP);

    if (Status != (length + 2))
        return XST_FAILURE;

    usleep(5000); // write cycle delay

    return XST_SUCCESS;
}

int EEPROM_Read_Page(u8 dev_addr, u16 mem_addr, u8 *data, u8 length)
{
    u8 addr_buf[2];

    addr_buf[0] = (mem_addr >> 8) & 0xFF;
    addr_buf[1] = mem_addr & 0xFF;

    /* Send address first */
    int Status = XIic_Send(IicInstance.BaseAddress,dev_addr,addr_buf,2,XIIC_REPEATED_START);

    if (Status != 2)
        return XST_FAILURE;

    /* Read data */
    Status = XIic_Recv(IicInstance.BaseAddress,dev_addr,data,length,XIIC_STOP);

    if (Status != length)
        return XST_FAILURE;

    return XST_SUCCESS;
}


//void EEPROM_Write_All(u8 dev_addr)
//{
//    u8 buffer[PAGE_SIZE];
//
//    for (u16 page = 0; addr < EEPROM_SIZE; page++)
//    {
//        // Fill data pattern (example)
//        for (int i = 0; i < PAGE_SIZE; i++)
//        {
//            buffer[i] = (addr + i) & 0xFF;  // pattern data
//        }
//
//        EEPROM_Write(dev_addr, addr, buffer, PAGE_SIZE);
//
//        usleep(5000); // EEPROM write delay (~5ms)
//    }
//
//    xil_printf("Full EEPROM Write Done\r\n");
//}

void EEPROM_Write_Full(u8 dev_addr)
{
    u8 buffer[PAGE_SIZE];

    for (u16 page = 8; page < 128; page++)
    {
        u16 mem_addr = page * PAGE_SIZE;

        for (int i = 0; i < PAGE_SIZE; i++)
        {
            buffer[i] = (mem_addr + i) & 0xFF;
        }

        if (EEPROM_Write_Page(dev_addr, mem_addr, buffer, PAGE_SIZE) != XST_SUCCESS)
        {
            xil_printf("Write ERROR at page %d\r\n", page);
            return;
        }

//        xil_printf("Page %d written OK\r\n", page);
    }

    xil_printf("Full EEPROM Write Done\r\n");
}

//void EEPROM_Read_All(u8 dev_addr)
//{
//    u8 buffer[PAGE_SIZE];
//
//    for (u16 addr = 0; addr < EEPROM_SIZE; addr += PAGE_SIZE)
//    {
//        EEPROM_Read(dev_addr, addr, buffer, PAGE_SIZE);
//
//        xil_printf("Addr 0x%04X: ", addr);
//
//        for (int i = 0; i < PAGE_SIZE; i++)
//        {
//            xil_printf("%02X ", buffer[i]);
//        }
//
//        xil_printf("\r\n");
//    }
//
//    xil_printf("Full EEPROM Read Done\r\n");
//}

void EEPROM_Read_Full(u8 dev_addr)
{
    u8 buffer[PAGE_SIZE];

    for (u16 page = 8; page < 128; page++)
    {
        u16 mem_addr = page * PAGE_SIZE;

        if (EEPROM_Read_Page(dev_addr, mem_addr, buffer, PAGE_SIZE) != XST_SUCCESS)
        {
            xil_printf("Read ERROR at page %d\r\n", page);
            return;
        }

        xil_printf("\r\nPAGE %d:\r\n", page);

        for (int i = 0; i < PAGE_SIZE; i++)
        {
            xil_printf("%03d ", buffer[i]);
        }
    }

    xil_printf("\r\nRead Complete\r\n");
}

void EEPROM_Verify_Full(u8 dev_addr)
{
    u8 buffer[PAGE_SIZE];

    for (u16 page = 8; page < 128; page++)
    {
        u16 mem_addr = page * PAGE_SIZE;

        if (EEPROM_Read_Page(dev_addr, mem_addr, buffer, PAGE_SIZE) != XST_SUCCESS)
        {
            xil_printf("Verify READ ERROR at page %d\r\n", page);
            return;
        }

        for (int i = 0; i < PAGE_SIZE; i++)
        {
            u8 expected = (mem_addr + i) & 0xFF;

            if (buffer[i] != expected)
            {
                xil_printf("Mismatch at page %d index %d: exp=%d read=%d\r\n",
                           page, i, expected, buffer[i]);
                return;
            }
        }

        xil_printf("Page %d VERIFIED\r\n", page);
    }

    xil_printf("Verification SUCCESS\r\n");
}

void EEPROM_Write_Address_Table()
{
    u8 buffer[PAGE_SIZE];
    u16 page_index = 0;

    for (u16 addr = 0; addr < EEPROM_SIZE; addr += PAGE_SIZE)
    {
        u16 table_page = page_index / 16;   // 16 entries per page
        u16 offset = (page_index % 16) * 2;

        /* Read existing table page */
        EEPROM_Read_Page(EEPROM_ADDR, table_page * PAGE_SIZE, buffer, PAGE_SIZE);

        /* Store address */
        buffer[offset]     = (addr >> 8) & 0xFF;
        buffer[offset + 1] = addr & 0xFF;

        /* Write back */
        EEPROM_Write_Page(EEPROM_ADDR, table_page * PAGE_SIZE, buffer, PAGE_SIZE);

        page_index++;
    }

    xil_printf("Address Table Stored (Pages 0–7)\r\n");
}

u16 EEPROM_Get_Page_Address(u16 page_number)
{
    u8 buffer[PAGE_SIZE];

    u16 index = page_number - 1;
    u16 table_page = index / 16;
    u16 offset = (index % 16) * 2;

    EEPROM_Read_Page(EEPROM_ADDR, table_page * PAGE_SIZE, buffer, PAGE_SIZE);

    u16 addr = (buffer[offset] << 8) | buffer[offset + 1];

    return addr;
}

void EEPROM_Read_By_PageNumber(u16 page_number)
{
    u8 buffer[PAGE_SIZE];

    if (page_number < 1 || page_number > 128)
    {
        xil_printf("Invalid Page Number!\r\n");
        return;
    }

    u16 addr = EEPROM_Get_Page_Address(page_number);

    if (EEPROM_Read_Page(EEPROM_ADDR, addr, buffer, PAGE_SIZE) != XST_SUCCESS)
    {
        xil_printf("Read Error!\r\n");
        return;
    }

    xil_printf("\r\nPAGE %d DATA:\r\n", page_number);

    for (int i = 0; i < PAGE_SIZE; i++)
    {
        xil_printf("%03d ", buffer[i]);
    }

//    for (int i = 0; i < PAGE_SIZE; i += 2)
//    {
//        u16 addr = (buffer[i] << 8) | buffer[i + 1];
//        xil_printf("%05d ", addr);
//    }
}

void UART_Page_Select()
{
    char rx_buffer[5];
    int idx = 0;
    u8 ch;

    xil_printf("\r\nEnter Page Number (1–128):\r\n");

    while (1)
    {
        int received = XUartLite_Recv(&UartInstance, &ch, 1);

        if (received == 1)
        {
            if (ch == '\r')
            {
                rx_buffer[idx] = '\0';

                int page = atoi(rx_buffer);

                xil_printf("\r\nSelected Page: %d\r\n", page);

                EEPROM_Read_By_PageNumber(page);

                idx = 0;
                xil_printf("\r\nEnter Page Number:\r\n");
            }
            else
            {
                if (idx < 4)
                {
                    rx_buffer[idx++] = ch;
                    xil_printf("%c", ch);  // echo back
                }
            }
        }
    }
}
//void IIC_Full_Run()
//{
//    if (IIC_Init_1() != XST_SUCCESS)
//    {
//        xil_printf("I2C Init Failed!\r\n");
//        return;
//    }
//
//    xil_printf("Writing EEPROM...\r\n");
//    EEPROM_Write_Full(EEPROM_ADDR);
//
//    sleep(1);
//
//    xil_printf("\r\nReading EEPROM...\r\n");
//    EEPROM_Read_Full(EEPROM_ADDR);
//
//    xil_printf("\r\nVerifying EEPROM...\r\n");
//    EEPROM_Verify_Full(EEPROM_ADDR);
//
//
//}

void IIC_Full_Run()
{
    if (IIC_Init_1() != XST_SUCCESS)
    {
        xil_printf("I2C Init Failed!\r\n");
        return;
    }

    if (UART_Init() != XST_SUCCESS)
    {
        xil_printf("UART Init Failed!\r\n");
        return;
    }

    xil_printf("System Ready\r\n");

    EEPROM_Write_Full(EEPROM_ADDR);

    EEPROM_Write_Address_Table();

    UART_Page_Select();
}




