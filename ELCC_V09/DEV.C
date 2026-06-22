/*  
|=========================================================================
|
|  DEV.C  - Device Interface Task routines for ELCS
|
|  This module contains routines used to interface with and manage
|  external ELCS Devices.
|
|  The ELCS Supports up to 16 seperate remote devices at one time.
|  Each remote device will include a small PCB with an MCU called a 
|  "Device Interface".  The DevIF board manages the Lock Command State 
|  going to the device and reports the status of several interface
|  signals.
|
|  The ELCS communicates with each device using a RS485 Serial Protocol.
|  Lock and DIO commands are sent to the device and E-Stop, Lock and DIO
|  status is returned.
|
|  In addition to the Serial Link, a CPLD manages a hardware status
|  interface with each device.  The hardware status includes:
|     Interlock - connected or not
|     E-Stop - In/Out signal status
|     Status Lamp controls
|
|
|
|=========================================================================
*/

#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines
#include <stdio.h>       // printf...
#include <ctype.h>       // isprint()
#include "elcs.h"
#include "cfg.h"     // CFG defines


#define DEV_C
#include "dev.h"    // global defines
#undef  DEV_C

/*
|-------------------------------------------------------------------------
|   DEV_INIT() - initialize Device Interface Task
|
|   This routine is called once at startup to initialize the hardware and
|   software for the Device Interface Task.
|
|   This routine will:
|     1.  Initialize UART #2 for device comm
|     2.  Initialize SPI for CPLD comm
|     3.  Initialize all device status records to default states
|
|--------------------------------------------------------------------------
*/
void dev_init(void)
{

    BYTE baud_reload;

    EA = 0;    // protect from interrupts
    /* Setup UART1
     |  format: 8N1
     |  Timer 1 provides baud clock (8-bit auto-reload mode)
     |  Timer1 CLK = SYSCLK = 24.0E6
     |  for 115200 baud:
     |     Reload = 256-(sysclk/2*baud)=256-(24.0E6/2/115200)=256-104.16=152
     |  for 250000 baud:
     |     Reload = 256-(sysclk/2*baud)=256-(24.0E6/2/250000)=256-48.0=208
     |  for 500000 baud:
     |     Reload = 256-(sysclk/2*baud)=256-(24.0E6/2/500000)=256-24.0=232
     */
    baud_reload = 256-baud_divisor;

    CKCON |= 0x08;   // (all) Timer1.clk=sysclk, timer0.clk=unchanged
//    TH1 = 150;       // 115200 baud
//    TH1 = 207;       // 250000 baud
//    TH1 = 232;       // 500000 baud
    TH1 = baud_reload;

    TMOD = (TMOD & 0x0F) | 0x20;  // (all) Timer1=8-bit autoreload (mode2)
    TL1 = 0xFF;      // (all) immediate reload
    TR1 = 1;         // (a00) TCON.6 run=1

    SFRPAGE = ACTIVE2_PAGE;   /* page 0x10 */
    SCON1 = 0x10;    // (0x10) mode 0: 8-bit UART, RX enabled 

    TI1 = 0;         // SCON1.1 (0x10) ready to send
    RI1 = 0;         // SCON1.0 (0x10) none received
    EIP2 |= 0x08;    // (all) EP1=1 = high priority
    dib_rx_cnt = 0;   // RX byte counter
    dib_rx_size = 0;  // expected size of RX msg
    dib_rx_rdy = 0;   // not ready
    EIE2 |= 0x08;    // (all) ES1=1, enable UART1 interrupts (RX & TX)
    EA = 1;


}


/*
|-------------------------------------------------------------------------
|   DEV_UPDATE() - handle Device Interface Task Updats
|
|   This routine is called periodically from the main loop, typically
|   every 1.0mS to manage the device interface task.
|
|   It will monitor each device interface
|    1. read the current CPLD status
|    2. Update Device State machine
|    3. Communicate with each connected device
|    4. Update Device Status Record with latest data
|
|   Each call here will update one device, on a round robin basis. 
|   16 total calls are required to update all devices.
|
|--------------------------------------------------------------------------
*/
void dev_update(void)
{

}


/* end DEV.C */

