/*
|=========================================================================
|
|  SVC.C  - SERVICE mode routines
|
|
|   SVC_UPDATE() - handle Service Mode updates
|   SVC_SHW_MENU() - show Service Mode command menu
|   SVC_DO_CMD() - handle Service Mode commands
|   CHK_BOOT_MODE()  -  check if BOOT mode is active
|   CHK_APP_MODE()  -  check if APP mode is active
|   CHK_UNLOCK()  -  check if BOOT mode and Unlocked
|   AUTO_FLASH_LOAD() - automatic load of Flash Code
|   DIB_HEX_LOAD() - load one HEX record into device
|   HEXBYTE() - return next HEX BYTE value from character stream
|   HEXNIB() - return next HEX NIBBLE value from character stream
|   DIB_GOTO_BOOT()  -  goto BOOT loader mode
|   DIB_GOTO_APP()  -  goto APP loader mode
|   DIB_SET_TYPE()  -  Set Device Type (DIB, None)
|   DIB_SHW_TYPE()  -   show device TYPE
|   DIB_CFG_enter() - interactive DIB CFG parameter entry menu
|   DIB_NV_MENU()  -  Device NV utility menu
|   DIB_GET_NV()  -  get NV data
|   DIB_SET_NV()  -  set NV data
|   DIB_NV_DEFAULT()  -  load NV Defaults
|   DIB_RESET_DEVICE() -  reset device
|   DIB_SET_UNLOCK()  -  Set Flash Lock/Unlock state
|   DIB_SHW_LOCK() -  show locked status
|   DIB_ERASE_FLASH() -  erase device flash
|   DIB_WRITE_FLASH()  -  write FLASH block
|   DIB_FLASH_DUMP() - display FLASH data
|   DIB_READ_FLASH()  -  read FLASH block
|   DIB_GET_STAT() - get device status message
|   DIB_CHK_CRC()  -  Check Device CRC's
|   DIB_SET_CRC()  -  Set Flash CRC
|   DIB_SHW_CRC()  -  Show CRC values
|   DIB_SET_CONFIG()  -  Send Device Config Data
|   CHK_SVC_MODE() - verify service mode is active
|   SHW_DIB_SVC_CH() - show DIB Service channel
|   SET_SVC_MODE() - set/clear Service Mode
|
|=========================================================================
*/

#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines
#include <stdio.h>       // printf...
#include <ctype.h>       // isprint()
#include <string.h>      // strcpy..
#include "elcc.h"
#include "cfg.h"     // CFG defines
#include "dib.h"     // DIB routines
#include "can.h"     // CAN routines
#include "uart.h"    // UART routines


#define SVC_C
#include "svc.h"    // global defines
#undef  SVC_C

bit  hex_load_flg;     // 1=OK for hex load

BYTE chk_svc_mode(void);

/*
|--------------------------------------------------------------------------
|   SVC_UPDATE() - handle Service Mode updates
|
|   This routine is called every 50msec from the main loop when
|   SERVICE mode is active.
|
|   It will support communications with any single device, including
|   configuration settings, code updates etc.
|--------------------------------------------------------------------------
*/
void svc_update(void)
{
    static xdata WORD id_dly = 0;


    #define  UPDATE_PERIOD     50   // Msec
    #define  SVC_ID_DLY        (1000/UPDATE_PERIOD)   // 1000 Msec
    #define  SVC_STAT_DLY      (500/UPDATE_PERIOD)   // 500 Msec

    // Periodically send GET_ID or GET_STAT command
    id_dly++;
    if(dib_stat[dib_svc_ch].device_mode == DEV_NONE){
        if(id_dly >= SVC_ID_DLY){
            // 1x per second, Poll for ID until device is detected
            dib_get_id(dib_svc_ch);
            id_dly = 0;
        }
    }
    else {
        if (id_dly >= SVC_STAT_DLY){
            dib_get_stat(dib_svc_ch);
//            if(shw_device_flg){
//                if((BYTE)config[CFG_HOME_DEV_DATA])
//                    clear_screen();
//                  dib_shw_stat(dib_svc_ch, 0);
//            }
            id_dly = 0;
        }
    }
}


/*
|--------------------------------------------------------------------------
|   SVC_SHW_MENU() - show Service Mode command menu
|--------------------------------------------------------------------------
*/
svc_shw_menu(void)
{

    // Service Menu Uses:  F, G, H, I, J, K, L, M, N, O, P

    printf("\n *** Service Device Cmds ***");
    if(dib_stat[dib_svc_ch].device_mode == DEV_APP) {
        printf("\n F - Show Device Config           G - Enter Device Config");
        printf("\n H - Show Device Stat (long)");
    }
    printf("\n I - Get Device Status            J - Show device ID ");
    printf("\n K - Auto Device Flash LOAD       L - Device NV menu.. ");

    if(dib_stat[dib_svc_ch].device_mode == DEV_BOOT){
        printf("\n M - Device Flash menu..          N - Device CRC menu..");
    }
    printf("\n O - Select Device Channel        P - Device Reset menu.. ");
}



/*
|--------------------------------------------------------------------------
|   SVC_DO_CMD() - handle Service Mode commands
|
|   Pass command character
|   Return: 0 - command not service cmd
|           1 - service command handled
|--------------------------------------------------------------------------
*/
BYTE svc_do_cmd(char cmd)
{
    char c;
    BYTE xdata btemp;

    switch(cmd){
        case 'F':  /* Get/Show Device Config */
            if(chk_svc_mode()){
                if(chk_app_mode()){
                    dib_cfg[dib_svc_ch].id = 0;  // force printout
                    dib_get_config(dib_svc_ch);   // auto shows Config if found
                    dib_shw_config(dib_svc_ch);   // show values
                }
            }
            break;

        case 'G':  // edit device config
            if(chk_svc_mode()){
                if(chk_app_mode()){
                    dib_cfg_enter();
                }
            }
            break;

        case 'H':  // show device status
            if(chk_svc_mode()){
                if(chk_app_mode()){
                    dib_shw_stat(dib_svc_ch, 1);  // long version
                }
            }
            break;

        case 'I': /* Get Status values */
            if(chk_svc_mode()){
                dib_get_stat(dib_svc_ch);
                dib_shw_stat(dib_svc_ch, 0);
            }
            break;

        case 'J': /* Get ID */
            if(chk_svc_mode()){
                dib_stat[dib_svc_ch].device_mode = 0;  // force printout
                dib_get_id(dib_svc_ch);    // auto shows ID 
                
                if(dib_stat[dib_svc_ch].device_mode == DEV_NONE) {  // else force printout
                    dib_shw_mode(dib_svc_ch);
                    // dib_shw_id(dib_svc_ch);  // show NO_DEVICE
                }
            }
            break;

        case 'K': /* AutoFlashLoad */
            if(chk_svc_mode()){
                printf("\nOK Load Device flash? (Y/N): ");
                if(get_yes()){
                    auto_flash_load();
                }
            }
            break;

        case 'L':
            if(chk_svc_mode()){
                dib_nv_menu();     //Device NV Menu
            }
            break;

        case 'M':  // Flash Menu
            if(chk_svc_mode()){
                if(chk_boot_mode()){
                    printf("\nDevice Flash Cmd: 1=Lock/Unlock, 2=Erase, 3=Dump, 4=Load App: ");
                    c = getchar();
                    if(c == '1'){
                        // Toggle LOCK mode
                        if(dib_bootstat[dib_svc_ch].flash_stat & FLASH_UNLOCK)
                            dib_set_unlock(0);   // lock
                        else
                            dib_set_unlock(1);   // unlock
                    }
                    else if(c == '2'){
                        // Erase Device Flash
                        if(chk_unlock()){
                            printf("\nOK to erase device flash? (Y/N): ");
                            if(get_yes()){
                                printf("\nErasing APP...");
                                dib_erase_flash();
                                printf(" done.");
                            }
                        }
                    }
                    else if(c == '3'){
                        dib_flash_dump();
                    }
                    else if(c == '4'){
                        if(chk_unlock()){
                            printf("\nSend HEX File now...\n");
                            hex_load_flg = 1;
                        }
                    }
                }           
            }
            break;

        case 'N':   // CRC Menu
            if(chk_svc_mode()){
                if(chk_boot_mode()){
                    printf("\nDevice CRC Cmd: 1=Check CRC's, 2=Set APP CRC, 3=Set BOOT CRC: ");
                    c = getchar();
                    if(c == '1'){
                        dib_chk_crc();   // get and show CRC status
                    }
                    else if(c == '2'){
                        printf("\nOK to Write APP CRC (Y/N): ");
                        if(get_yes())
                            dib_set_crc(0);
                    }
                    else if(c == '3'){
                        printf("\nOK to Write BOOT CRC (Y/N): ");
                        if(get_yes())
                            dib_set_crc(1);
                    }
                }
            }
            break;

        case 'O':  // select device channel
            if(chk_svc_mode()){
                btemp = dib_svc_ch;
                if(get_ch(&btemp)){   // return 0-15
                    dib_svc_ch = btemp;
                }
            }
            break;
            
        case 'P':
            if(chk_svc_mode()){
                printf("\nDevice Reset: 1=SW Reset, 2=BootLoader, 3=Goto APP: ");
                c = getchar();
                if(c == '1'){
                    dib_reset_device();
                }
                else if (c == '2'){
                    if(chk_app_mode())   // APP Mode?
                        dib_goto_boot();   // goto BOOT mode
                }
                else if (c == '3'){
                    if(chk_boot_mode())
                        dib_goto_app();   // goto APP mode
                }
            }
            break;

        case ':':  /* load HEX record */
            if(chk_svc_mode()){
                if(hex_load_flg){
                    if(chk_unlock()){
                        dib_hex_load();
                    }
                }
                else {
                    // soak up rest of HEX record with echo, but don't respond to it.
                    while(getchar() != '\r'){};
                }
            }
            break;

#if 0
        case 'J':  // clear device status
            if(chk_svc_mode()){
                if(chk_app_mode()){
                    dib_clrdev_stat();
                }
            }
            break;
#endif


#if 0
        case 'D': /* Toggle Autoshow Device Data */
            if(chk_svc_mode()){
                shw_device_flg = !shw_device_flg;
            }
            break;
#endif


        default:  // unclaimed command
            return(0);  // no command found
    }
    return(1);
}

/*
|-------------------------------------------------------------------------
|  CHK_BOOT_MODE()  -  check if BOOT mode is active
|--------------------------------------------------------------------------
*/
BYTE chk_boot_mode(void)
{
    if(dib_stat[dib_svc_ch].device_mode == DEV_BOOT)
        return(1);
    else{
        printf("\nMust be in BOOT mode!");
        return(0);
    }
}

/*
|-------------------------------------------------------------------------
|  CHK_APP_MODE()  -  check if APP mode is active
|--------------------------------------------------------------------------
*/
BYTE chk_app_mode(void)
{
    if(dib_stat[dib_svc_ch].device_mode == DEV_APP)
        return(1);
    else{
        printf("\nMust be in APP mode!");
        return(0);
    }
}


/*
|-------------------------------------------------------------------------
|  CHK_UNLOCK()  -  check if BOOT mode and Unlocked
|--------------------------------------------------------------------------
*/
BYTE chk_unlock(void)
{
    if(!chk_boot_mode()){
        printf("\nMust be in BOOT mode!");
        return(0);
    }
    else if(!(dib_bootstat[dib_svc_ch].flash_stat & FLASH_UNLOCK)) {
        printf("\nMust be in UNLOCKED!");
        return(0);
    }
    else{
        return(1);
    }
}



/*
|-------------------------------------------------------------------------
|  AUTO_FLASH_LOAD() - automatic load of Flash Code
|-------------------------------------------------------------------------
*/
void auto_flash_load(void)
{
    char c;
    BYTE  device_flg;


    // Wait for device to attach - then go to BOOT mode
    dib_stat[dib_svc_ch].device_mode = DEV_NONE;   // unknown state
    device_flg = 0;

    while (dib_stat[dib_svc_ch].device_mode != DEV_BOOT) {

        dib_get_id(dib_svc_ch);   // returns device_mode = NONE, BOOT or APP depending on response (or lack of)

        if(dib_stat[dib_svc_ch].device_mode == DEV_APP){
            printf("\nEntering Boot Mode...");
            // Were in APP mode --> send to BOOT Mode
            dib_goto_boot();   // goto BOOT mode
        }
        else if((dib_stat[dib_svc_ch].device_mode == DEV_NONE) && (device_flg == 0)){
            // Print message - only if device wasn't found on first try...
            printf("\nWaiting for device to connect...");
            device_flg = 1;

        }

        // check for abort key
        c = if_getkey0();  /* get character w/o echo (if available) */
        if(c == ESC){
             printf("\n<Esc>\n");
             return;
        }

        delay(100);  // 100msec
    }


    // Now we are in BOOT Mode
    printf("\nUnlocking Flash...");
    dib_set_unlock(1);   // unlock

    printf("\nErasing APP...");
    dib_erase_flash();   // takes about 1/2 second

    printf("\n\nSend HEX File now...\n");
    hex_load_flg = 1;   // Enable HEX load command


    while(hex_load_flg){
        c = if_getkey0();  /* get character w/o echo (if available) */
        if(c == ':'){
            dib_hex_load();   // clears hex_load_flg on EOF record
        }
        else if(c == ESC){   // user abort?
             printf("\n<Esc>\n");
             hex_load_flg = 0;
             return;
        }
    }


    printf("\nLocking Flash...");
    dib_set_unlock(0);   // lock


    dib_chk_crc();   // get and show CRC status


    if(dib_bootstat[dib_svc_ch].flash_stat & APP_CRC_OK){
        dib_goto_app();   // goto APP mode
    }

}


/*
|-------------------------------------------------------------------------
|   DIB_HEX_LOAD() - load one HEX record into device
|
|  This routines handles the downloading of HEX data records
|  from the debug serial port into the handpiece.
|
|  It is assumed that the starting record character
|  ':' has already be decoded, so the next character
|  in the stream should be the first byte of the
|  record length.
|
|-------------------------------------------------------------------------
*/
void dib_hex_load(void)
{

    BYTE len;                              // holds the HEX record length field
    BYTE record_type;                      // holds the HEX record type field
    WORD offset;                           // holds the HEX record offset field
                                           // this is the starting address of
                                           // the code image contained in the
                                           // record
    BYTE checksum;                         // accumulates the HEX record checksum
    BYTE i;                                // temporary value
    BYTE xdata buf[32];


//    RX_LED = 0;     /* Debug */

    // get the record length (# of data bytes)
    len = hexbyte();
    if(len > 32){
        printf("*** Record Too Long: %bu \n", len);
        goto hex_done;
    }

    checksum = len;               // start checksum

    // get the starting address (offset field in HEX record)
    offset = hexbyte();   //High Addr BYTE
    checksum += offset;
    offset <<= 8;

    i = hexbyte();      //Low ADDR byte
    checksum += i;
    offset |= i;

    // get the record type
    record_type = hexbyte();
    checksum += record_type;
    if(record_type == 0x01){   /* End of File record */
        printf("\nDone\n");
        hex_load_flg = 0;
        goto hex_done;
    }

    else if(record_type != 0){
        printf("*** Bad Record Type: %02bXh\n", record_type);
        goto hex_done;
    }

    else if(offset < app_begin){// 0x1000 for DIB
        printf("*** Addr Range low error: %04Xh\n", offset);
        goto hex_done;
    }

    else if(offset + len > (app_end+1)){   // 0xF7FF for DIB
        printf("*** Addr Range high error: %04Xh\n", offset+len);
        goto hex_done;
    }


    // write the record into FLASH
    for(i=0; i<len; i++){
        // store each HEX value in buffer
        buf[i] = hexbyte();
        checksum += buf[i];
    }

    // verify the checksum (the flash_checksum should equal zero)
    checksum += hexbyte();               // get the HEX record checksum field
    if(checksum != 0){
       printf("*** Bad Cksum @%04Xh\n", offset);
    }

    else{  /* show ADDR */
       printf("\r%04Xh", offset);
       // Send to Handpiece
       dib_write_flash(offset, len, buf);
    }

hex_done:
    /* wait for end of line */
    while(_getkey() != '\r'){};

//    RX_LED = 1;     /* Debug */


}

/*
|-------------------------------------------------------------------
|   HEXBYTE() - return next HEX BYTE value from character stream
|-------------------------------------------------------------------
*/
BYTE hexbyte(void)
{
    BYTE val;

    val = (hexnib() << 4) + hexnib();
    return(val);
}

/*
|-------------------------------------------------------------------
|   HEXNIB() - return next HEX NIBBLE value from character stream
|-------------------------------------------------------------------
*/
BYTE hexnib(void)
{
    BYTE val;

//    DBG_LED = 0;     /* Debug */

    val = _getkey();
    val = val - '0';
    if(val > 9)
       val -= 7;

//    DBG_LED = 1;     /* Debug */

    return(val);
}

/*
|-------------------------------------------------------------------------
|  DIB_GOTO_BOOT()  -  goto BOOT loader mode
|--------------------------------------------------------------------------
*/
void dib_goto_boot(void)
{
    int stat;

    if(!chk_app_mode())   // // we must be in APP mode
        return;

    dib_stat[dib_svc_ch].device_mode = DEV_NONE;   // mode is uncertain

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    dib_do_cmd(DIB_RUNBOOT_CMD, 2, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_RUNBOOT_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){
                printf("\nOK");
                //dib_set_type(DEV_NONE);
                dib_set_mode(dib_svc_ch, DEV_NONE);  // force GET_ID
                // Note: Main loop will poll for GET_ID
            }
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
        }
    }
    // Note: After sending GoToBoot command, DIB will immediately respond with OK,
    //       but then will take awhile (up to 50msec) to reset into boot mode
    //       before it will respond to serial commands again.

}

/*
|-------------------------------------------------------------------------
|  DIB_GOTO_APP()  -  goto APP loader mode
|--------------------------------------------------------------------------
*/
void dib_goto_app(void)
{
    int stat;

    if(!chk_boot_mode())   // must be in BOOT mode
        return;
    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    stat = dib_do_cmd(DIB_RUNAPP_CMD, 2, 100);   // nominal time = 25msec (verifies CRC)
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_RUNAPP_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){
                printf("\nOK");
                // dib_set_type(DEV_NONE);
                dib_set_mode(dib_svc_ch, DEV_NONE);  // force GET_ID
            }
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
        }
    }

}



/*
|-------------------------------------------------------------------------
|  DIB_SET_TYPE()  -  Set Device Type (DIB, None)
|--------------------------------------------------------------------------
*/
#if 0
void dib_set_type(BYTE new_type)
{
    if(new_type != device_type){
        device_type = new_type;
        // Only type currently supported - add others if needed
        app_begin = APP_DIB_BASE;      // 0x1000
        app_end = APP_DIB_END;         // 0xF7FF

        dib_shw_type();
    }
}
#endif


/*
|-------------------------------------------------------------------------
|  DIB_SHW_TYPE()  -   show device TYPE
|--------------------------------------------------------------------------
*/
#if 0
void dib_shw_type(void)
{
    printf("\nDevType:%bd ", device_type);
    if(device_type == DEV_DIB)
        printf("DIB ");
    else
        printf("None ");
}
#endif


/*
|-------------------------------------------------------------------------
|  DIB_CFG_enter() - interactive DIB CFG parameter entry menu
|
|  This routine allows the values defined by the GET/SET CFG cmd to
|  be viewed and edited.
|--------------------------------------------------------------------------
*/
void dib_cfg_enter(void)
{
    int itemp;
    int stat;


    BYTE i;
    BYTE n;
    BYTE fmt;
    void *addr;
    int  min;
    int  max;
    BYTE  update;


    // Get Values from DIB
    if(dib_get_config(dib_svc_ch)==0) {
        printf("\nGet DIB CFG Error");
        return;
    }

    // copy config data to scratch struc. for editing
    svc_cfg = dib_cfg[dib_svc_ch];

    update = 0;
    printf("\n*** Enter Device Configuration ***\n");
    i = 0;
    while(i < NUM_DIB_CFG){
        addr = dib_cfg_menu[i].ram_addr;
        fmt = dib_cfg_menu[i].disp_format;
        min = dib_cfg_menu[i].min_data;
        max = dib_cfg_menu[i].max_data;


        shw_dib_svc_ch();   // "DIB[]"
        printf(" %s", dib_cfg_menu[i].desc);

        if(fmt == FMT_UD6) {  /* unsigned decimal */
            itemp = *(int *)addr;
            printf(" [  %6u]: ", itemp);
        }
        else if(fmt == FMT_SD6) {  /* signed decimal */
            itemp = *(int *)addr;
            printf(" [  % 6d]: ", itemp);
        }
        else if(fmt == FMT_H2) {   /* HEX BYTE */
            itemp = *(BYTE *)addr;
            printf(" [     %02bXh]: ", LOWBYTE(itemp));
        }
        else if(fmt == FMT_H4) {   /* HEX WORD */
            itemp = *(WORD *)addr;
            printf(" [   %04Xh]: ", itemp);
        }
        else if(fmt == FMT_S20) {  /* 20 char string */
            // read string into buffer, total 20 characters
            strcpy (sbuf, (char *) addr);
            sbuf[20] = '\0';  // ensure null termination (normally it's in last character)
            printf(" [%-20.20s]: ", sbuf);
        }


        gets(sbuf, SBUFLEN);
        if(sbuf[0] == ESC){  /* abort entry */
            break;
        }
        else if(sbuf[0] == '\b'){   /* backup one parameter */
            if(i > 0)
                i--;
            printf("\n");
        }
        else{
            if(fmt == FMT_S20) {  /* 20 char string */
                n = strlen(sbuf);
                if(n > 0){  // anything entered?
                    strcpy ((char *) addr, sbuf);
                    update = 1;   // update on exit
                    stat = 1;
                }
                else {
                    stat = 0;  // no update
                }
            }
            else {  // integer
                /* allow entry in any format */
                stat = sscanf(sbuf, "%i", &itemp);
                if(stat == 1){  // something entered..
                    if(fmt == FMT_SD6) {  /* unsigned decimal */
                        if(itemp > max)
                            itemp = max;
                        else if(itemp < min)
                            itemp = min;
                        *(int *)addr = itemp;
                    }
                    else {  // Unsigned
                        if((WORD)itemp > (WORD)max)
                           itemp = max;
                        else if((WORD)itemp < (WORD)min)
                           itemp = min;
                        if((fmt == FMT_UD6)   /* unsigned decimal */
                             || (fmt == FMT_H4)) {   /* HEX WORD */
                            *(WORD *)addr = itemp;
                        }
                        else if(fmt == FMT_H2) {   /* HEX BYTE */
                            *(BYTE *)addr = itemp;
                        }
                    }
                    update = 1;  // update on exit

                }
            }

            // Update Value if needed
            if(stat == 1){   // value was entered

#if 0
                switch(dib_cfg_menu[i].action){
                    case 0:   /* no action */
                    default:
                        break;
                }
#endif
            }  /* end if stat==1 */
            else{  /* nothing entered - advance to next item */
                i++;
            }
        }
    }  // end while()

    if(update){
        // copy updated values back to global struc.
        dib_cfg[dib_svc_ch] = svc_cfg;

        // write values to device
        if(dib_set_config(dib_svc_ch) == 0)
            printf("\nError Updating DIB Config Values.");
    }

    printf("\n");
}

#if 0
/*
|-------------------------------------------------------------------------
|  DIB_CLRDEV_STAT() - clear device status
|
|  This routine instructs the device to clear it's status flags:
|     Comm Timeout Flag:    dib status, bit 5.7
|     Reset Occurred Flag:  dib status, bit 5.6
|     DIB Error:            dib status, byte 6
|--------------------------------------------------------------------------
*/
BYTE dib_clrdev_stat(void)
{
    int stat;

    stat = dib_do_cmd(DIB_CLRSTAT_CMD, 0, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 0) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_CLRSTAT_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){
                printf("\nOK");
                return (1);  //OK
            }
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
        }
    }
    return(0);   // failed
}
#endif

/*
|-------------------------------------------------------------------------
|  DIB_NV_MENU()  -  Device NV utility menu
|-------------------------------------------------------------------------
*/
void dib_nv_menu(void)
{
    char c;
    BYTE addr;
    int itemp;
    int def;
    int stat;
    #define  NV_SIZE   128

#if 0
    if(device_mode != DEV_BOOT){
        printf("\nDev NV Menu> 1=Edit, 2=Load Defaults, 3=Show Non-Defaults: ");
        c = getchar();
    }
    else {  // BOOT MODE - no default load
        c = '1';  // ONLY EDIT
    }
#else  // allow all cmds..
    printf("\nDIB[%2bu] NV Menu> 1=Edit, 2=Load Defaults, 3=Show Non-Defaults: ", dib_svc_ch+1);
    c = getchar();
#endif
    if(c == '1'){  /* interactive Edit */
        addr = 0;
        while(1){
            printf("\nEnter DIB[%2bu] NV addr [0..%bu]: ", dib_svc_ch+1, (BYTE)(NV_SIZE-1));
            itemp = addr;
            if(get_int(&itemp)==0)
               break;   // abort on ESC
            addr = itemp;
            if(addr > NV_SIZE)
                addr = NV_SIZE-1;
            while(1){
                // Read 1 word from device
                if(dib_get_nv(addr, 0, 1, &itemp)==0)
                    printf("\nNV Read Error");
                shw_dib_svc_ch();   // "DIB[nn]"
                printf(" NV addr:%3bd data:% 6d [%04Xh] ",
                    addr, itemp, itemp);

                gets(sbuf, SBUFLEN);
                c = sbuf[0];
                if(c == ESC){  /* abort entry */
                    break;
                }
                else if(c == '\b'){
                   if(addr != 0)
                       addr--;
                   else
                       addr = NV_SIZE-1;
                   printf("\n");
                }
                else if(c == 0){   /* '\n' */
                   addr++;
                   if(addr > NV_SIZE-1)
                       addr = 0;
                }
                else{
                    /* allow entry in any format */
                    stat = sscanf(sbuf, "%i", &itemp);
                    if(stat == 1){
                        // write 1 word to device
                        if(dib_set_nv(addr, 1, &itemp)==0)
                            printf("\nNV Write Error");
                    }
                }
            }
        }
    }
    else if(c == '2'){
        printf("\nOK to load entire DIB[%2bu] NV with defaults? (Y/N): ", dib_svc_ch+1);
        c = getchar();
        if(c == 'Y' || c == 'y'){
            printf("\nLoading CONFIG defaults...");
            if(dib_nv_default() == 1)
                printf("OK\n");
            else
                printf("Error Loading Defaults\n");
        }
    }
    else if(c == '3'){
        printf("\nValues which differ from default...");
        c = 0;
        for(addr=0; addr<NV_SIZE; addr++){
            // Read 1 word from device
            if(dib_get_nv(addr, 0, 1, &itemp)==0){
                printf("\nNV Read Error");
                break;
            }
            // Read Default value from device
            if(dib_get_nv(addr, 1, 1, &def)==0){
                printf("\nNV Read Error");
                break;
            }
            if(itemp != def){
                printf("\nDIB[%2bu] ", dib_svc_ch+1);
                printf("Loc:%3bd Value:% 6d [%04Xh]  Default:% 6d [%04Xh]",
                    addr, itemp, itemp, def, def);
                c++;
            }
        }
        printf("\n %bd values differ.", c);
    }
    printf("\n");
}


/*
|-------------------------------------------------------------------------
|  DIB_GET_NV()  -  get NV data
|--------------------------------------------------------------------------
*/
BYTE dib_get_nv(BYTE addr, BYTE sel, BYTE num, int nv_data[])
{
    int stat;
    BYTE i, j, k;

    dib_tx_msg[TX_DATA_3+0] = addr;
    dib_tx_msg[TX_DATA_3+1] = sel;  // 0=read NV array, 1=read default
    dib_tx_msg[TX_DATA_3+2] = num;
    stat = dib_do_cmd(DIB_NVRD_CMD, 3, 20);
    if( (stat == 0)   // response received
        && (dib_rx_msg[RX_TYPE_1] == DIB_NVRD_RSP) ){

        j = (dib_rx_msg[RX_DLEN_2]-2)/2;  // number of NV words returned

        k = RX_DATA_3+2;  // index of first NV data byte
        for(i=0; i<num; i++){
            if(i >= j)
                break;
            nv_data[i] = BTOW(dib_rx_msg[k+1], dib_rx_msg[k]);
            k += 2;
        }
        return(i); // # of words returned
    }
    return(0);  // fail
}


/*
|-------------------------------------------------------------------------
|  DIB_SET_NV()  -  set NV data
|--------------------------------------------------------------------------
*/
BYTE dib_set_nv(BYTE addr, BYTE num, int nv_data[])
{
    int stat;
    BYTE i, j;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;
    dib_tx_msg[TX_DATA_3+2] = addr;
    if(num > (DIB_TX_SIZ-8)/2)
        num = (DIB_TX_SIZ-8)/2;  // limit to max packet size

    j = TX_DATA_3+3;   // first NV data byte
    for(i=0; i<num; i++){
        dib_tx_msg[j++] = LOWBYTE(nv_data[i]);
        dib_tx_msg[j++] = HIGHBYTE(nv_data[i]);
    }

    stat = dib_do_cmd(DIB_NVWR_CMD, (num*2)+3, 500);   // typ 35msec response time
    if( (stat == 0)   // response received
        && (dib_rx_msg[RX_TYPE_1] == DIB_NVWR_RSP)
        && (dib_rx_msg[RX_DATA_3+0] == 0) ){
        return(1); // success
    }
    return(0);  // fail
}

#if 0
BYTE dib_set_nv_byte(BYTE addr, BYTE* nv_data, BYTE numBytes)
{
    int stat;
    BYTE i, j;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;
    dib_tx_msg[TX_DATA_3+2] = addr;
    if(numBytes > (DIB_TX_SIZ-8))
        numBytes = (DIB_TX_SIZ-8);  // limit to max packet size

    j = TX_DATA_3+3;   // first NV data byte
    for(i=0; i<numBytes; i++){
        dib_tx_msg[j++] = nv_data[i];
    }

    stat = dib_do_cmd(DIB_NVWR_CMD, numBytes+3, 500);   // typ 35msec response time
    if( (stat == 0)   // response received
        && (dib_rx_msg[RX_TYPE_1] == DIB_NVWR_RSP)
        && (dib_rx_msg[RX_DATA_3+0] == 0) ){
        return(1); // success
    }
    return(0);  // fail
}
#endif


/*
|-------------------------------------------------------------------------
|  DIB_NV_DEFAULT()  -  load NV Defaults
|--------------------------------------------------------------------------
*/
BYTE dib_nv_default(void)
{
    int stat;


    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    stat = dib_do_cmd(DIB_NVDEF_CMD, 2, 500);   // nominal time = 40msec
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1)
         && (dib_rx_msg[RX_TYPE_1] == DIB_NVDEF_RSP)
            && (dib_rx_msg[RX_DATA_3+0] == 0) ){  // success
        return(1);  // OK
    }
    return(0);   // fail
}

/*
|-------------------------------------------------------------------------
|  DIB_RESET_DEVICE() -  reset device
|--------------------------------------------------------------------------
*/
void dib_reset_device(void)
{
    int stat;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    stat = dib_do_cmd(DIB_RESET_CMD, 2, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_RESET_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){
                printf("\nOK");
                // dib_set_type(DEV_NONE);
                
                dib_set_mode(dib_svc_ch, DEV_NONE);  // force GET_ID
            }
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
        }
    }

}

/*
|-------------------------------------------------------------------------
|  DIB_SET_UNLOCK()  -  Set Flash Lock/Unlock state
|--------------------------------------------------------------------------
*/
void dib_set_unlock(BYTE unlock)   // 1=unlock
{
    int stat;


    if(!chk_boot_mode())   // must be in BOOT mode
        return;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    if(unlock)
        dib_tx_msg[TX_DATA_3+2] = 1;   // unlock
    else
        dib_tx_msg[TX_DATA_3+2] = 0;   // Lock
    stat = dib_do_cmd(DIB_UNLOCK_CMD, 3, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_UNLOCK_RSP){   // Handpiece Boot Status
            if(dib_rx_msg[RX_DATA_3+0] == 0) { // Locked
                dib_bootstat[dib_svc_ch].flash_stat &= ~FLASH_UNLOCK;
                app_begin = 0; 
                app_end = 0;   
            }
            else if(dib_rx_msg[RX_DATA_3+0] == 1) {  // UnLocked
                dib_bootstat[dib_svc_ch].flash_stat |= FLASH_UNLOCK;
                app_begin = APP_DIB_BASE;      // 0x1000
                app_end = APP_DIB_END;         // 0xF7FF
            }
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
            dib_shw_lock(dib_svc_ch);
        }
    }

    // else ingore bad response?
}

#if 0
/*
|-------------------------------------------------------------------------
|  DIB_SHW_LOCK() -  show locked status
|--------------------------------------------------------------------------
*/
void dib_shw_lock(void)
{
    printf("\nFlash: ");
    if(dib_bootstat[dib_svc_ch].flash_stat & FLASH_UNLOCK)
        printf(" Unlocked  ");
    else
        printf(" Locked  ");
}
#endif

/*
|-------------------------------------------------------------------------
|  DIB_ERASE_FLASH() -  erase device flash
|--------------------------------------------------------------------------
*/
void dib_erase_flash(void)
{
    int stat;

    if(!chk_boot_mode())   // must be in BOOT mode
        return;
    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    stat = dib_do_cmd(DIB_FERASE_CMD, 2, 5000);   // nominal time is 2.3 sec
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {    // must have correct length
        if(dib_rx_msg[RX_TYPE_1] == DIB_FERASE_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0)
                printf("\nOK");
            else
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
        }
    }
    else
        printf("\nError - timeout");


}

/*
|-------------------------------------------------------------------------
|  DIB_WRITE_FLASH()  -  write FLASH block
|--------------------------------------------------------------------------
*/
void dib_write_flash(WORD addr, BYTE num, BYTE buf[])
{
    int stat;
    BYTE i, j;

    if(!chk_boot_mode())   // must be in BOOT mode
        return;


    dib_tx_msg[TX_DATA_3+0] = LOWBYTE(addr);
    dib_tx_msg[TX_DATA_3+1] = HIGHBYTE(addr);
    if(num > DIB_TX_SIZ-7)
        num = DIB_TX_SIZ-7;
    j = TX_DATA_3+2;   // first data byte
    for(i=0; i<num; i++){
        dib_tx_msg[j++] = buf[i];
    }
    stat = dib_do_cmd(DIB_FWR_CMD, num+2, 20);

    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 1) ) {
        if(dib_rx_msg[RX_TYPE_1] == DIB_FWR_RSP){
            if(dib_rx_msg[RX_DATA_3+0] != 0){  // error
                printf(" -Error: %bd\n", dib_rx_msg[RX_DATA_3+0]);
            }
        }
    }
    // else ingore bad response?
}


#if 1
/*
|-------------------------------------------------------------------
|   DIB_FLASH_DUMP() - display FLASH data
|-------------------------------------------------------------------
*/
void dib_flash_dump(void)
{
    static WORD xdata addr = APP_DIB_BASE;
    int xdata num;
    BYTE xdata buf[16];
    BYTE i, size;

    num = 16;
    // Enter Starting Addr and Number of Bytes (note: preserved each call)
    printf("\nEnter Flash Addr [%04Xh]: ", addr);
    if(get_hex_word(&addr) == 0)
        goto fd_done;   // ESC

    printf("Enter Num Bytes [%d]: ", num);
    if(get_int(&num) == 0)
        goto fd_done;   // ESC

//    printf("\nAddr: %04Xh  Num:%d", addr, num);

    while(num){
        if(num > 16)
           size = 16;
        else
           size = num;
        dib_read_flash(addr, size, buf);
        printf("\nFLASH[%04Xh]: ", addr);
        for(i=0; i<size; i++)
            printf("%02bX ", buf[i]);
        addr += size;
        num -= size;

        // abort if needed
        if(if_getchar0() == ESC)
            break;
    }
fd_done:
    printf("\n");
}
#endif

/*
|-------------------------------------------------------------------------
|  DIB_READ_FLASH()  -  read FLASH block
|--------------------------------------------------------------------------
*/
void dib_read_flash(WORD addr, BYTE num, BYTE buf[])
{
    int stat;
    BYTE i, j;

    if(!chk_boot_mode())   // must be in BOOT mode
        return;

    dib_tx_msg[TX_DATA_3+0] = LOWBYTE(addr);
    dib_tx_msg[TX_DATA_3+1] = HIGHBYTE(addr);
    if(num > DIB_RX_SIZ-5)
        num = DIB_RX_SIZ-5;
    dib_tx_msg[TX_DATA_3+2] = num;
    stat = dib_do_cmd(DIB_FRD_CMD, 3, 20);
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 2) ) {
        if(dib_rx_msg[RX_TYPE_1] == DIB_FRD_RSP){
            if(dib_rx_msg[RX_DLEN_2]-2 < num)
                num = dib_rx_msg[RX_DLEN_2]-2;   // number of bytes returned
            // Note: ingore data bytes beyond the number requested
            j = RX_DATA_3+2;  // first data byte
            for(i=0; i<num; i++){
                buf[i] = dib_rx_msg[j++];
            }
        }
    }
    // else ignore bad response?

}

/*
|-------------------------------------------------------------------------
|  DIB_GET_STAT() - get device status message
|--------------------------------------------------------------------------
*/
BYTE dib_get_stat(BYTE ch)
{
#if 0
    if(dib_stat[dib_svc_ch].device_mode == DEV_BOOT)
        return(dib_get_bootstat(ch));
    else
        return(dib_get_appstat(ch));
#else
    // For service mode - OK to use General GETSTAT cmd
    return(dib_get_bootstat(ch));
#endif
}


/*
|-------------------------------------------------------------------------
|  DIB_CHK_CRC()  -  Check Device CRC's
|--------------------------------------------------------------------------
*/
void dib_chk_crc(void)
{
    int stat;

    stat = dib_do_cmd(DIB_CKCRC_CMD, 0, 1000);   // nominal time = 720 msec
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 9) ) {
        if(dib_rx_msg[RX_TYPE_1] == DIB_CKCRC_RSP){
            dib_bootstat[dib_svc_ch].flash_stat = dib_rx_msg[RX_DATA_3+0];
            dib_bootstat[dib_svc_ch].boot_crc = BTOW(dib_rx_msg[RX_DATA_3+2], dib_rx_msg[RX_DATA_3+1]);
            dib_bootstat[dib_svc_ch].expected_boot_crc = BTOW(dib_rx_msg[RX_DATA_3+4], dib_rx_msg[RX_DATA_3+3]);
            dib_bootstat[dib_svc_ch].app_crc = BTOW(dib_rx_msg[RX_DATA_3+6], dib_rx_msg[RX_DATA_3+5]);
            dib_bootstat[dib_svc_ch].expected_app_crc = BTOW(dib_rx_msg[RX_DATA_3+8], dib_rx_msg[RX_DATA_3+7]);
            dib_shw_crc();
        }
    }
}


/*
|-------------------------------------------------------------------------
|  DIB_SET_CRC()  -  Set Flash CRC
|--------------------------------------------------------------------------
*/
void dib_set_crc(BYTE sel)   // 0=App 1=Boot
{
    int stat;


    if(!chk_boot_mode())   // must be in BOOT mode
        return;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    dib_tx_msg[TX_DATA_3+2] = sel;   // 0=App, 1=Boot
    stat = dib_do_cmd(DIB_SETCRC_CMD, 3, 500);   // nominal time = 40msec
    if( (stat == 0)   // response received
      && (dib_rx_msg[RX_DLEN_2] >= 3) ) {
        if(dib_rx_msg[RX_TYPE_1] == DIB_SETCRC_RSP){
            if(dib_rx_msg[RX_DATA_3+0] == 0){  // success
                if(sel){
                    dib_bootstat[dib_svc_ch].boot_crc = BTOW(dib_rx_msg[RX_DATA_3+2], dib_rx_msg[RX_DATA_3+1]);
                    printf("\nBoot CRC Set: %04Xh", dib_bootstat[dib_svc_ch].boot_crc);
                }
                else{
                    dib_bootstat[dib_svc_ch].app_crc = BTOW(dib_rx_msg[RX_DATA_3+2], dib_rx_msg[RX_DATA_3+1]);
                    printf("\nApp CRC Set: %04Xh", dib_bootstat[dib_svc_ch].app_crc);
                }
            }
            else {
                printf("\nError: %bd", dib_rx_msg[RX_DATA_3+0]);
            }
        }
    }
    // else ingore bad response?
}

/*
|-------------------------------------------------------------------------
|  DIB_SHW_CRC()  -  Show CRC values
|--------------------------------------------------------------------------
*/
void dib_shw_crc(void)
{
    printf("\nBoot CRC: %04Xh", dib_bootstat[dib_svc_ch].boot_crc);
    shw_ok(dib_bootstat[dib_svc_ch].flash_stat & BOOT_CRC_OK);
    if(!(dib_bootstat[dib_svc_ch].flash_stat & BOOT_CRC_OK))
        printf(" Expected: %04Xh", dib_bootstat[dib_svc_ch].expected_boot_crc);
    if(dib_bootstat[dib_svc_ch].flash_stat & APP_FOUND){
        printf("\nAPP CRC:  %04Xh", dib_bootstat[dib_svc_ch].app_crc);
        shw_ok(dib_bootstat[dib_svc_ch].flash_stat & APP_CRC_OK);
        if(!(dib_bootstat[dib_svc_ch].flash_stat & APP_CRC_OK))
            printf(" Expected: %04Xh", dib_bootstat[dib_svc_ch].expected_app_crc);
    }
    else {
        printf("\nAPP not found");
    }
}


/*
|-------------------------------------------------------------------------
|  DIB_SET_CONFIG()  -  Send Device Config Data
|
|  Pass globals:
|     device_id 
|     device_cfg_estop_cap
|     device_cfg_lock_cap
|     device_cfg_resv_1
|     device_cfg_resv_2
|     device_cfg_resv_3
|     device_cfg_resv_4
|     device_cfg_name
|     
|  Command Packet:
|     0:   Start Byte = 01h
|     1:   ID_Report=DIB_DIBSETCFG_CMD (46h)
|     2:   Data Length = 30  
|   3-4:   AA55h - unlock key
|   5-6:   Device ID
|     7:   E-Stop Capabilities
|     8:   Lock Capabilities
|     9:   Reserved
|    10:   Reserved
|    11:   Reserved
|    12:   Reserved
| 13-32:   Device Name [20 char ASCII String]
| 33-34:   CRC
|--------------------------------------------------------------------------
*/
BYTE dib_set_config(BYTE ch)
{
    int stat;
    BYTE i;

    dib_tx_msg[TX_DATA_3+0] = 0x55;
    dib_tx_msg[TX_DATA_3+1] = 0xAA;  // magic key
    dib_tx_msg[TX_DATA_3+2] = LOWBYTE(dib_cfg[ch].id);
    dib_tx_msg[TX_DATA_3+3] = HIGHBYTE(dib_cfg[ch].id);
    dib_tx_msg[TX_DATA_3+4] = dib_cfg[ch].estop_cap;
    dib_tx_msg[TX_DATA_3+5] = dib_cfg[ch].lock_cap;
    dib_tx_msg[TX_DATA_3+6] = dib_cfg[ch].resv_1;
    dib_tx_msg[TX_DATA_3+7] = dib_cfg[ch].resv_2;
    dib_tx_msg[TX_DATA_3+8] = dib_cfg[ch].resv_3;
    dib_tx_msg[TX_DATA_3+9] = dib_cfg[ch].resv_4;

    for(i=0; i<20; i++){
        dib_tx_msg[TX_DATA_3+10+i] = dib_cfg[ch].name[i];
        if(dib_cfg[ch].name[i] == 0)
            break;
    }
    while(i<20){
        dib_tx_msg[TX_DATA_3+10+i] = 0;
        i++;
    }


    stat = dib_do_cmd(DIB_DIBSETCFG_CMD, 30, 100);
    if( (stat == 0)   // response received
        && (dib_rx_msg[RX_TYPE_1] == DIB_DIBSETCFG_RSP)
        && (dib_rx_msg[RX_DLEN_2] >= 1)   // how many bytes received
        && (dib_rx_msg[RX_DATA_3+0] == 0)  // 0=Success
       ){
        return(1); // success
    }
    return(0);  // fail
}

/*
|--------------------------------------------------------------------------
|   CHK_SVC_MODE() - verify service mode is active
|--------------------------------------------------------------------------
*/
BYTE chk_svc_mode(void)
{
    if(!sys_svc_mode){
        printf("\nService Mode Only");
        return(0);
    }
    else
        return(1);
}


/*
|--------------------------------------------------------------------------
|   SHW_DIB_SVC_CH() - show DIB Service channel
|--------------------------------------------------------------------------
*/
void shw_dib_svc_ch(void)
{
    printf("DIB[%2bu]", dib_svc_ch+1);
}

/*
|--------------------------------------------------------------------------
|   SET_SVC_MODE() - set/clear Service Mode
|--------------------------------------------------------------------------
*/
void set_svc_mode(BYTE mode)
{
    if(mode){  // Enter Service Mode
        if(!sys_svc_mode){
            sys_svc_mode = 1;
            sys_set_state(SYS_SVC_ST);
            // Force each DIB channel to Service Mode
            for(dib_ch=0; dib_ch<16; dib_ch++) {
                dib_cpld_io(dib_ch, CP_COM_ENB+CP_WR_ENB);   // select comm channel
                dib_set_st(dib_ch, DEV_SVC_ST);  // set mode - send STOP cmds
                dib_stat[dib_ch].loc_estop = 0;  // ESTOP Lamp OFF
                dib_stat[dib_ch].loc_lock = 0;  // LOCK lamp off
                sys_lock_ch_set(dib_ch, 1);  // force LOCK
            } 
            dib_ch = 0;
        }
    }
    else {  // exit service mode
        sys_svc_mode = 0;
        // sys_state_update() will return to SYS_INIT_ST
        // Note: this trumps even RUN mode!
        // All DIB channels will re-init
    }
}

