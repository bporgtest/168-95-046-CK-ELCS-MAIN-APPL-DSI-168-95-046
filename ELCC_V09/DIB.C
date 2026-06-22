/*
|=========================================================================
|
|  DIB.C  - Device Interface Board Task routines for ELCC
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
|  Functions Included here:
|
|   DIB_INIT() - initialize Device Interface Task
|   DIB_UPDATE() - handle Device Interface Task Updats
|   DIB_SET_ST()  - set new state
|   DIB_SHW_ST()  - show DIB State
|   DIB_CHK_RUN_ST() - check RUN state transitions
|   DIB_SET_FLT()  - set Fault Code
|   DIB_SHW_FLT()  - show Fault Code
|   DIB_DO_CMD()  -  Send a command message to the DIB
|   DIB_TX() - send char to DIB
|   DIB_UART1_ISR()  -   UART1 interrupt service routine
|   DIB_SHW_RSP()  -   show Response values
|   DIB_SHW_CMD()  -   show Command Message
|   DIB_CPLD_IO() -  DIB CPLD IO update
|   DIB_CALC_CRC()  -  compute running CRC
|   DIB_SHW_CPSTAT() - show CPLD status
|   DIB_GET_ID()  -  Request Device ID
|   DIB_CLR_ID()  -  clear Device ID values
|   DIB_SHW_ID()  -   show device ID info
|   DIB_SHW_DEVICEID()  -   show device ID value
|   DIB_GET_SW_NAME()  -  Get Software Name
|   DIB_GET_STAT()  -  Request Device Status Report
|   DIB_GET_BOOTSTAT() - Send GETSTAT cmd
|   DIB_SET_UPDATE() - send UPDATE cmd
|   DIB_RX_STAT() - Process received Status message
|   DIB_SHW_STAT()  -   show device status
|   DIB_SHW_FLASH_STAT() -  show flash status
|   DIB_SHW_DIPSW() - show device DIPSW
|   DIB_SHW_LOCK() - show Flash Lock state
|   DIB_SHW_APP_END() - show App End value
|   DIB_SHW_APP_SIZ() - show App SIZ value
|   DIB_SHW_SYS_ES() - show System ES
|   DIB_SHW_LOC_ES() - show Local ES
|   DIB_SHW_DEV_ES() - show Device ES
|   DIB_SHW_LOOP_ES() - show Loop ES status
|   DIB_SHW_SYS_LOCK() - show SYS Lock state
|   DIB_SHW_LOC_LOCK() - show Local Lock state
|   DIB_SHW_DEV_LOCK() - show Device Lock State
|   DIB_SHW_LOOP_LOCK() - show Loop Lock state
|   DIB_SHW_DOUT() - show DOUT states
|   DIB_SHW_DIN() - show DIN states
|   DIB_SHW_TMOUT() - show Comm Timeout Event
|   DIB_SHW_RST() - show RESET EVT
|   DIB_SHW_RSV1() - show RSV1 value
|   DIB_SHW_RSV2() - show RSV2 value
|   DIB_SHW_RUN() - show RUN value
|   DIB_SHW_COMMCFG() - show COMM_CFG
|   DIB_SHW_COMMID() - show Comm ID value
|   DIB_SHW_COMMOK() - show COMM OK state
|   DIB_SHW_STATE() - show STATE value
|   DIB_SHW_ERR() - show ERROR value
|   DIB_SHW_ESLCMD()  -   show device command status
|   SHW_OK()  -  show OK or BAD message
|   DIB_SET_MODE()  -  Set Device Mode (App, Boot, None)
|   DIB_SHW_MODE()  -   show device MODE
|   DIB_CLR_BOOT_STAT()  -  Clear Boot Status Values
|   DIB_CLR_APP_STAT()  -  Clear APP Status Values
|   DIB_SET_PWR() - turn device Power ON/OFF
|   DIB_GET_CONFIG()  -  Request Device Config Data
|   DIB_SHW_CONFIG() - show device CONFIG values
|   DIB_SHW_CFG_1() - show CFG part 1
|   DIB_SHW_CFG_2() - show CFG part 2
|   DIB_CLR_CONFIG() - clear device config values for unknown state
|   DIB_CLRDEV_CMD() - send clear device command
|   DIB_SHW_CH() - print channel on new line
|   DIB_SEL_ESL_CMD() - set ESL Cmd and print changes
|   DIB_CLEAR_ALL() - clear all devices to NONE
|   DIB_CFG_INIT() - copy config[] items to dib_cfg struc
|   DIB_SET_DOUT() - set single DOUT on/off
|   DIB_SET_ENABLES() - set enables for each channel
|   DIB_LOCK_ENABLE_SET() - set channel Lock Enable
|   SHW_DIB_LOCK_ENABLE() - print Lock Enable state
|
|=========================================================================
*/

#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines
#include <stdio.h>       // printf...
#include <ctype.h>       // isprint()
#include "elcc.h"
#include "cfg.h"     // CFG defines


#define DIB_C
#include "dib.h"    // global defines
#undef  DIB_C

#include "can.h"     // CAN routines
#include "svc.h"         // SVC defines




/*
|-------------------------------------------------------------------------
|   DIB_INIT() - initialize Device Interface Task
|
|   This routine is called once at startup to initialize the hardware and
|   software for the Device Interface Task.
|
|   This routine will:
|     1.  Initialize UART1 for device comm
|     2.  Initialize SPI for CPLD comm
|     3.  Initialize all device status records to default states
|
|--------------------------------------------------------------------------
*/
void dib_init(void)
{

    BYTE baud_reload;

    // Start with device power disabled
    dib_set_pwr(0);  // turn OFF

    // Start with RS485 in RX Mode
    RX_EN = 1;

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
    baud_reload = 256-config[CFG_BAUD_DIV];

    CKCON |= 0x08;   // (all) Timer1.clk=sysclk, timer0.clk=unchanged
    TH1 = baud_reload;

    TMOD = (TMOD & 0x0F) | 0x20;  // (all) Timer1=8-bit autoreload (mode2)
    TL1 = 0xFF;      // (all) immediate reload
    TR1 = 1;         // (a00) TCON.6 run=1

    SFRPAGE = ACTIVE2_PAGE;   /* page 0x10 */
    SCON1 = 0x10;    // (0x10) mode 0: 8-bit UART, RX enabled

    TI1 = 0;         // SCON1.1 (0x10) ready to send
    RI1 = 0;         // SCON1.0 (0x10) none received

    SFRPAGE = ACTIVE_PAGE;   /* page 0 */
    // Note: doc is wrong - EIP2 only in page 00 and 0F, not all pages
    EIP2 |= 0x08;    // (all) EP1=1 = high priority
    dib_rx_cnt = 0;   // RX byte counter
    dib_rx_size = 0;  // expected size of RX msg
    dib_rx_rdy = 0;   // not ready
    EIE2 |= 0x08;    // (all) ES1=1, enable UART1 interrupts (RX & TX)
    EA = 1;


    /*
    |  Setup SPI for CPLD interface (Note: repeats original init)
    */
    SFRPAGE = ACTIVE_PAGE;   // SPI page (0)
    SPI0CN  = 0x0F;   // (0) SPI enabled in 4-wire Single-Master Mode, (NSSMD1=1)
    SPI0CFG = 0x47;   // (0) NSS_pin/=HIGH (NSSMD0=1) and SCK_pin=LOW when idle.
                      // (0) SDI is sampled on SCK's 1st edge (rising edge).
    SPI0CKR = 11;     // (0) SCK rate is 1.0MHz = (SYSCLK/2)/(SPI0CKR+1) = 12MHz/12
//    SPI0CKR = 23;     // (0) SCK rate is 500KHz = (SYSCLK/2)/(SPI0CKR+1) = 12MHz/24


    // Clear all device status data
    dib_clear_all();

    // copy all config[] items to dib_cfg struc
    dib_cfg_init();

}


/*
|-------------------------------------------------------------------------
|   DIB_UPDATE() - handle Device Interface Task Updats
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
|
|   Timing in RUN state is tight and each device must be polled with
|   50mS otherwise a timeout will occur and system will Stop (Lock).
|   In all other non-run states, timing is loose and is not critical.
|
|--------------------------------------------------------------------------
*/
void dib_update(void)
{


    static xdata BYTE dib_intlk_flt = 0;
    static xdata BYTE all_clear = 0;
    BYTE cp_stat;
    BYTE cp_dat;
    BYTE new_val;
    BYTE stat;


    static xdata BYTE led_cnt;
    static xdata BYTE led_ch;


    // In service mode - force only one comm channel
    // This is needed for all communications.  All other channels are
    // not updated.
    if(sys_svc_mode)
        dib_ch = dib_svc_ch;

    //  Select this channel for RS485 COMM
    cp_dat = CP_COM_ENB+CP_WR_ENB;

    // Rear panel LINK LED ON if link is active
    // or show scanning pattern for fun
    if((led_ch == dib_ch)
      || (dib_stat[dib_ch].lnk_st & LK_ACT))
        cp_dat |= CP_LNK_LED;


    if(dib_stat[dib_ch].lnk_st & LK_STOP)
        cp_dat |= CP_STP_LED;

    // Write & Read CPLD - set Comm channel etc.
    cp_stat = dib_cpld_io(dib_ch, cp_dat);

    // Debounce - all CPLD status bits must be stable for [CFG_CPST_DB] readings
    // Note: CFG_CPST_DB=0 means no debounce
    if(cp_stat != dib_stat[dib_ch].cpstat_lst){
        dib_stat[dib_ch].cpstat_lst = cp_stat;
        dib_stat[dib_ch].cpstat_db = (BYTE)config[CFG_CPST_DB];
    }
    if(dib_stat[dib_ch].cpstat_db > 0){
        dib_stat[dib_ch].cpstat_db--;
        cp_stat = dib_stat[dib_ch].cpstat;  // no change
    }
    // else stable - use new cpstat

    new_val = cp_stat ^ dib_stat[dib_ch].cpstat;
    if(new_val){
        dib_stat[dib_ch].cpstat = cp_stat;
        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08)
            dib_shw_cpstat(dib_ch, new_val);
    }

    // Interlock logic common to all states
    if(cp_stat & CP_ILL_ST) {   // High means Interlock Fault
        dib_intlk_flt = 1;  // This channel is bad (causes power to be shutoff below)
        dib_stat[dib_ch].intlk_flt = 1;  // 1=fault

        // Set Interlock Fault on first occurance
        if(dib_stat[dib_ch].fault_code != DEV_FLT_INTLK) {

            // force DEV_FLT_INTLK to override other errors 
            // (this is helpful since sometimes a DEV_FLT_NODEV fault occurs at same time)
            dib_stat[dib_ch].fault_code = DEV_FLT_NONE;  
    
            // Also clear previous System DEVICE faults        
            if(sys_fault_code == SYS_FLT_DEVFLT)
                sys_fault_code = SYS_FLT_NONE;

            dib_set_flt(dib_ch, DEV_FLT_INTLK, cp_stat);  // Interlock Fault
            dib_set_st(dib_ch, DEV_FAULT_ST);
        }
    }
    else if((cp_stat & CP_ILH_ST)  // High means No Device
             || (!dib_pwr_ok) ) {  // all device power is off
        dib_stat[dib_ch].intlk_flt = 0;  // 0=No Fault
        if(dib_stat[dib_ch].devst != DEV_NODEVICE_ST) {    // was previously connected
            dib_set_st(dib_ch, DEV_NODEVICE_ST);
        }

    }
    else if(sys_state == SYS_SVC_ST) {
        if(dib_stat[dib_ch].devst != DEV_SVC_ST)
            dib_set_st(dib_ch, DEV_SVC_ST);
    }


    // Local ESTOP state
    // 0:No ES, 1:Estop On, 2:Estop Off
    // Drives Front Panel LEDS
    if(cp_stat & CP_BYP_ST)
        dib_stat[dib_ch].loc_estop = 0;  // no ESTOP
    else if(cp_stat & CP_LOC_ST)  // 1=Local Relay closed
        dib_stat[dib_ch].loc_estop = 2;  // Estop Off
    else
        dib_stat[dib_ch].loc_estop = 1;  // Estop ON

    // Local Lock State
    // 0:no lock, 1:Lock On, 2:Lock Off, 3:Lock Disabled
    // Drives Front Panel LEDS
    // Show Disabled - even if no Local Lock
    if(!dib_stat[dib_ch].lock_enable)
        dib_stat[dib_ch].loc_lock = 3;  // Lock Disabled  (flash blue)
    else if(!(dib_port_cfg[dib_ch].cfg_lkcap & LKCAP_GEN))  // 0=No Local Lock
        dib_stat[dib_ch].loc_lock = 0;  // no LOCK (off)
    else if(sys_lock_ch[dib_ch])  // 1=Local Lock ON
        dib_stat[dib_ch].loc_lock = 1;  // LOCK On  (Orange)
    else
        dib_stat[dib_ch].loc_lock = 2;  // LOCK Off (blue)


    //---- Do State Logic ----
    switch(dib_stat[dib_ch].devst){
        case DEV_NODEVICE_ST:   // 0

            if((sys_state == SYS_INIT_ST)   // hold until system INIT is cleared
               || !dib_pwr_ok){             // hold until power is UP
                dib_stat[dib_ch].ready = 0;      // Not READY
            }
            // Wait for Device to be connected and interlocks detected
            // Once attached, go to INIT state
            // Note: Once we reach RUN state, don't init any newly attached devices
            //       to avoid extra printouts etc.
            else if( ((cp_stat & (CP_ILL_ST+CP_ILH_ST)) == 0)    // Low+Low means attached
                && (sys_state != SYS_RUN_ST) ){   // don't re-init in RUN state
                dib_stat[dib_ch].ready = 0;      // Not READY
                dib_stat[dib_ch].intlk_flt = 0;  // 0=No Fault
                // So long as power is ON - start init
                if(dib_pwr_ok) {
                    // if we previously had a fault - hold in halt state until cleared
                    if(dib_stat[dib_ch].fault_code != DEV_FLT_NONE)
                        dib_set_st(dib_ch, DEV_FAULT_ST);
                    else  // normal - proceed with INIT...
                        dib_set_st(dib_ch, DEV_INIT_ST);
                }
            }
            else if(dib_port_cfg[dib_ch].cfg_id != 0) {  // Non-zero ID means required device

                // Config Fault
                if(dib_stat[dib_ch].fault_code == DEV_FLT_NONE) {
                    dib_shw_ch(dib_ch);
                    printf("*** Missing Device, expected:%u",
                                dib_port_cfg[dib_ch].cfg_id);
                    dib_set_flt(dib_ch, DEV_FLT_NODEV, dib_port_cfg[dib_ch].cfg_id);  // no device fault
                    // Note: stay in NODEVICE_ST, rather than FAULT_ST
                    // *** Note: change this to goto FAULT_ST?
                }

                // Possible to disable Lock - even if device is missing
                if((dib_stat[dib_ch].lock_enable)                   // 0=bypassed (remote or FP)
                  && (dib_port_cfg[dib_ch].cfg_lkcap & LKCAP_GEN))  // 1=Local Lock Capable
                    sys_lock_ch_set(dib_ch, 1);  // force LOCK
                else
                    sys_lock_ch_set(dib_ch, 0);  // UNLOCK

                dib_stat[dib_ch].link = 3;       // Blink LINK LED
                dib_stat[dib_ch].ready = 0;      // Not READY
            }
            else if (!(cp_stat & CP_BYP_ST)) {  // E-stop is Not Bypassed
                // (Added V0.07 9-26-11)
                // Here we are not exepecting a device, but e-stop is not
                // bypassed, so we have a fault even if configuration
                // is for no device...
                if(dib_stat[dib_ch].fault_code == DEV_FLT_NONE) {
                    dib_shw_ch(dib_ch);
                    printf("*** EStop Should be Bypassed");
                    dib_set_flt(dib_ch, DEV_FLT_ESBYP, 0);  // EStop Bypass Fault
                    // Force System Fault (even though ID==0)
                    sys_set_flt(SYS_FLT_DEVFLT, DEV_FLT_ESBYP + ((WORD)(dib_ch+1)<<8));
                    // hold in NODEVICE state..
                }
                dib_stat[dib_ch].link = 3;       // Blink LINK LED
                dib_stat[dib_ch].ready = 0;      // Not READY
            }
            else {
                // Else there is no device and no device is expected (All OK)
                sys_lock_ch_set(dib_ch, 0);  // UNLOCK
                dib_stat[dib_ch].link = 0;       // LINK LED OFF
                dib_stat[dib_ch].ready = 1;      // READY - no device
            }
            break;

        case DEV_INIT_ST:    // 3
            // INIT State - establish communications with device
            // and read and verify all configuration data
            // If OK, proceed to READY state
            //

            // Ping DIB until it responds
            // (allow 1.0 Sec to wakeup after connection)
            if(dib_get_appstat(dib_ch) != DEV_APP){
                dib_stat[dib_ch].comm_cnt++;
                if(dib_stat[dib_ch].comm_cnt > 50){

                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x100);  // Status Comm Fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                     break;
                }
            }
            else if(dib_stat[dib_ch].dly_cnt != 0){
                // Here we wait for a short time to allow
                // all channels to initialize without causing
                // severe CAN bus crunches etc.
                //
                // Each of the channels has a staggered delay.
                dib_stat[dib_ch].dly_cnt--;

                // PING DIB
                dib_get_appstat(dib_ch);
            }
            else {     // proceed with INIT
                // Device Initialization:
                // 1. Get ID
                // 2. Get Name
                // 3. Get Config
                // 4. Clear Status & Errors
                // 5. Get Status
                // 6. Verify Device is Ready
                // 7. Go to Run State

                // Set Initial Device Cmds and Get updated status (ensures RUN is off)
                new_val = ESL_LOCK_CMD;   // LOCK, no RUN
                if(sys_estop)
                    new_val |= ESL_ESTOP_CMD;    // true SYS_ESTOP
                if(!dib_stat[dib_ch].lock_enable)
                    new_val |= ESL_LOCK_BYPASS;
                dib_set_esl_cmd(dib_ch, new_val);
                dib_stat[dib_ch].dout_cmd = 0;

                if(dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd) != DEV_APP){
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x500);  // Status Comm Fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                     break;
                }

                // Get ID and Name
                if(dib_get_id(dib_ch) != DEV_APP){
                     // error getting ID
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x200);  // ID Comm fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                     break;
                }

                // Get Config
                stat = dib_get_config(dib_ch);
//                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08)
                if((BYTE)config[CFG_DB_PRT] & DBPRT_DIB_40)
                     dib_shw_config(dib_ch);
                if(stat != 1){
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x300);  // Config Comm Fault
                     dib_set_st(dib_ch, DEV_FAULT_ST);
                     break;
                }

                // send CLR cmd
                if(dib_clrdev_cmd() != 1){
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x400);  // Status Comm Fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                     break;
                }

                // Set Initial Device Cmds and Get updated status
                if(dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd) != DEV_APP){
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x500);  // Status Comm Fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                     break;
                }

                // get status again
                dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);
                dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);
                dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);

                // Make sure DIB is ready for run mode
                if((dib_stat[dib_ch].comm_stat & (COMM_TMOUT_EVT+COMM_RST_EVT+COMM_CFG+COMM_ID+COMM_OK))
                  != (COMM_CFG+COMM_ID+COMM_OK)) {
                     dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x600 + dib_stat[dib_ch].comm_stat);  // Status Comm Fault
                     if(dib_port_cfg[dib_ch].cfg_id != 0)
                         dib_set_st(dib_ch, DEV_FAULT_ST);
                     else 
                         dib_set_st(dib_ch, DEV_NOTUSED_ST);
                }
                else {

                    // See if device ID matches Configuration...
                    if(dib_port_cfg[dib_ch].cfg_id != dib_cfg[dib_ch].id){
                        // BAD ID
                        dib_shw_ch(dib_ch);
                        printf("*** Bad ID, expected:%u  found:%u",
                            dib_port_cfg[dib_ch].cfg_id, dib_cfg[dib_ch].id);

                        // invalid
                        dib_stat[dib_ch].cfg_valid = 0;

                        // Config Fault
                        dib_set_flt(dib_ch, DEV_FLT_BADID, dib_cfg[dib_ch].id);  // ID fault
                        if(dib_port_cfg[dib_ch].cfg_id != 0)
                            dib_set_st(dib_ch, DEV_FAULT_ST);
                        else 
                            dib_set_st(dib_ch, DEV_NOTUSED_ST);
                    }
                    // EStop Capabilites must match exact
                    else if(dib_port_cfg[dib_ch].cfg_escap != dib_cfg[dib_ch].estop_cap) {
                        // BAD ES Cap
                        dib_shw_ch(dib_ch);
                        printf("*** Bad ESCap, expected:%02bXh  found:%02bXh",
                            dib_port_cfg[dib_ch].cfg_escap, dib_cfg[dib_ch].estop_cap);

                        // invalid
                        dib_stat[dib_ch].cfg_valid = 0;

                        // Config Fault
                        dib_set_flt(dib_ch, DEV_FLT_ESCAP, dib_cfg[dib_ch].estop_cap);  // ES CAP fault
                        if(dib_port_cfg[dib_ch].cfg_id != 0)
                            dib_set_st(dib_ch, DEV_FAULT_ST);
                        else 
                            dib_set_st(dib_ch, DEV_NOTUSED_ST);
                    }
                    // Lock Capabilites must match exact
                    else if(dib_port_cfg[dib_ch].cfg_lkcap != dib_cfg[dib_ch].lock_cap){
                        // BAD LOCK Cap
                        dib_shw_ch(dib_ch);
                        printf("*** Bad LKCap, expected:%02bXh  found:%02bXh",
                            dib_port_cfg[dib_ch].cfg_lkcap, dib_cfg[dib_ch].lock_cap);

                        // invalid
                        dib_stat[dib_ch].cfg_valid = 0;

                        // Config Fault
                        dib_set_flt(dib_ch, DEV_FLT_LKCAP, dib_cfg[dib_ch].lock_cap);  // Lock CAP fault
                        if(dib_port_cfg[dib_ch].cfg_id != 0)
                            dib_set_st(dib_ch, DEV_FAULT_ST);
                        else 
                            dib_set_st(dib_ch, DEV_NOTUSED_ST);
                    }
                    // Estop Bypass must agree with EStop Cap
                    else {
                        if(dib_port_cfg[dib_ch].cfg_escap & (ESCAP_GEN_1+ESCAP_GEN_2+ESCAP_GEN_3+ESCAP_GEN_4))  // E-Stop Used
                            dib_stat[dib_ch].estop_bypass = 0;  // Local E-stop is needed - expect no bypass
                        else
                            dib_stat[dib_ch].estop_bypass = 1;   // Local E-stop is not used - expect bypass

                        if(cp_stat & CP_BYP_ST)
                            stat = 1;   // e-stop bypassed
                        else
                            stat = 0;   // not bypassed


                        // If Local Estop is required but Bypassed
                        // or if not requird and not bypassed
                        // Then fault...
                        if(dib_stat[dib_ch].estop_bypass != stat){
                            dib_shw_ch(dib_ch);
                            printf("*** Bad EStop Bypass, expected:%bu  found:%bu",
                                dib_stat[dib_ch].estop_bypass, stat);

                            // invalid
                            dib_stat[dib_ch].cfg_valid = 0;

                            // Config Fault
                            dib_set_flt(dib_ch, DEV_FLT_ESBYP, stat);  // EStop Bypass Fault
                            if(dib_port_cfg[dib_ch].cfg_id != 0)
                                dib_set_st(dib_ch, DEV_FAULT_ST);
                            else 
                                dib_set_st(dib_ch, DEV_NOTUSED_ST);
                        }
                        else {  // Config is OK

                            dib_stat[dib_ch].cfg_valid = 1;

                            if(dib_port_cfg[dib_ch].cfg_id == 0)
                                // not used
                                dib_set_st(dib_ch, DEV_NOTUSED_ST);
                            else
                                // All OK - enter approriate run state
                                dib_chk_run_st();
                        }
                    }

                    // trigger CAN data to be sent
                    can_dbx_flag[dib_ch] |= (DB1_RDY+DB2_RDY+DB3_RDY+DB4_RDY);
                    break;
               }

            }
            break;


//        case DEV_STANDBY_ST:     // 5 (no longer used)
        case DEV_NO_LOC_ST:      // 6
        case DEV_LOC_ESTOP_ST:   // 7
        case DEV_ESTOP_CLR_ST:   // 8
        case DEV_LOCK_DIS_ST:    // 9
        case DEV_LOC_LOCK_ST:    // 10
        case DEV_UNLOCK_ST:      // 11

            // Set Output, Get Status
            //   ESTOP follows SYSTEM ESTOP
            //   LOCK follows SYSTEM LOCK if enabled
            //   RUN follows system run_state
            new_val = 0;

            if(sys_estop)
                new_val |= ESL_ESTOP_CMD;

            // Set device LOCK state
            // If disabled then always LOCK
            // Otherwise send SYSTEM LOCK/UNLOCK condition
            // Note: SYS_LOCK is always set in SETUP mode, so we don't
            //       need to check standby state here..
            if((sys_lock)                               // all ports LOCK if system LOCK
              || (dib_stat[dib_ch].lock_enable == 0))    // disabled ports always get LOCK cmd
                new_val |= ESL_LOCK_CMD;


            // Tell DIB's we are in RUN state if:
            //   ELCC is in RUN mode (not SETUP)
            //   unless inhibited by 'R' debug cmd
            if((sys_state == SYS_RUN_ST)   // System RUN state
              && (run_enable))  // skip RUN in debug mode (see 'R' cmd)
                new_val |= ESL_RUN_CMD;
            if(!dib_stat[dib_ch].lock_enable)
                new_val |= ESL_LOCK_BYPASS;

            // Send CMD and update device
            dib_set_esl_cmd(dib_ch, new_val);
            if(dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd) != DEV_APP){
                 dib_set_flt(dib_ch, DEV_FLT_NOCOMM, 0x700);  // Status Comm Fault
                 dib_set_st(dib_ch, DEV_FAULT_ST);
                 break;
            }

            if(new_dib_stat){  // set by dib_set_update() if status changes
                // Trigger new CAN status message
                can_dbx_flag[dib_ch] |= DB1_RDY;
                new_dib_stat = 0;
            }

            // Rear panel STOP lamp ON if either Local ESTOP or Local Lock
            if(!(dib_stat[dib_ch].cpstat & CP_LOC_ST)
                || (dib_stat[dib_ch].esl_stat & LOC_ES)
                || (dib_stat[dib_ch].esl_stat & LOC_LOCK))
                dib_stat[dib_ch].lnk_st |= LK_STOP;
            else
                dib_stat[dib_ch].lnk_st &= ~LK_STOP;


            //
            // check for DIB reported faults
            //
            if(dib_stat[dib_ch].error != DIB_NO_ERROR){
                 dib_set_flt(dib_ch, DEV_FLT_ERROR-1+dib_stat[dib_ch].error, 0);  // DIB reported Error
                 dib_set_st(dib_ch, DEV_FAULT_ST);
                 break;
            }

            //
            // Handle state logic - according to priority order
            // ------------------------------------------------


            // If device configuration changes, re-init
            if(dib_stat[dib_ch].new_flg & 0x04){
                dib_set_st(dib_ch, DEV_NODEVICE_ST);    // re-init
            }

            else {
                // Check and set Run States
                dib_chk_run_st();
            }


            // Set/Clear Lock for this channel.
            // If lock is enabled and reported then SET
            // Otherwise CLEAR.
            //
            if( (dib_stat[dib_ch].lock_enable)
                 && (dib_stat[dib_ch].esl_stat & LOC_LOCK)  // device reported LOCK state
                 && (dib_port_cfg[dib_ch].cfg_lkcap & LKCAP_GEN)  // 1=Local Lock Capable
                 )
                sys_lock_ch_set(dib_ch, 1);  // LOCK
            else
                sys_lock_ch_set(dib_ch, 0);  // UNLOCK
            break;


        case DEV_SVC_ST:    // 2
            // turn OFF FP lamps
            dib_stat[dib_ch].loc_estop = 0;  // no ESTOP
            dib_stat[dib_ch].loc_lock = 0;  // no LOCK

            // Force LOCK
            new_val = ESL_LOCK_CMD;   // LOCK, no RUN
            if(sys_estop)
                new_val |= ESL_ESTOP_CMD;    // true SYS_ESTOP
            if(!dib_stat[dib_ch].lock_enable)
                new_val |= ESL_LOCK_BYPASS;
            dib_set_esl_cmd(dib_ch, new_val);

            sys_lock_ch_set(dib_ch, 1);  // LOCK

            // Service State allows devices to be re-programmed, configured or other
            // communication based activties.
            //
            // No communication is preformed here.  Instead the service commands and the
            // svc_update() task handle the required comm with the selected channel.
            //
            // Note that in service mode, only the selected channel is serviced.
            // All other channels remain at their previous states and are not updated.
            // Data reported to the network will be unreliable in this mode.
            //
            // When service mode quits, re-init device
            if(sys_state != SYS_SVC_ST)
                dib_set_st(dib_ch, DEV_NODEVICE_ST);    // re-init
            break;

        case DEV_NOTUSED_ST:    // 4 - device isn't part of configuration
            // turn OFF FP Lock lamp
            dib_stat[dib_ch].loc_lock = 0;  // no LOCK
            // Note: E-stop lamp still functional

            // force SYS Lock
            new_val = ESL_LOCK_CMD;   // LOCK, no RUN
            if(sys_estop)
                new_val |= ESL_ESTOP_CMD;    // true SYS_ESTOP
            if(!dib_stat[dib_ch].lock_enable)
                new_val |= ESL_LOCK_BYPASS;
            dib_set_esl_cmd(dib_ch, new_val);
            dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);
            // Ignore COMM faults

            // ignore local Lock
            sys_lock_ch_set(dib_ch, 0);  // UNLOCK

            // If device configuration changes, re-init
            //  or Error was cleared
            if(dib_stat[dib_ch].new_flg & 0x04) {
                dib_set_st(dib_ch, DEV_NODEVICE_ST);    // re-init
            }
            break;


        case DEV_FAULT_ST:   // 1

            if(dib_pwr_ok) {
                // **** change to NO comm if not connected
                // **** (handle case of no device)
                //

                // Get Status if power is ON

                // *** NOTE ***
                // *** Change to this force LOCK on???
                // dib_get_appstat(dib_ch);

                // Force LOCk
                // Send True ESTOP
                // RUN off
                new_val = ESL_LOCK_CMD;  // LOCK, no RUN
                if(sys_estop)
                    new_val |= ESL_ESTOP_CMD;   // send actual SYS_ESTOP state
                if(!dib_stat[dib_ch].lock_enable)
                    new_val |= ESL_LOCK_BYPASS;
                dib_set_esl_cmd(dib_ch, new_val); // STOP, LOCK, no RUN
                dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);

            }

            // if no device and device lock is enabled - set LOCK condition
            if((dib_stat[dib_ch].lock_enable)    // device lock is enabled
             && (dib_port_cfg[dib_ch].cfg_id != 0))  // device is needed
                sys_lock_ch_set(dib_ch, 1);  // LOCK
            else
                sys_lock_ch_set(dib_ch, 0);  // UNLOCK

            // if error is cleared, try re-init
            if(dib_stat[dib_ch].fault_code == DEV_FLT_NONE){
                dib_set_st(dib_ch, DEV_NODEVICE_ST);    // re-init
            }
            break;

        default:  // Illegal State
            dib_set_flt(dib_ch, DEV_FLT_STATE, dib_stat[dib_ch].devst);  // Interlock Fault
            dib_set_st(dib_ch, DEV_FAULT_ST);
            break;

    }



    // If port is NOT ready - clear all clear
    if(!dib_stat[dib_ch].ready)
        all_clear = 0;


    //
    // Manage DIB Power Control
    //
    //  Note: CPLD interlock chain automatically disables
    //        24V pwr if any channel has a fault.
    //  Here we disable pwr as a redunant step.
    //
    //
    //  a) If any channel has a fault - turn OFF +24V device pwr
    //     Otherwise turn ON +24V device power
    //  b) Wait for interlock status to be good (all channels)
    //  c) Wait 500ms - declare power OK
    //  d) Now OK to start device initialization
    //
    //
    //  *** Note: Add System Fault if POWER doesn't come up.
    //            within some time...

    if(dib_intlk_flt) {  // set by any bad channel
        dib_set_pwr(0);  // turn OFF
        dib_pwr_ok = 0;  // tell everybody we're OFF
    }

    if((dib_ch == 15) || (sys_svc_mode)){   // once for each device scan
        // Are all channels OK?
        if(dib_intlk_flt) {  // cleared each scan, set by any bad channel
            dib_set_pwr(0);  // turn OFF
            dib_intlk_cnt = 31;  // 16msx31 ~= 500msec
            dib_pwr_ok = 0;  // tell everybody we're OFF
        }
        else {
             dib_set_pwr(1);  // turn ON
        }
        dib_intlk_flt = 0;  // clear to start next scan

        // Assume power is good 500ms after all interlocks are OK
        // note: add ADC +24V check here...
        if(!PWR_ENB_09) {  // one or more interlocks faulted
            dib_intlk_cnt = 31;  // 16msx31 ~= 500msec
        }
        else if(dib_intlk_cnt > 0){
            dib_intlk_cnt--;
        }
        else {
            dib_pwr_ok = 1;
        }


        // Update global All Clear Status
        // If all configured DIB's are clear of E-stops and Interlocks
        // then set ALL_CLEAR flag - otherwise clear.
        //
        // all_clear flag is set at start of each scan
        // then cleared for any DIB with a fault.  If it is still set
        // here then we are OK to set ALL_CLEAR.
        //
        if(dib_all_clear != all_clear){
             dib_all_clear = all_clear;
             if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08)
                 printf("\nDIB_all_clear: %bd", dib_all_clear);
        }
        all_clear = 1;  // reset for next scan

    }



    // advance channel for next time
    dib_ch++;
    if(dib_ch > 15) {
        dib_ch = 0;

        // blink STOP LED - test only
        led_cnt++;
        if(led_cnt > 4){  // every 64msec - do next LED
            led_cnt = 0;
            led_ch++;
            if(led_ch > 15)
                led_ch = 0;
        }

    }

}


/*
|-------------------------------------------------------------------------
|   DIB_SET_ST()  - set new state
|--------------------------------------------------------------------------
*/
void dib_set_st(BYTE ch, BYTE new_state)
{

    if(new_state > NUM_DEVST)
        new_state = NUM_DEVST;

    switch(new_state){
        case DEV_NODEVICE_ST:   // 0
            dib_clr_id(ch);
            dib_clr_config(ch);
            dib_clr_boot_stat(ch);
            dib_clr_app_stat(ch);

            dib_stat[ch].lnk_st &= ~(LK_ACT+LK_STOP);
            dib_set_esl_cmd(ch, ESL_ESTOP_CMD + ESL_LOCK_CMD); // STOP, LOCK, no RUN


            dib_set_flt(ch, DEV_FLT_NONE, 0);  // clear any fault
            dib_stat[ch].new_flg = 0;

            dib_stat[ch].link = 0;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 0;      // Not ready (updated within state)
            break;

        case DEV_INIT_ST:   // 3
            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].comm_cnt = 0;
            dib_set_esl_cmd(ch, ESL_ESTOP_CMD + ESL_LOCK_CMD); // STOP, LOCK, no RUN
            dib_stat[ch].link = 1;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].dly_cnt = dib_init_dly[ch];   // set initializing delay
            dib_stat[ch].ready = 0;      // Not ready
            break;

        case DEV_LOC_ESTOP_ST:    // 7
            dib_stat[ch].lnk_st |= LK_ACT+LK_STOP;   // show STOP led on jack
            dib_stat[ch].link = 2;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 0;      // Not ready
            break;

        case DEV_LOC_LOCK_ST:    // 10
            dib_stat[ch].lnk_st |= LK_ACT+LK_STOP;    // show STOP led on jack
            dib_stat[ch].link = 2;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 0;      // Not ready
            break;

        case DEV_NO_LOC_ST:     // 6
        case DEV_UNLOCK_ST:     // 11
        case DEV_LOCK_DIS_ST:   // 9
        case DEV_ESTOP_CLR_ST:  // 8
            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].link = 2;       //FP LED,  0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 1;      // Ready for system run
            break;

        case DEV_NOTUSED_ST:    // 4
            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].link = 1;       //FP LED,  0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 1;      // Ready
            break;

#if 0
        case DEV_STANDBY_ST:    // 5
            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].link = 1;       //FP LED,  0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 0;      // Not ready
            break;
#endif

        case DEV_SVC_ST:      // 2
            dib_clr_id(ch);
            dib_clr_config(ch);
            dib_clr_boot_stat(ch);
            dib_clr_app_stat(ch);

            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].link = 0;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            dib_stat[ch].ready = 0;      // Not ready
            // Send updated cmd to each DIB
            // *** this doesn't work since non-selected DIB don't update states??
            dib_set_update(dib_ch, dib_stat[dib_ch].esl_cmd, dib_stat[dib_ch].dout_cmd);
            break;

        default:
        case DEV_FAULT_ST:    // 1
            dib_stat[ch].lnk_st |= LK_ACT;
            dib_stat[ch].link = 3;       // FP LED, 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
            if(dib_port_cfg[dib_ch].cfg_id != 0)
                dib_stat[ch].ready = 0;      // Not ready
            else
                dib_stat[ch].ready = 1;      // Device not needed: Ready
            break;

    }

    if(dib_stat[ch].devst != new_state){
        dib_stat[ch].devst = new_state;
        if((BYTE)config[CFG_DB_PRT] & DBPRT_DIB_40) {
            dib_shw_ch(ch);
            dib_shw_st(ch);
        }

        // New state triggers immediate CAN status message
        can_dbx_flag[ch] |= DB1_RDY;
    }
}

/*
|-------------------------------------------------------------------------
|   DIB_SHW_ST()  - show DIB State
|--------------------------------------------------------------------------
*/
void dib_shw_st(BYTE ch)
{
    BYTE st;

    st = dib_stat[ch].devst;
    printf("St:%bd-%s", st, devst_nam[st]);
}



/*
|-------------------------------------------------------------------------
|   DIB_CHK_RUN_ST() - check RUN state transitions
|
|   This routine will check the current state conditions and set
|   an appropriate run state, if needed.
|
|   It is used during run states and also after first init.
|--------------------------------------------------------------------------
*/
void dib_chk_run_st(void)
{

    // No Local Lock or E-Stop
    if( !(dib_port_cfg[dib_ch].cfg_lkcap & LKCAP_GEN)  // No Local Lock
        && (dib_stat[dib_ch].estop_bypass != 0) )  {// No Local E-Stop
        if(dib_stat[dib_ch].devst != DEV_NO_LOC_ST)
            dib_set_st(dib_ch, DEV_NO_LOC_ST);
    }


    // If Local ESTOP is enabled
    //   and Local E-stop active
    else if((dib_stat[dib_ch].estop_bypass == 0) // E-Stop Used
    && (!(dib_stat[dib_ch].cpstat & CP_LOC_ST)   // 0=Local ESTOP relay open
       || (dib_stat[dib_ch].esl_stat & LOC_ES)) ){   // 1=Local ESTOP sensed in DIB
        if(dib_stat[dib_ch].devst != DEV_LOC_ESTOP_ST)
            dib_set_st(dib_ch, DEV_LOC_ESTOP_ST);
    }


    // No Local Lock - E-Stop Clear
    else if(!(dib_port_cfg[dib_ch].cfg_lkcap & LKCAP_GEN)){
        if(dib_stat[dib_ch].devst != DEV_ESTOP_CLR_ST)
            dib_set_st(dib_ch, DEV_ESTOP_CLR_ST);
    }

    // Lock Disabled
    else if(!dib_stat[dib_ch].lock_enable){
        if(dib_stat[dib_ch].devst != DEV_LOCK_DIS_ST)
            dib_set_st(dib_ch, DEV_LOCK_DIS_ST);
    }

    // Local Lock asserted
    else if(dib_stat[dib_ch].esl_stat & LOC_LOCK){
        if(dib_stat[dib_ch].devst != DEV_LOC_LOCK_ST)
            dib_set_st(dib_ch, DEV_LOC_LOCK_ST);
    }

    // UnLocked - OK to RUN
    else {
        if(dib_stat[dib_ch].devst != DEV_UNLOCK_ST)
            dib_set_st(dib_ch, DEV_UNLOCK_ST);
    }
}


/*
|-------------------------------------------------------------------------
|   DIB_SET_FLT()  - set Fault Code
|--------------------------------------------------------------------------
*/
void dib_set_flt(BYTE ch, BYTE new_fault, int fault_val)
{
    if(new_fault > DEV_FLT_UNKNOWN)
        new_fault = DEV_FLT_UNKNOWN;


    if( (new_fault && (dib_stat[ch].fault_code == DEV_FLT_NONE))   // Latch only first declared fault
    || ((new_fault == DEV_FLT_NONE) && (dib_stat[ch].fault_code != DEV_FLT_NONE)) ){   // Clear fault when requested


        // When clearing errors - force Re-init
        if((new_fault == DEV_FLT_NONE) && (dib_stat[ch].fault_code != DEV_FLT_NONE))
            dib_stat[ch].new_flg |= 0x04;  // force Re-Init

        dib_stat[ch].fault_code = new_fault;
        dib_stat[ch].fault_val = fault_val;

        // New Fault triggers immediate CAN status message
        can_dbx_flag[ch] |= DB1_RDY;


        if((BYTE)config[CFG_DB_PRT] & DBPRT_DIB_40) {
            dib_shw_ch(ch);
            dib_shw_flt(ch);
        }

        // set SYSTEM error - unless Port is not used
        if((new_fault != DEV_FLT_NONE)
          && (dib_port_cfg[dib_ch].cfg_id != 0))  // no system error if device isn't used
            sys_set_flt(SYS_FLT_DEVFLT, new_fault + ((WORD)(ch+1)<<8));

    }
}

/*
|-------------------------------------------------------------------------
|   DIB_SHW_FLT()  - show Fault Code
|--------------------------------------------------------------------------
*/
void dib_shw_flt(BYTE ch)
{
    BYTE flt;

    flt = dib_stat[ch].fault_code;
//    printf("\nDIB[%2bd]: Fault:%bd-%s *****", ch+1, flt, dev_flt_nam[flt]);
    printf("Fault:%bd-%s ", flt, dev_flt_nam[flt]);
    printf(" Val:%d [%04Xh]", dib_stat[ch].fault_val, dib_stat[ch].fault_val);
    if(flt)
        printf("  ***** ");
}

/*
|-------------------------------------------------------------------------
|   DIB_DO_CMD()  -  Send a command message to the DIB
|
|   This routine will send a command message to the DIB and will
|   wait for the response message to be received (or timeout).
|
|
|   The commmand to send must be passed in the global buffer as follows:
|       BYTE dib_tx_msg[DIB_TX_SIZ];
|
|       [TX_STRT_0] = StartByte 01H (SOH)
|       [TX_TYPE_1] = Command Byte  (per protocol)
|       [TX_DLEN_2] = Number of Data Bytes to follow (0..60)
|       [TX_DATA_3] = Data Byte #1  (if used)
|       ..
|       [N-2] = Data Byte #x (if used)
|       [N-1] = CRC LSB, low byte of 16-bit CRC
|       [N] = CRC MSB, high byte of 16-bit CRC
|   The StartByte and CRC codes will be added by this routine.
|
|   A success code is returned:
|        DIB_OK = 0 = OK, command was successful
|        DIB_RX_TMOUT = -1 = Timeout waiting for response
|        {others}
|
|   The message received is returned in the global buffer:
|        BYTE dib_rx_msg[DIB_RX_SIZ];
|
|  Note: DIB Channel must be selected prior to entering here.
|--------------------------------------------------------------------------
*/
int dib_do_cmd(BYTE dib_cmd, BYTE siz, WORD tmout)
{
    BYTE i;
    BYTE len;
    int stat;


    stat = DIB_OK;    // start with OK status
//    BLINK_LED_N = 0;
//    STAT_LED_N = 1;    // STAT LED on during operation

    dib_tx_msg[TX_STRT_0] = 0x01;   // Start Byte SOH
    dib_tx_msg[TX_TYPE_1] = dib_cmd;
    dib_tx_msg[TX_DLEN_2] = siz;    // number of extra DATA bytes

    // Compute CRC
    len = dib_tx_msg[TX_DLEN_2] + 5;   // Total number of bytes to send
    if(len > DIB_TX_SIZ)   // make sure we don't overrun buffer
        len = DIB_TX_SIZ;
    dib_crc = 0;
    for(i=0; i<len-2; i++)
        dib_calc_crc(dib_tx_msg[i]);
    dib_tx_msg[len-2] = LOWBYTE(dib_crc);
    dib_tx_msg[len-1] = HIGHBYTE(dib_crc);

    if((BYTE)config[CFG_DB_PRT] & DBPRT_CMD_02){
        dib_shw_cmd();
    }

    // Place Transceiver in TX mode
    RX_EN = 0;

    // Delay one character Time to allow transceiver to fully enable
    for(i=0; i<21; i++){  // delay 20 1/2 serial bit times...
        TF1 = 0;          // TCON.7 (all)
        while(!TF1){};    // TCON.7 (all)
    }

    // Now Send Message
    for(i=0; i<len; i++){
        dib_tx(dib_tx_msg[i]);
    }

    // Wait for last character to finishing sending, then disable TX mode.
    // We have a requirement that the TX enable be released no later than
    // one character time after the last bit is sent.
    // Note:  We must be careful to either not allow interrupts
    //        here which could delay when the TX_ENB is released
    //        (or make sure interrupts are faster than 1 character time).
    SFRPAGE = ACTIVE2_PAGE;   /* page 0x10 */
    while (dib_tx_busy){};    // wait until last character is sent
    RX_EN = 1;    // RX mode

    // Setup to receive response message
    dib_rx_rdy = 0;
    dib_rx_cnt = 0;  // look for Start Byte
    RI1 = 0;   // SCON1.0 (0x10) clear RX flag (in case we received junk previously)

    dib_timer = tmout;
    // dib_rx_rdy flag will be set in UART ISR when last
    // byte of message is received.
    while(!dib_rx_rdy){
        if(dib_timer == 0){
            stat = DIB_RX_TMOUT;
            break;
        }
    }
    if(stat != DIB_OK)
        goto cmd_done;   // abort if timeout

    if((BYTE)config[CFG_DB_PRT] & DBPRT_RSP_01){
        dib_shw_rsp();
    }

    // Process message
    if(dib_rx_msg[RX_STRT_0] != DIB_ENQ_05){
        stat = DIB_BAD_RSP;
        goto cmd_done;
    }

    len = dib_rx_msg[RX_DLEN_2]+5;   // total size of message

    // Verify CRC
    dib_crc = 0;
    for(i=0; i<len-2; i++)
        dib_calc_crc(dib_rx_msg[i]);
    if((dib_rx_msg[len-2] != LOWBYTE(dib_crc))
       || (dib_rx_msg[len-1] != HIGHBYTE(dib_crc))){
       stat = DIB_BAD_CRC;
        goto cmd_done;
    }


    // Else CRC is OK, calling routine can decode....
cmd_done:
//    STAT_LED_N = 1;    // STAT LED OFF
    if((stat != 0)
     && (dib_stat[dib_ch].fault_code == DEV_FLT_NONE)   // no print if already faulted
     && ((BYTE)config[CFG_DB_PRT] & DBPRT_FLT_20)){
//         STAT_LED_N = 0;    // STAT LED OFF
         printf("\ndib_do_cmd(%bd) stat:%d", dib_ch+1, stat);
//         printf("\nrx_cnt:%bd rx_buf: ", dib_rx_cnt);
//         for(i=0;i<dib_rx_cnt;i++)
//             printf("%02bX ", dib_rx_msg[i]);
    }
//    BLINK_LED_N = 1;

    return(stat);  // success status
}


/*
|-------------------------------------------------------------------------
|  DIB_TX() - send char to DIB
|
|  Note:  The RS485 Transceiver must be setup for Transmit mode
|         before coming here.
|--------------------------------------------------------------------------
*/
char dib_tx(char c)  {

    // use simple polled mode (Since we have to wait for RX anyway)
    SFRPAGE = ACTIVE2_PAGE;   /* page 0x10 */
    while(dib_tx_busy){};    // wait until previous character is sent
    dib_tx_busy = 1;         // will be cleared by ISR after sending...
    return (SBUF1 = c);      // (0x10) Send BYTE
}

/*
|--------------------------------------------------------------------
|   DIB_UART1_ISR()  -   UART1 interrupt service routine
|
|   This routine is executed when a new character is received.
|   Receive messages are stored in a buffer and once the
|   entire message is received, a ready flag is set.
|
|   For TX characters, we do simple busy bit update
|--------------------------------------------------------------------
*/
void dib_uart1_isr(void) interrupt 18   /* vector at 0x0093 */
{
    BYTE rx_char;

//    BLINK_LED_N = 0;
    DIB_BLIP = 1;
    SFRPAGE = ACTIVE2_PAGE;   /* page 0x10 */

    if(RI1) {   // SCON1.0 (0x10)
        RI1 = 0;   // SCON1.0 (0x10)
        rx_char = SBUF1;   // (0x10) get character just received
        if(dib_rx_cnt == 0){   /* are we looking for start byte? */
            if(rx_char == DIB_ENQ_05){  // Is this correct start byte?
                dib_rx_msg[0] = rx_char;
                dib_rx_size = 5;   // minimum message size
                dib_rx_cnt = 1;
            }
            // else ignore character
        }
        else {  // message already started
            dib_rx_msg[dib_rx_cnt] = rx_char;
            dib_rx_cnt++;
            if(dib_rx_cnt == 3){
               dib_rx_size += rx_char;  // add data size to message length
            }
            else if(dib_rx_cnt == dib_rx_size){  // message complete?
                dib_rx_rdy = 1;  // done flag
                dib_rx_cnt = 0;
            }
        }
    }

    // Here after sending character - clear busy flag
    if(TI1){   // SCON1.1 (0x10)
        TI1 = 0;   // SCON1.1 (0x10)
        dib_tx_busy = 0;
    }

    DIB_BLIP = 0;
//    BLINK_LED_N = 1;

}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RSP()  -   show Response values
|--------------------------------------------------------------------------
*/
void dib_shw_rsp(void)
{
    BYTE i, len;

    printf("\ndib_rx_msg[%2bu]:", dib_ch+1);
    len = dib_rx_msg[2] + 5;
    for(i=0; i<len; i++)
        printf("%02bX ", dib_rx_msg[i]);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_CMD()  -   show Command Message
|--------------------------------------------------------------------------
*/
void dib_shw_cmd(void)
{
    BYTE i, len;

    printf("\ndib_tx_msg[%2bu]:", dib_ch+1);
    len = dib_tx_msg[2] + 5;
    for(i=0; i<len; i++)
        printf("%02bX ", dib_tx_msg[i]);
}




/*
|-------------------------------------------------------------------------
|   DIB_CPLD_IO() -  DIB CPLD IO update
|
|   This routine will write one byte and read one byte from the
|   selected CPLD channel.
|
|   Pass:
|      BYTE ch;   - Channel number 0-15
|      BYTE enb;  - control enable flags:
|                   bit 3 [0x08] = STOP LED (Grn), 0=Off, 1=On
|                   bit 2 [0x04] = LINK LED (Yel), 0=Off, 1=On
|                   bit 1 [0x02] = COMM ENB, 0=Disable, 1=Enable Comm
|                   bit 0 [0x01] = WR ENB, 0=Ignore bits 1..3, 1=Update bits 1..3
|   Ret:
|      BYTE io_stat - CPLD status
|                   Bit 7 [0x80] = 0        <spare>
|                   Bit 6 [0x40] = 0        <spare>
|                   Bit 5 [0x20] = DEV_FLT  1=Device Fault exists, 0=no device fault
|                   Bit 4 [0x10] = P_ST     1=+24V Power is present, 0=not present
|                   Bit 3 [0x08] = ILH_ST   1=High Interlock, R < 1100
|                   Bit 2 [0x04] = ILL_ST   1=Low Interlock R > 900
|                   Bit 1 [0x02] = BYP_ST   1=ES Relay is Bypassed, 0=No Bypass (normal)
|                   Bit 0 [0x01] = LOC_ST   1=Local ES Relay Closed (RUN), 0=Open (STOP)
|
|   All operations send 1 byte and receive one SPI byte.
|   To read status without changing any control bits, set bit 0 of enb byte to 0.
|--------------------------------------------------------------------------
*/
BYTE dib_cpld_io(BYTE ch, BYTE enb)
{
    BYTE spi_data;

    SFRPAGE = ACTIVE_PAGE;   // SPI page (0)
    NSSMD0 = 0;         // SPI0CN.2 (0) Select CPLD (slave device), initiate a serial access cycle.

    // Write Control Byte
    spi_data = ch << 4;
    if(enb & 0x01)
        spi_data |= enb & 0x0F;
    SPI0DAT = spi_data;
    while (SPIF==0) {}  // Wait for end of serial transfer when SPIF=1 and clear SPIF.
    SPIF = 0;           // Deactivate CPLD selection at least 2 SYSCLK cycles


    // Read Status Byte
    SPI0DAT = 0xFF;     // Write dummy byte to get RX data
    while (SPIF==0) {}  // Wait for end of serial transfer when SPIF=1 and clear SPIF.
    SPIF = 0;           // Deactivate CPLD selection at least 2 SYSCLK cycles

    NSSMD0 = 1;         // after the end of the 8th (final) SCK pulse.

    spi_data = SPI0DAT;  // Retrieve RX data

    return(spi_data);   // Return status byte
}

/*
|-------------------------------------------------------------------------
|  DIB_CALC_CRC()  -  compute running CRC
|
|  Updates global:
|     WORD dib_crc
|--------------------------------------------------------------------------
*/
void dib_calc_crc(BYTE val)
{
    BYTE i;

    dib_crc = dib_crc ^ ((WORD)val<<8);
    for(i=0; i<8; i++){
        if (dib_crc & 0x8000)
            dib_crc = (dib_crc << 1) ^ 0x1021;
        else
            dib_crc = (dib_crc << 1);
    }
}

/*
|-------------------------------------------------------------------------
|   DIB_SHW_CPSTAT() - show CPLD status
|--------------------------------------------------------------------------
*/
void dib_shw_cpstat(BYTE ch, BYTE prt_msk)
{
    BYTE cpstat;

    cpstat = dib_stat[dib_ch].cpstat;

    dib_shw_ch(ch);
    printf("cpstat:%02bXh", cpstat);
    if(prt_msk & CP_DEV_FLT){
        printf(" FLT:");
        shw_bin(cpstat & CP_DEV_FLT);
    }
    if(prt_msk & CP_P_ST){
        printf(" PWR:");
        shw_bin(cpstat & CP_P_ST);
    }
    if(prt_msk & CP_ILH_ST){
        printf(" ILH:");
        shw_bin(cpstat & CP_ILH_ST);
    }
    if(prt_msk & CP_ILL_ST){
        printf(" ILL:");
        shw_bin(cpstat & CP_ILL_ST);
    }
    if(prt_msk & CP_BYP_ST){
        printf(" BYP:");
        shw_bin(cpstat & CP_BYP_ST);
    }
    if(prt_msk & CP_LOC_ST){
        printf(" LOC:");
        shw_bin(cpstat & CP_LOC_ST);
    }
}


/*
|-------------------------------------------------------------------------
|  DIB_GET_ID()  -  Request Device ID
|
|  Response Packet:
|     0:   Start Byte = 05h
|     1:   ID_Report=DIB_ID_RSP (03h)
|     2:   Data Length = 13
|   3-4:   Device ID
|   5-6:   Device Serial Number
|     7:   SW_VER_MINOR
|     8:   SW_VER_MAJOR
|     9:   SW_VER_DAY
|    10:   SW_VER_MON
|    11:   SW_VER_YEAR
|    12:   Mode: 0=Boot, 1=App
|    13:   BootVersion_Minor
|    14:   BootVersion_Major
|    15:   Protocol_Version + (HWCFG << 4)
| 16-17:  CRC
|
|  Return:
|    deviceMode: DEV_NONE, DEV_BOOT, DEV_APP
|--------------------------------------------------------------------------
*/
BYTE dib_get_id(BYTE ch)
{
    WORD  wtemp;
    BYTE new_device;
    int stat;

    new_device = 0;
    stat = dib_do_cmd(DIB_GETID_CMD, 0, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_TYPE_1] == DIB_ID_RSP)   // correct response
      && (dib_rx_msg[RX_DLEN_2] >= 13) ) {    // must have correct length
                                            // Note: new version includes Protocol Version


        // Store Device ID Info
        wtemp = BTOW(dib_rx_msg[RX_DATA_3+1], dib_rx_msg[RX_DATA_3+0]);
        if(wtemp != dib_id[ch].device_id){
            dib_id[ch].device_id = wtemp;
            new_device = 1;
        }

        wtemp = BTOW(dib_rx_msg[RX_DATA_3+3], dib_rx_msg[RX_DATA_3+2]);
        if(wtemp != dib_id[ch].serno){
            dib_id[ch].serno = wtemp;
            new_device = 1;
        }
        if(dib_id[ch].ver_minor != dib_rx_msg[RX_DATA_3+4]){
            dib_id[ch].ver_minor = dib_rx_msg[RX_DATA_3+4];
            new_device = 1;
        }
        if(dib_id[ch].ver_major != dib_rx_msg[RX_DATA_3+5]){
            dib_id[ch].ver_major = dib_rx_msg[RX_DATA_3+5];
            new_device = 1;
        }
        if(dib_id[ch].ver_day != dib_rx_msg[RX_DATA_3+6]){
            dib_id[ch].ver_day = dib_rx_msg[RX_DATA_3+6];
            new_device = 1;
        }
        if(dib_id[ch].ver_month != dib_rx_msg[RX_DATA_3+7]){
            dib_id[ch].ver_month = dib_rx_msg[RX_DATA_3+7];
            new_device = 1;
        }
        if(dib_id[ch].ver_year != dib_rx_msg[RX_DATA_3+8]){
            dib_id[ch].ver_year = dib_rx_msg[RX_DATA_3+8];
            new_device = 1;
        }

        if(dib_id[ch].bootmode != dib_rx_msg[RX_DATA_3+9]){
            dib_id[ch].bootmode = dib_rx_msg[RX_DATA_3+9];
            new_device = 1;
        }

        if(dib_id[ch].boot_ver_minor != dib_rx_msg[RX_DATA_3+10]){
            dib_id[ch].boot_ver_minor = dib_rx_msg[RX_DATA_3+10];
            new_device = 1;
        }

        if(dib_id[ch].boot_ver_major != dib_rx_msg[RX_DATA_3+11]){
            dib_id[ch].boot_ver_major = dib_rx_msg[RX_DATA_3+11];
            new_device = 1;
        }

        if(dib_id[ch].ver_hwcfg != dib_rx_msg[RX_DATA_3+12]){
            dib_id[ch].ver_hwcfg = dib_rx_msg[RX_DATA_3+12];
            new_device = 1;
        }

        // Now request Device Name
        dib_get_sw_name(ch);

        // Boot mode or App mode?
        if(dib_stat[ch].device_mode == DEV_NONE)  // was previously No Device
            new_device = 1;
        if(dib_id[ch].bootmode)
            dib_set_mode(ch, DEV_BOOT);
        else
            dib_set_mode(ch, DEV_APP);
    }
    else {   // no status return
        if(dib_stat[ch].device_mode != DEV_NONE)  // was previously OK?
            new_device = 1;
        // unknown ID data
        dib_clr_id(ch);
        // unknown
        dib_set_mode(ch, DEV_NONE);
    }

    // If any ID changes show it
    if(new_device){
        dib_shw_id(ch);
    }
    return(dib_stat[ch].device_mode);  // DEV_BOOT, DEV_APP, DEV_NONE

}

/*
|-------------------------------------------------------------------------
|  DIB_CLR_ID()  -  clear Device ID values
|--------------------------------------------------------------------------
*/
void dib_clr_id(BYTE ch)
{
    if(dib_id[ch].device_id != 0){
        // ID Clear triggers immediate CAN status message
        can_dbx_flag[ch] |= DB1_RDY;
    }


    dib_id[ch].device_id = 0;
    dib_id[ch].serno = 0;
    dib_id[ch].ver_minor = 0;
    dib_id[ch].ver_major = 0;
    dib_id[ch].ver_day = 0;
    dib_id[ch].ver_month = 0;
    dib_id[ch].ver_year = 0;
    dib_id[ch].software_name[0] = '\0';
    dib_id[ch].bootmode = 0;
    dib_id[ch].boot_ver_minor = 0;
    dib_id[ch].boot_ver_major = 0;
    dib_id[ch].ver_hwcfg = 0;


}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_ID()  -   show device ID info
|--------------------------------------------------------------------------
*/
void dib_shw_id(BYTE ch)
{

    dib_shw_ch(ch);
    dib_shw_deviceid(ch);
    printf("SWName:[%s]  serno: %u",
            dib_id[ch].software_name, dib_id[ch].serno);
    dib_shw_ch(ch);
    if(dib_id[ch].bootmode)
        printf("Mode:Boot");
    else
        printf("Mode:App ");
    printf(" Ver:%bd.%02bd - %bd/%02bd/%02bd ",
            dib_id[ch].ver_major, dib_id[ch].ver_minor,
            dib_id[ch].ver_month, dib_id[ch].ver_day, dib_id[ch].ver_year);
    printf(" Bootload Ver:%bd.%02bd ", dib_id[ch].boot_ver_major, dib_id[ch].boot_ver_minor);
    printf(" PV:%bd", dib_id[ch].ver_hwcfg & 0x0F);
    printf(" HWCFG:%bd", dib_id[ch].ver_hwcfg >> 4);
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_DEVICEID()  -   show device ID value
|--------------------------------------------------------------------------
*/
void dib_shw_deviceid(BYTE ch)
{
    printf("DeviceID: %4u  ", dib_id[ch].device_id);
}


/*
|-------------------------------------------------------------------------
|  DIB_GET_SW_NAME()  -  Get Software Name
|--------------------------------------------------------------------------
*/
void dib_get_sw_name(BYTE ch)
{
    int stat;

    BYTE i;

    stat = dib_do_cmd(DIB_GETNAME_CMD, 0, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {
        if(dib_rx_msg[RX_TYPE_1] == DIB_GETNAME_RSP){
            for(i=0; i<20; i++){
                dib_id[ch].software_name[i] = dib_rx_msg[RX_DATA_3+i];
                if((dib_id[ch].software_name[i] == '\0') || (i >= dib_rx_msg[RX_DLEN_2]))
                    break;
            }
            dib_id[ch].software_name[i] = '\0';  // make sure string is terminated
            return;   // OK
        }
    }
    // Bad response - clear name
    dib_id[ch].software_name[0] = '\0';
}


/*
|-------------------------------------------------------------------------
|  DIB_GET_STAT()  -  Request Device Status Report
|
|  Store status values - print any changed value
|
|  Return Device Mode: DEV_NONE, DEV_BOOT, DEV_APP
|--------------------------------------------------------------------------
*/
BYTE dib_get_appstat(BYTE ch)  // Return Device Mode
{
    int stat;

    // in App mode used DIB app status cmd
//    stat = dib_do_cmd(DIB_DIBSTAT_CMD, 0, 20);
    stat = dib_do_cmd(DIB_DIBSTAT_CMD, 0, 3);
    if(stat == 0) {
        return(dib_rx_stat(ch));   // process RX status
    }
    else
        return(DEV_NONE);
}

/*
|-------------------------------------------------------------------------
|  DIB_GET_BOOTSTAT() - Send GETSTAT cmd
|--------------------------------------------------------------------------
*/
BYTE dib_get_bootstat(BYTE ch)  // Return Device Mode
{
    int stat;

    // in boot mode use general GETSTAT cmd
    stat = dib_do_cmd(DIB_GETSTAT_CMD, 0, 20);
    if(stat == 0) {
        return(dib_rx_stat(ch));    // process RX status
    }
    else
        return(DEV_NONE);
}

/*
|-------------------------------------------------------------------------
|  DIB_SET_UPDATE() - send UPDATE cmd
|--------------------------------------------------------------------------
*/
BYTE dib_set_update(BYTE ch, BYTE esl_cmd, BYTE dout_cmd)  // Return Device Mode
{
    int stat;

    // In APP RUN mode use app UPDATE_CMD command
    dib_tx_msg[TX_DATA_3+0] = esl_cmd | ESL_UPDATE_CMD;
    dib_tx_msg[TX_DATA_3+1] = dout_cmd | DOUT_UPDATE_CMD;

//    stat = dib_do_cmd(DIB_DIBUPDATE_CMD, 2, 20);
    stat = dib_do_cmd(DIB_DIBUPDATE_CMD, 2, 3);
    if(stat == 0) {
        return(dib_rx_stat(ch));    // process RX status
    }
    else
        return(DEV_NONE);
}


/*
|-------------------------------------------------------------------------
|  DIB_RX_STAT() - Process received Status message
|--------------------------------------------------------------------------
*/
//
BYTE dib_rx_stat(BYTE ch)
{
    WORD wtemp;
    BYTE btemp;
    BYTE new_data;

    new_data = 0;
    if(dib_rx_msg[RX_DLEN_2] >= 10 ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_BOOTST_RSP){   // DIB Boot Status
            dib_set_mode(ch, DEV_BOOT);    // we are now in BOOT mode

            // byte 0:  Flash Stat
            if(dib_bootstat[ch].flash_stat != dib_rx_msg[RX_DATA_3+0]){
                dib_bootstat[ch].flash_stat = dib_rx_msg[RX_DATA_3+0];
                dib_shw_flash_stat(ch);
            }
            // byte 1: DIPSW
            if(dib_stat[ch].dipsw != (dib_rx_msg[RX_DATA_3+1] & 0x0F)){
                dib_stat[ch].dipsw = dib_rx_msg[RX_DATA_3+1] & 0x0F;
                dib_shw_ch(ch);
                dib_shw_dipsw(ch);
            }



            // bytes 2/3:  timer
            dib_bootstat[ch].boot_timer = BTOW(dib_rx_msg[RX_DATA_3+3], dib_rx_msg[RX_DATA_3+2]);

            // bytes 4/5:  App End
            // byte 6: App Size
            wtemp = BTOW(dib_rx_msg[RX_DATA_3+5], dib_rx_msg[RX_DATA_3+4]);
            if((wtemp != dib_bootstat[ch].app_end)
              || (dib_bootstat[ch].app_size != dib_rx_msg[RX_DATA_3+6])){
                dib_bootstat[ch].app_end = wtemp;
                dib_shw_ch(ch);
                dib_shw_app_end(ch);

                dib_bootstat[ch].app_size = dib_rx_msg[RX_DATA_3+6];
                dib_shw_app_siz(ch);
            }
            // bytes 7/9: [RX_DATA_3+7]..[RX_DATA_3+9] = reserved

            return(DEV_BOOT);  // Boot Mode response

        }
        else if( dib_rx_msg[RX_TYPE_1] == DIB_DIBSTAT_RSP) {  // DIB APP Status
            dib_set_mode(ch, DEV_APP);    // we are now in APP mode


            // Byte 0/1: Device ID
            wtemp = BTOW(dib_rx_msg[RX_DATA_3+1], dib_rx_msg[RX_DATA_3+0]);
            if(wtemp != dib_id[ch].device_id){
                dib_id[ch].device_id = wtemp;
                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
                    dib_shw_ch(ch);
                    dib_shw_deviceid(ch);
                }
                new_data = 1;
            }

            // Byte 2: E-Stop/Lock Status
            if(dib_stat[ch].esl_stat != dib_rx_msg[RX_DATA_3+2]){
                new_data = 1;
                btemp = dib_stat[ch].esl_stat ^ dib_rx_msg[RX_DATA_3+2];   // what changed
                dib_stat[ch].esl_stat = dib_rx_msg[RX_DATA_3+2];
                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {

                    // dib_shw_ch(ch);
                    // printf("esl:%02bX new:%02bX", dib_stat[ch].esl_stat, btemp);

                    if(btemp & SYS_ES) {
                        dib_shw_ch(ch);
                        dib_shw_sys_es(ch);
                    }
                    if(btemp & LOC_ES) {
                        dib_shw_ch(ch);
                        dib_shw_loc_es(ch);
                    }
                    if(btemp & DEV_ES) {
                        dib_shw_ch(ch);
                        dib_shw_dev_es(ch);
                    }
                    if(btemp & LOOP_ES) {
                        dib_shw_ch(ch);
                        dib_shw_loop_es(ch);
                    }
                    if(btemp & SYS_LOCK) {
                        dib_shw_ch(ch);
                        dib_shw_sys_lock(ch);
                    }
                    if(btemp & LOC_LOCK) {
                        dib_shw_ch(ch);
                        dib_shw_loc_lock(ch);
                    }
                    if(btemp & DEV_LOCK) {
                        dib_shw_ch(ch);
                        dib_shw_dev_lock(ch);
                    }
                    if(btemp & LOOP_LOCK) {
                        dib_shw_ch(ch);
                        dib_shw_loop_lock(ch);
                    }
                }  // if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {

            }

            // Byte 3: DIO Status
            if(dib_stat[ch].dio_stat != dib_rx_msg[RX_DATA_3+3]){
                new_data = 1;
                btemp = dib_stat[ch].dio_stat ^ dib_rx_msg[RX_DATA_3+3];  // what changed
                dib_stat[ch].dio_stat = dib_rx_msg[RX_DATA_3+3];

                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
                    if(btemp & DOUT_4){
                       dib_shw_ch(ch);
                       dib_shw_dout(ch, 4);
                    }
                    if(btemp & DOUT_3){
                        dib_shw_ch(ch);
                        dib_shw_dout(ch, 3);
                    }
                    if(btemp & DOUT_2){
                        dib_shw_ch(ch);
                        dib_shw_dout(ch, 2);
                    }
                    if(btemp & DOUT_1){
                        dib_shw_ch(ch);
                        dib_shw_dout(ch, 1);
                    }
                    if(btemp & DIN_4){
                        dib_shw_ch(ch);
                        dib_shw_din(ch, 4);
                    }
                    if(btemp & DIN_3){
                        dib_shw_ch(ch);
                        dib_shw_din(ch, 3);
                    }
                    if(btemp & DIN_2){
                        dib_shw_ch(ch);
                        dib_shw_din(ch, 2);
                    }
                    if(btemp & DIN_1){
                        dib_shw_ch(ch);
                        dib_shw_din(ch, 1);
                    }
                }  // if DBPRT_NEW_08
            }

            // byte 4: DIPSW+DIB State
            btemp = dib_rx_msg[RX_DATA_3+4] & 0x0F;
            if(dib_stat[ch].state != btemp){
                new_data = 1;
                dib_stat[ch].state = btemp;
                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
                    dib_shw_ch(ch);
                    dib_shw_state(ch);
                }
            }

            btemp = dib_rx_msg[RX_DATA_3+4] >> 4;
            if(dib_stat[ch].dipsw != btemp){
                new_data = 1;
                dib_stat[ch].dipsw = btemp;
                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
                    dib_shw_ch(ch);
                    dib_shw_dipsw(ch);
                }
            }

            // byte 5: comm stat
            if(dib_stat[ch].comm_stat != dib_rx_msg[RX_DATA_3+5]){
                new_data = 1;
                btemp = dib_stat[ch].comm_stat ^ dib_rx_msg[RX_DATA_3+5];
                dib_stat[ch].comm_stat = dib_rx_msg[RX_DATA_3+5];
                if((BYTE)config[CFG_DB_PRT] & DBPRT_COMM_80){
                    if(btemp & COMM_TMOUT_EVT) {
                        dib_shw_ch(ch);
                        dib_shw_tmout(ch);
                    }
                    if(btemp & COMM_RST_EVT) {
                        dib_shw_ch(ch);
                        dib_shw_rst(ch);
                    }
                    if(btemp & COMM_RSV1) {
                        dib_shw_ch(ch);
                        dib_shw_rsv1(ch);
                    }
                    if(btemp & COMM_RSV2) {
                        dib_shw_ch(ch);
                        dib_shw_rsv2(ch);
                    }
                    if(btemp & COMM_RUN) {
                        dib_shw_ch(ch);
                        dib_shw_run(ch);
                    }
                    if(btemp & COMM_CFG) {
                        dib_shw_ch(ch);
                        dib_shw_commcfg(ch);
                    }
                    if(btemp & COMM_ID) {
                        dib_shw_ch(ch);
                        dib_shw_commid(ch);
                    }
                    if(btemp & COMM_OK) {
                        dib_shw_ch(ch);
                        dib_shw_commok(ch);
                    }
                }  // if CFG_DB_PRT
            }

            // byte 6: Error code
            if(dib_stat[ch].error != dib_rx_msg[RX_DATA_3+6]){
                new_data = 1;
                dib_stat[ch].error = dib_rx_msg[RX_DATA_3+6];
                if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
                    dib_shw_ch(ch);
                    dib_shw_err(ch);
                }
            }

            // bytes 7-9: reserved
            dib_stat[ch].resv1 = dib_rx_msg[RX_DATA_3+7];
            dib_stat[ch].resv2 = dib_rx_msg[RX_DATA_3+8];
            dib_stat[ch].resv3 = dib_rx_msg[RX_DATA_3+9];


            if(new_data)
                new_dib_stat = 1;  // Signal something has changed..
            return(DEV_APP);  // App Mode Response

        }
    }

    return(DEV_NONE);  // bad response
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_STAT()  -   show device status
|-------------------------------------------------------------------------
*/
void dib_shw_stat(BYTE ch, BYTE ll)
{

    if(!shw_device_flg){  // don't show Mode & TYPE in continuous printout mode...
        dib_shw_mode(ch);
    }

    if(dib_stat[ch].device_mode == DEV_BOOT){
        dib_shw_flash_stat(ch);
        dib_shw_ch(ch);
        dib_shw_app_end(ch);
        dib_shw_app_siz(ch);
        dib_shw_dipsw(ch);
        printf(" Boot_Timer: %u", dib_bootstat[ch].boot_timer);
    }
    else if(dib_stat[ch].device_mode == DEV_APP){
        if(ll){   // long list option
            dib_shw_ch(ch);
            dib_shw_sys_es(ch);
            dib_shw_loc_es(ch);
            dib_shw_dev_es(ch);
            dib_shw_loop_es(ch);

            dib_shw_ch(ch);
            dib_shw_sys_lock(ch);
            dib_shw_loc_lock(ch);
            dib_shw_dev_lock(ch);
            dib_shw_loop_lock(ch);

            dib_shw_ch(ch);
            dib_shw_dout(ch, 1);
            dib_shw_dout(ch, 2);
            dib_shw_dout(ch, 3);
            dib_shw_dout(ch, 4);

            dib_shw_ch(ch);
            dib_shw_din(ch, 1);
            dib_shw_din(ch, 2);
            dib_shw_din(ch, 3);
            dib_shw_din(ch, 4);

            dib_shw_ch(ch);
            dib_shw_tmout(ch);
            dib_shw_rst(ch);
            dib_shw_rsv1(ch);
            dib_shw_rsv2(ch);

            dib_shw_ch(ch);
            dib_shw_run(ch);
            dib_shw_commcfg(ch);
            dib_shw_commid(ch);
            dib_shw_commok(ch);
        }
        else {
            dib_shw_ch(ch);
            printf("ESL:%02bXh  DIO:%02bXh  COM:%02bXh", dib_stat[ch].esl_stat, dib_stat[ch].dio_stat, dib_stat[ch].comm_stat);
        }
        dib_shw_ch(ch);
        dib_shw_state(ch);
        dib_shw_err(ch);

        dib_shw_ch(ch);
        dib_shw_dipsw(ch);
        dib_shw_eslcmd(ch);
        dib_shw_rdy(ch);

        if(ll){   // long list option
            dib_shw_ch(ch);
            // Note: On AMM RSV1 is +24VMon and RSV2 is AMMVMON
            printf("RSV1:%bu RSV2:%bu RSV3:%bu", dib_stat[ch].resv1, dib_stat[ch].resv2, dib_stat[ch].resv3);
        }
    }

    // modeless values
    dib_shw_ch(ch);
    dib_shw_st(ch);
    dib_shw_flt(ch);
//    printf("\n");
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_FLASH_STAT() -  show flash status
|--------------------------------------------------------------------------
*/
void dib_shw_flash_stat(BYTE ch)
{
    dib_shw_ch(ch);

    printf("Boot CRC: ");
    shw_ok(dib_bootstat[ch].flash_stat & BOOT_CRC_OK);
    printf("App CRC: ");
    shw_ok(dib_bootstat[ch].flash_stat & APP_CRC_OK);
    if(dib_bootstat[ch].flash_stat & APP_FOUND)
        printf("  APP Found  ");
    else
        printf("  APP Not Found  ");
    dib_shw_lock(ch);

}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_DIPSW() - show device DIPSW
|--------------------------------------------------------------------------
*/
void dib_shw_dipsw(BYTE ch)
{
    printf("DPSW:%bXh  ", dib_stat[ch].dipsw);
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOCK() - show Flash Lock state
|--------------------------------------------------------------------------
*/
void dib_shw_lock(BYTE ch)
{
    printf("  Flash: ");
    if(dib_bootstat[ch].flash_stat & FLASH_UNLOCK)
        printf(" Unlocked  ");
    else
        printf(" Locked  ");
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_APP_END() - show App End value
|--------------------------------------------------------------------------
*/
void dib_shw_app_end(BYTE ch)
{
    printf("AppEnd:%04Xh  ", dib_bootstat[ch].app_end);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_APP_SIZ() - show App SIZ value
|--------------------------------------------------------------------------
*/
void dib_shw_app_siz(BYTE ch)
{
    printf("AppSiz: %bu  ", dib_bootstat[ch].app_size);
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_SYS_ES() - show System ES
|--------------------------------------------------------------------------
*/
void dib_shw_sys_es(BYTE ch)
{
    printf("SYS_ES:   ");
    shw_onoff(dib_stat[ch].esl_stat & SYS_ES);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOC_ES() - show Local ES
|--------------------------------------------------------------------------
*/
void dib_shw_loc_es(BYTE ch)
{
    printf("LOC_ES:   ");
    shw_onoff(dib_stat[ch].esl_stat & LOC_ES);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_DEV_ES() - show Device ES
|--------------------------------------------------------------------------
*/
void dib_shw_dev_es(BYTE ch)
{
    printf("DEV_ES:   ");
    shw_onoff(dib_stat[ch].esl_stat & DEV_ES);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOOP_ES() - show Loop ES status
|--------------------------------------------------------------------------
*/
void dib_shw_loop_es(BYTE ch)
{
    printf("LOOP_ES:  ");
    shw_onoff(dib_stat[ch].esl_stat & LOOP_ES);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_SYS_LOCK() - show SYS Lock state
|--------------------------------------------------------------------------
*/
void dib_shw_sys_lock(BYTE ch)
{
    printf("SYS_LOCK: ");
    shw_onoff(dib_stat[ch].esl_stat & SYS_LOCK);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOC_LOCK() - show Local Lock state
|--------------------------------------------------------------------------
*/
void dib_shw_loc_lock(BYTE ch)
{
    printf("LOC_LOCK: ");
    shw_onoff(dib_stat[ch].esl_stat & LOC_LOCK);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_DEV_LOCK() - show Device Lock State
|--------------------------------------------------------------------------
*/
void dib_shw_dev_lock(BYTE ch)
{
    printf("DEV_LOCK: ");
    shw_onoff(dib_stat[ch].esl_stat & DEV_LOCK);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOOP_LOCK() - show Loop Lock state
|--------------------------------------------------------------------------
*/
void dib_shw_loop_lock(BYTE ch)
{
    printf("LOOP_LOCK:");
    shw_onoff(dib_stat[ch].esl_stat & LOOP_LOCK);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_DOUT() - show DOUT states
|--------------------------------------------------------------------------
*/
void dib_shw_dout(BYTE ch, BYTE io_ch)
{
    BYTE sel;

    printf("DOUT_%bd:   ", io_ch);
    if(io_ch == 1)
        sel = DOUT_1;
    else if(io_ch == 2)
        sel = DOUT_1;
    else if(io_ch == 3)
        sel = DOUT_3;
    else if(io_ch == 4)
        sel = DOUT_4;
    shw_onoff(dib_stat[ch].dio_stat & sel);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_DIN() - show DIN states
|--------------------------------------------------------------------------
*/
void dib_shw_din(BYTE ch, BYTE io_ch)
{
    BYTE sel;

    printf("DIN_%bd:    ", io_ch);
    if(io_ch == 1)
        sel = DIN_1;
    else if(io_ch == 2)
        sel = DIN_1;
    else if(io_ch == 3)
        sel = DIN_3;
    else if(io_ch == 4)
        sel = DIN_4;
    shw_onoff(dib_stat[ch].dio_stat & sel);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_TMOUT() - show Comm Timeout Event
|--------------------------------------------------------------------------
*/
// COMM Stat Reg
void dib_shw_tmout(BYTE ch)
{
    printf("COMM_TO_EV: ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_TMOUT_EVT);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RST() - show RESET EVT
|--------------------------------------------------------------------------
*/
void dib_shw_rst(BYTE ch)
{
    printf("COMM_RST_EV:");
    shw_onoff(dib_stat[ch].comm_stat & COMM_RST_EVT);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RSV1() - show RSV1 value
|--------------------------------------------------------------------------
*/
void dib_shw_rsv1(BYTE ch)
{
    printf("COMM_RSV1:  ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_RSV1);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RSV2() - show RSV2 value
|--------------------------------------------------------------------------
*/
void dib_shw_rsv2(BYTE ch)
{
    printf("COMM_RSV2:  ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_RSV2);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RUN() - show RUN value
|--------------------------------------------------------------------------
*/
void dib_shw_run(BYTE ch)
{
    printf("COMM_RUN:  ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_RUN);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_COMMCFG() - show COMM_CFG
|--------------------------------------------------------------------------
*/
void dib_shw_commcfg(BYTE ch)
{
    printf("COMM_CFG:   ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_CFG);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_COMMID() - show Comm ID value
|--------------------------------------------------------------------------
*/
void dib_shw_commid(BYTE ch)
{
    printf("COMM_ID:    ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_ID);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_COMMOK() - show COMM OK state
|--------------------------------------------------------------------------
*/
void dib_shw_commok(BYTE ch)
{
    printf("COMM_OK:    ");
    shw_onoff(dib_stat[ch].comm_stat & COMM_OK);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_STATE() - show STATE value
|--------------------------------------------------------------------------
*/
void dib_shw_state(BYTE ch)
{
    BYTE state;

    state = dib_stat[ch].state;
    if(state > NUM_DIB_ST)
        state = NUM_DIB_ST;
    printf("DibSt:%2bd-%s", state, dibst_nam[state]);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_ERR() - show ERROR value
|--------------------------------------------------------------------------
*/
void dib_shw_err(BYTE ch)
{
    BYTE err;

    err = dib_stat[ch].error;
    if(err > NUM_DIB_ERR)
        err = NUM_DIB_ERR;
    printf("Error:%2bd-%s  ", err, diberr_nam[err]);
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_RDY() - show READY value
|--------------------------------------------------------------------------
*/
void dib_shw_rdy(BYTE ch)
{
    printf("Rdy:%bu  ", dib_stat[ch].ready);
}


/*
|-------------------------------------------------------------------------
|  DIB_SHW_ESLCMD()  -   show device command status
|-------------------------------------------------------------------------
*/
void dib_shw_eslcmd(BYTE ch)
{
    printf("ESL_CMD: %02bXh  DOUT_CMD:%02bXh  ", dib_stat[ch].esl_cmd, dib_stat[ch].dout_cmd);
}


/*
|-------------------------------------------------------------------------
|  SHW_OK()  -  show OK or BAD message
|--------------------------------------------------------------------------
*/
void shw_ok(BYTE ok)
{
   if(ok)
       printf(" OK ");
   else
       printf(" _BAD_");
}


/*
|-------------------------------------------------------------------------
|  DIB_SET_MODE()  -  Set Device Mode (App, Boot, None)
|--------------------------------------------------------------------------
*/
void dib_set_mode(BYTE ch, BYTE new_mode)
{
    if(new_mode != dib_stat[ch].device_mode){
        dib_stat[ch].device_mode = new_mode;
        if(new_mode != DEV_APP)
            dib_clr_app_stat(ch);        // APP status is unknown
        if(new_mode != DEV_BOOT)
            dib_clr_boot_stat(ch);       // BOOT status is unknown

        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08)
            dib_shw_mode(ch);
    }
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_MODE()  -   show device MODE
|--------------------------------------------------------------------------
*/
void dib_shw_mode(BYTE ch)
{
    dib_shw_ch(ch);

    printf("DevMode:%bd ", dib_stat[ch].device_mode);
    if(dib_stat[ch].device_mode == DEV_APP)
        printf("App ");
    else if(dib_stat[ch].device_mode == DEV_BOOT)
        printf("Boot ");
    else
        printf("None ");
}


/*
|-------------------------------------------------------------------------
|  DIB_CLR_BOOT_STAT()  -  Clear Boot Status Values
|--------------------------------------------------------------------------
*/
void dib_clr_boot_stat(BYTE ch)
{
    dib_bootstat[ch].flash_stat = 0;   // unknown
    dib_bootstat[ch].boot_timer = 0;   // unknown
    dib_bootstat[ch].app_size = 0;     // unknown
    dib_bootstat[ch].app_end = 0;      // unknown
}

/*
|-------------------------------------------------------------------------
|  DIB_CLR_APP_STAT()  -  Clear APP Status Values
|--------------------------------------------------------------------------
*/
void dib_clr_app_stat(BYTE ch)
{
    // these values are unknown
    // (anything rcv'd from device)
    dib_stat[ch].esl_stat = 0;
    dib_stat[ch].dio_stat = 0;
    dib_stat[ch].state = 0;
    dib_stat[ch].comm_stat = 0;
    dib_stat[ch].error = 0;
    dib_stat[ch].dipsw = 0;

//    app_run_mode = 0;
    dib_set_esl_cmd(ch, ESL_ESTOP_CMD | ESL_LOCK_CMD);

    dib_stat[ch].dout_cmd = 0;  // All OFF

    dib_stat[ch].lnk_st = 0;
    dib_stat[ch].comm_cnt = 0;
    dib_stat[ch].cfg_valid = 0;
    dib_stat[ch].new_flg = 0;
    dib_stat[ch].ready = 0;

//  what about devst?

}

/*
|-------------------------------------------------------------------------
|  DIB_SET_PWR() - turn device Power ON/OFF
|--------------------------------------------------------------------------
*/
void dib_set_pwr(BYTE on)
{

    if(on != dib_pwr_enb){
        if(on){
            dib_pwr_enb = 1;
            PWR_ENB_01 = 1;
        }
        else {
            dib_pwr_enb = 0;
            PWR_ENB_01 = 0;
        }
//        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08){
            printf("\nDIB_PWR_ENB: ");
            shw_onoff(dib_pwr_enb);
//        }
    }
}



/*
|-------------------------------------------------------------------------
|  DIB_GET_CONFIG()  -  Request Device Config Data
|
|  Response Packet:
|     0:   Start Byte = 05h
|     1:   ID_Report=DIB_DIBGETCFG_RSP (45h)
|     2:   Data Length = 28
|   3-4:   Device ID
|     5:   E-Stop Capabilities
|     6:   Lock Capabilities
|     7:   Reserved
|     8:   Reserved
|     9:   Reserved
|    10:   Reserved
| 11-30:   Device Name [20 char ASCII String]
| 31-32:   CRC
|--------------------------------------------------------------------------
*/
BYTE dib_get_config(BYTE ch)
{
    BYTE new_device;
    int stat;
    BYTE i;

    new_device = 0;
    stat = dib_do_cmd(DIB_DIBGETCFG_CMD, 0, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_TYPE_1] == DIB_DIBGETCFG_RSP)   // correct response
      && (dib_rx_msg[RX_DLEN_2] >= 28) ) {    // must have correct length

        // Store Device ID Info
        dib_cfg[ch].id = BTOW(dib_rx_msg[RX_DATA_3+1], dib_rx_msg[RX_DATA_3+0]);
        dib_cfg[ch].estop_cap = dib_rx_msg[RX_DATA_3+2];
        dib_cfg[ch].lock_cap = dib_rx_msg[RX_DATA_3+3];
        dib_cfg[ch].resv_1 = dib_rx_msg[RX_DATA_3+4];
        dib_cfg[ch].resv_2 = dib_rx_msg[RX_DATA_3+5];
        dib_cfg[ch].resv_3 = dib_rx_msg[RX_DATA_3+6];
        dib_cfg[ch].resv_4 = dib_rx_msg[RX_DATA_3+7];

        for(i=0; i<20; i++){
            dib_cfg[ch].name[i] = dib_rx_msg[RX_DATA_3+8+i];
            if((dib_cfg[ch].name[i] == '\0') || (i >= dib_rx_msg[RX_DLEN_2]))
                break;
        }
        dib_cfg[ch].name[i] = '\0';  // make sure string is terminated

        return(1);   // Success
    }
    else {
        dib_clr_config(ch);  // Unknown values
        return(0);  // Fail
    }
}


/*
|-------------------------------------------------------------------------
|   DIB_SHW_CONFIG() - show device CONFIG values
|-------------------------------------------------------------------------
*/
void dib_shw_config(BYTE ch)
{
    dib_shw_ch(ch);
    printf("DEVID: %5u ESCAP:%02bXh  LKCAP:%02bXh", dib_cfg[ch].id, dib_cfg[ch].estop_cap, dib_cfg[ch].lock_cap);
    printf("  Rsv: %02bXh,%02bXh,%02bXh,%02bXh", dib_cfg[ch].resv_1, dib_cfg[ch].resv_2, dib_cfg[ch].resv_3, dib_cfg[ch].resv_4);
    dib_shw_ch(ch);
    printf("DevNam: [%s]", dib_cfg[ch].name);

    dib_shw_ch(ch);
    dib_shw_cfg_1(ch);
    dib_shw_cfg_2(ch);
}

/*
|-------------------------------------------------------------------------
|   DIB_SHW_CFG_1() - show CFG part 1
|-------------------------------------------------------------------------
*/
void dib_shw_cfg_1(BYTE ch)
{
    printf("cfgID: %5u cfgES:%02bXh cfgLK:%02bXh ",
        dib_port_cfg[ch].cfg_id, dib_port_cfg[ch].cfg_escap, dib_port_cfg[ch].cfg_lkcap);
}

/*
|-------------------------------------------------------------------------
|   DIB_SHW_CFG_2() - show CFG part 2
|-------------------------------------------------------------------------
*/
void dib_shw_cfg_2(BYTE ch)
{
    printf("cfgRSV1:%04Xh cfgRSV2:%04Xh",
        dib_port_cfg[ch].cfg_rsv1, dib_port_cfg[ch].cfg_rsv2);
}


/*
|-------------------------------------------------------------------------
|   DIB_CLR_CONFIG() - clear device config values for unknown state
|-------------------------------------------------------------------------
*/
void dib_clr_config(BYTE ch)
{
    // printf("\ndib_clr_cfg(%bu)", ch);

    dib_cfg[ch].id = 0;
    dib_cfg[ch].estop_cap = 0;
    dib_cfg[ch].lock_cap = 0;
    dib_cfg[ch].resv_1 = 0;
    dib_cfg[ch].resv_2 = 0;
    dib_cfg[ch].resv_3 = 0;
    dib_cfg[ch].resv_4 = 0;
    dib_cfg[ch].name[0] = '\0';
}


/*
|-------------------------------------------------------------------------
|  DIB_CLRDEV_CMD() - send clear device command
|
|  This routine instructs the device to clear it's status flags:
|     Comm Timeout Flag:    dib status, bit 5.7
|     Reset Occurred Flag:  dib status, bit 5.6
|     DIB Error:            dib status, byte 6
|--------------------------------------------------------------------------
*/
BYTE dib_clrdev_cmd(void)
{
    int stat;

    stat = dib_do_cmd(DIB_CLRSTAT_CMD, 0, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 0) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_CLRSTAT_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){
                return (1);  //OK
            }
        }
    }
    return(0);   // failed
}


/*
|--------------------------------------------------------------------------
|   DIB_SHW_CH() - print channel on new line
|--------------------------------------------------------------------------
*/
void dib_shw_ch(BYTE ch)
{
    printf("\nDIB[%2bd]: ", ch+1);
}


/*
|--------------------------------------------------------------------------
|   DIB_SEL_ESL_CMD() - set ESL Cmd and print changes
|
|   Set esl_cmd which will be sent to DIB, print changes.
|
|  #define  ESL_LOCK_CMD     0x01    // 1=Lock, 0=Unlock
|  #define  ESL_ESTOP_CMD    0x02    // 1=Stop, 0=Run
|  #define  ESL_RUN_CMD      0x04    // 1=RunMode (tight timeout), 0=StandbyMode (loose timeout)
|  #define  ESL_LOCK_BYPASS  0x08    // 1=Lock is bypassed, 0=Normal
|
|--------------------------------------------------------------------------
*/
void dib_set_esl_cmd(BYTE ch, BYTE esl_cmd)
{
    if(dib_stat[ch].esl_cmd != esl_cmd){
        dib_stat[ch].esl_cmd = esl_cmd;
        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08) {
            dib_shw_ch(ch);
            dib_shw_eslcmd(ch);
        }
    }
}


/*
|--------------------------------------------------------------------------
|   DIB_CLEAR_ALL() - clear all devices to NONE
|--------------------------------------------------------------------------
*/
void dib_clear_all(void)
{
    BYTE ch;

    // Clear all device status data
    for(ch=0; ch<NUM_DIB_CH; ch++){
        dib_clr_id(ch);
        dib_clr_config(ch);
        dib_clr_boot_stat(ch);
        dib_clr_app_stat(ch);
    }
}


/*
|--------------------------------------------------------------------------
|   DIB_CFG_INIT() - copy config[] items to dib_cfg struc
|--------------------------------------------------------------------------
*/
void dib_cfg_init(void)
{

    BYTE ch;
    BYTE cfg_adr;

    cfg_adr = CFG_DIB_BASE;
    for(ch=0; ch<16; ch++){
        dib_port_cfg[ch].cfg_id = config[cfg_adr+CFG_DIB_ID];
        dib_port_cfg[ch].cfg_escap = LOWBYTE(config[cfg_adr+CFG_DIB_CAP]);
        dib_port_cfg[ch].cfg_lkcap = HIGHBYTE(config[cfg_adr+CFG_DIB_CAP]);
        dib_port_cfg[ch].cfg_rsv1 = config[cfg_adr+CFG_DIB_RSV1];
        dib_port_cfg[ch].cfg_rsv2 = config[cfg_adr+CFG_DIB_RSV2];
        cfg_adr += 4;
    }

}

/*
|--------------------------------------------------------------------------
|   DIB_SET_DOUT() - set single DOUT on/off
|--------------------------------------------------------------------------
*/
void dib_set_dout(
      BYTE ch,   // 0-15
      BYTE sel,  // 0-3
      BYTE on,   // 0-1
      BYTE tim   // 0-255ms
      )
{
    BYTE cmd;
    BYTE mask;

    cmd = tim;  // dummy statement to avoid warning about unused parameter

    // dout_cmd is sent to DIB every status update
    // Here we just need to update the value which will
    // be sent in next update

    cmd = dib_stat[ch].dout_cmd;
    mask = bit_mask[sel];

    if(on)
        cmd |= mask;
    else
        cmd &= ~mask;
    dib_stat[ch].dout_cmd = cmd;

    if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08){
        dib_shw_ch(ch);
        printf("dout: %bXh", cmd);
    }

}


/*
|--------------------------------------------------------------------------
|   DIB_SET_ENABLES() - set enables for each channel
|
|   This routine is called when a command is received from the TDS
|   to set/clear the port enables.
|--------------------------------------------------------------------------
*/
void dib_set_enables(WORD enb)
{
    BYTE ch;
    BYTE old_enb;


    for(ch=0; ch<NUM_DIB_CH; ch++){
        // Store lock enables
        old_enb = dib_stat[ch].rem_lock_enable;
        if(enb & bit_mask16[ch])
            dib_stat[ch].rem_lock_enable = 1;
        else
            dib_stat[ch].rem_lock_enable = 0;

        // If changed, then queue a status message
        if(old_enb != dib_stat[ch].rem_lock_enable){
            can_dbx_flag[dib_ch] |= DB1_RDY;
        }

        // In remote mode - enable/disable locks accordingly
        if(local_mode == 0) { // Remote Mode
            if(dib_lock_enable_set(ch, dib_stat[ch].rem_lock_enable))
                // If changed, then queue a status message
                can_dbx_flag[dib_ch] |= DB1_RDY;  // immediate status update
        }

    }
}



/*
|-------------------------------------------------------------------------
|   DIB_LOCK_ENABLE_SET() - set channel Lock Enable
|
|   Set/Clear lock enable for the current mode: Remote/Local
|-------------------------------------------------------------------------
*/
BYTE dib_lock_enable_set(BYTE ch, BYTE en)
{
    if(en)
        en = 1;
    if(en != dib_stat[ch].lock_enable){
        dib_stat[ch].lock_enable = en;
        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08)
            shw_dib_lock_enable(ch);
        return(1);  // changed
    }
    else {
        return(0);  // no change
    }
}

/*
|-------------------------------------------------------------------------
|   SHW_DIB_LOCK_ENABLE() - print Lock Enable state
|-------------------------------------------------------------------------
*/
void shw_dib_lock_enable(BYTE ch)
{
    printf("\nLockEnable");
    shw_ch(ch);
    shw_onoff(dib_stat[ch].lock_enable);
}




/* end DIB.C */

