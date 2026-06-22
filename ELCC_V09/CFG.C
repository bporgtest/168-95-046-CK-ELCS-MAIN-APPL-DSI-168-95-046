/*    12/14/05
|=========================================================================
|
|  CFG.C    - config routines
|
|  Config Menu Routines.  These routines provide a mechanism for
|  non-volatile storage and control of configuration items.
|
|  Routines in this module:
|    CFG_ENTER()  -  interactive entry of CONFIG parameters
|    CFG_UTIL()  -  CONFIG[] utility menu
|    CFG_SAVE()  -  save CONFIG[] to FLASH memory
|    CFG_INIT()  -  initialize CONFIG[] array from FLASH
|    CFG_LOAD_DEF()  - load NV Defaults
|
|=========================================================================
*/

#include <stdio.h>
#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines
#include "uart.h"    // UART.C routines
#include "elcc.h"         // elcs.C routines
#include "dib.h"     // DIB routines

#define  CFG_C
#include "cfg.h"
#undef   CFG_C

/*
|-------------------------------------------------------------------------
|  CFG_ENTER()  -  interactive entry of CONFIG parameters
|
|  This routine prompts the user to view and optionally adjust
|  configuration parameter values.  Each parameter is displayed
|  as a text string followed by the value.   The user can
|  enter a new value or skip it and move to the next parameters.
|
|  These actions are supported:
|
|    <Enter> - advanced to next parameter.
|    <Bksp>  - backup to previous parameter.
|    <Esc>   - abort entry, exit menu
|    value<Enter> - store new value.  Value is limited to
|                   appropriate min/max range for the particular
|                   parameter.
|
|   0x(value)  - enter HEX value.
|
|
|--------------------------------------------------------------------------
*/
void cfg_enter(void)
{
    int itemp;
    int stat;


    BYTE i;
    BYTE fmt;
    BYTE addr;
    int  min;
    int  max;
    BYTE update_flag;

    update_flag = 0;
    printf("\n*** Configure System Values ***\n");
    i = 0;
    while(i < NUM_CFG_DEF){
        addr = cfg[i].cfg_addr;
        fmt = cfg[i].disp_format;
        min = cfg[i].min_data;
        max = cfg[i].max_data;

        itemp = config[addr];
        printf("%s", cfg[i].desc);
        if(fmt == 0)  /* unsigned decimal */
            printf(" [%6u]: ", itemp);
        else if(fmt == 1)  /* signed decimal */
            printf(" [% 6d]: ", itemp);
        else if(fmt == 2)   /* HEX BYTE */
            printf(" [   %02bXh]: ", LOWBYTE(itemp));
        else if(fmt == 3)   /* HEX WORD */
            printf(" [ %04Xh]: ", itemp);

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
            /* allow entry in any format */
            stat = sscanf(sbuf, "%i", &itemp);
            if(stat == 1){
                if(fmt == 1) {  /* signed */
                    if(itemp > max)
                       itemp = max;
                    else if(itemp < min)
                       itemp = min;
                }
                else{  /* unsigned */
                    if((WORD)itemp > (WORD)max)
                       itemp = max;
                    else if((WORD)itemp < (WORD)min)
                       itemp = min;
                }
                config[addr] = itemp;
                update_flag = 1;

                switch(cfg[i].action){
                    case 0:   /* no action */
                    default:
                        break;
                }
            }  /* end if stat==1 */
            else{  /* nothing entered - advance to next item */
                i++;
            }
        }
    }

    // If any value was updated, then we need to also update
    // non-volatile array in FLASH.
    //
    if(update_flag){
        cfg_save();

    }
    printf("\n");
}


/*
|-------------------------------------------------------------------------
|  CFG_DEV_ENTER()  -  interactive entry of DEV CONFIG parameters
|
|  This routine prompts the user to view and optionally adjust
|  configuration parameter values.  Each parameter is displayed
|  as a text string followed by the value.   The user can
|  enter a new value or skip it and move to the next parameters.
|
|  These actions are supported:
|
|    <Enter> - advanced to next parameter.
|    <Bksp>  - backup to previous parameter.
|    <Esc>   - abort entry, exit menu
|    value<Enter> - store new value.  Value is limited to
|                   appropriate min/max range for the particular
|                   parameter.
|
|   0x(value)  - enter HEX value.
|
|
|--------------------------------------------------------------------------
*/
void cfg_dev_enter(void)
{
    int itemp;
    int stat;


    BYTE i;
    BYTE fmt;
    BYTE addr;
    int  min;
    int  max;
    BYTE update_flag;
    BYTE ch;

    update_flag = 0;
    printf("\n*** Device Configuration Values ***");


    ch = 1;

    while(1){
        printf("\nEnter Device Channel [1..16]: ");
        gets(sbuf, SBUFLEN);
        if(sbuf[0] == ESC)
           break;
        stat = sscanf(sbuf, "%d", &itemp);
        if(stat == 1){
            ch = itemp;
        }
        if(ch < 1)
            ch = 1;
        else if(ch > 16)
            ch = 16;

        i = 0;
        while(1){
            addr = CFG_DIB_BASE + ((ch-1)*CFG_DIB_NUM) + dev_cfg[i].cfg_addr;
            fmt = dev_cfg[i].disp_format;
            min = dev_cfg[i].min_data;
            max = dev_cfg[i].max_data;

            itemp = config[addr];
            printf("Ch[%2bu] %s", ch, dev_cfg[i].desc);
            if(fmt == 0)  /* unsigned decimal */
                printf(" [%6u]: ", itemp);
            else if(fmt == 1)  /* signed decimal */
                printf(" [% 6d]: ", itemp);
            else if(fmt == 2) {   /* HEX LOW BYTE */
                itemp = LOWBYTE(itemp);
                printf(" [   %02Xh]: ", itemp);
            }
            else if(fmt == 3) {   /* HEX HIGH BYTE */
                itemp = HIGHBYTE(itemp);
                printf(" [   %02Xh]: ", itemp);
            }
            else if(fmt == 4)   /* HEX WORD */
                printf(" [ %04Xh]: ", itemp);

            gets(sbuf, SBUFLEN);
            if(sbuf[0] == ESC){  /* abort entry */
                break;
            }
            else if(sbuf[0] == '\b'){   /* backup one parameter */
                if(i > 0) {
                    i--;
                }
                else {  // backup one channel
                    if(ch > 1) {
                        ch--;
                        i = NUM_CFG_DEV_DEF-1;
                    }
                    else {
                        break;
                    }
                }

                printf("\n");
            }
            else{
                /* allow entry in any format */
                stat = sscanf(sbuf, "%i", &itemp);
                if(stat == 1){
                    if(fmt == 1) {  /* signed */
                        if(itemp > max)
                           itemp = max;
                        else if(itemp < min)
                           itemp = min;
                    }
                    else{  /* unsigned */
                        if((WORD)itemp > (WORD)max)
                           itemp = max;
                        else if((WORD)itemp < (WORD)min)
                           itemp = min;
                    }

                    if(fmt == 2)    // LOWBYTE
                        config[addr] = (config[addr] & 0xFF00) + (itemp & 0x00FF);
                    else if(fmt == 3)    // HIGHBYTE
                        config[addr] = (config[addr] & 0x00FF) + (itemp << 8);
                    else  // word value
                        config[addr] = itemp;
                    update_flag = 1;

                    switch(cfg[i].action){
                        case 0:   /* no action */
                        default:
                            break;
                    }
                }  /* end if stat==1 */
                else{  /* nothing entered - advance to next item */
                    i++;
                    if(i >= NUM_CFG_DEV_DEF){
                        i = 0;
                        // do next channel
                        ch++;
                        if(ch > 16) {
                            ch = 1;
                            break;
                        }
                    }
                }
            }
        }
    }

    // If any value was updated, then we need to also update
    // non-volatile array in FLASH.
    //
    if(update_flag){
        cfg_save();
        dib_cfg_init();   // copy values to dib_cfg struc
    }
    printf("\n");
}






/*
|-------------------------------------------------------------------------
|  CFG_UTIL()  -  CONFIG[] utility menu
|-------------------------------------------------------------------------
*/
void cfg_util(void)
{
    char c;
    BYTE addr;
    int itemp;
    int stat;
    BYTE update_flag;

    printf("\nCFG Utility Menu> 1=Edit, 2=Load Defaults, 3=Show Non-Defaults: ");
    c = getchar();
    if(c == '1'){  /* interactive Edit */
        addr = 0;
        update_flag = 0;
        while(1){
            printf("\nEnter CONFIG Addr [0..%bu]: ", (BYTE)(CONFIG_SIZE-1));
            gets(sbuf, SBUFLEN);
            if(sbuf[0] == ESC)
               break;
            stat = sscanf(sbuf, "%d", &itemp);
            if(stat == 1){
                addr = itemp;
                if(addr > CONFIG_SIZE)
                    addr = CONFIG_SIZE-1;
            }
            while(1){
                itemp = config[addr];
                printf("CONFIG addr:%3bd data:% 6d [%04X] ",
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
                       addr = CONFIG_SIZE-1;
                   printf("\n");
                }
                else if(c == 0){   /* '\n' */
                   addr++;
                   if(addr > CONFIG_SIZE-1)
                       addr = 0;
                }
                else{
                    /* allow entry in any format */
                    stat = sscanf(sbuf, "%i", &itemp);
                    if(stat == 1){
                        config[addr] = itemp;
                        update_flag = 1;
                    }
                }
            }
        }
        if(update_flag){
            cfg_save();
        }
    }
    else if(c == '2'){
        printf("\nOK to load entire CONFIG with defaults? (Y/N): ");
        c = getchar();
        if(c == 'Y' || c == 'y'){
            printf("\nLoading CONFIG defaults...");
            for(addr=0; addr<CONFIG_SIZE-1; addr++)  /* skip serno */
                config[addr] = cfg_def[addr];
            cfg_save();  /* copy to FLASH sector */
        }
    }
    else if(c == '3'){
        printf("\nValues which differ from default...");
        c = 0;
        for(addr=0; addr<CONFIG_SIZE; addr++){
            if(config[addr] != cfg_def[addr]){
                printf("\nLoc:%3bd Value:% 6d [%04X]  Default:% 6d [%04X]",
                    addr, config[addr], config[addr], cfg_def[addr], cfg_def[addr]);
                c++;
            }
        }
        printf("\n %bd values differ.", c);
    }
    printf("\n");
}


/*
|--------------------------------------------------------------------
|   CFG_SAVE()  -  save CONFIG[] to FLASH memory
|
|   This value will copy all values in the config[] array into
|   Flash memory.   The flash sector is first erased, and then
|   all values are copied.
|
|   Note: This routine requires approx 20msec to complete and
|   interrupts are disabled during operation.
|--------------------------------------------------------------------
*/
void cfg_save(void)
{
    BYTE i;     /* must be internal data (non-xdata)! */
    BYTE j;
    bit old_ea;

//    P2_4_BLIP = 1;

    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */

    /* First Erase 512byte data sector */
    old_ea = EA;    /* save interrupt enable state */
    EA = 0;   /* hold off interrupts during this wildness */
    PSBANK = 0x11;  /* Flash R/W from 0x8000-0xFFFF goto page 1 */
    FLSCL = 0x02;   /* (all) Flash timing for <=25mhz, Slow Timing */
    PSCTL = 0x03;   /* (0) PSEE=1, PSWE=1 - enable Erase */
    FLKEY = 0xA5;   /* (all) unlock key #1 */
    FLKEY = 0xF1;   /* (all) unlock key #2 */
    cfg_dat_wr[0] = 0x00;   /* dummy write to initiate sector erase */
    PSCTL = 0x01;   /* (0) disable flash erase, allow flash write */

    /* copy all values from config[] into FLASH sector */

    i = 0;  /* WORD index */
    j = 0;  /* BYTE index */
    for(i=0; i<CONFIG_SIZE; i++){
        // Caution! - here we can read normal xdata locations (i.e. config[])
        // but writes are directed to flash instead of xdata.  These
        // memories overlap in this mode.
        // Note: values must be written a BYTE at a time because of
        //       lock sequence requirements.
        if(config[i] != 0xFFFF){
            FLKEY = 0xA5;   /* (all) unlock key #1 */
            FLKEY = 0xF1;   /* (all) unlock key #2 */
            cfg_dat_wr[j++] = (BYTE)(config[i] >> 8);     /* high BYTE */

            FLKEY = 0xA5;   /* (all) unlock key #1 */
            FLKEY = 0xF1;   /* (all) unlock key #2 */
            cfg_dat_wr[j++] = (BYTE)(config[i] & 0xFF);   /* LOW byte */
        }
        else
            j+=2;
    }

    PSCTL = 0x00;    /* (0) disable flash writes */
    EA = old_ea;     /* restore original EA state */

//    P2_4_BLIP = 0;
    printf("\nconfig saved.");

}


/*
|--------------------------------------------------------------------
|  CFG_INIT()  -  initialize CONFIG[] array from FLASH
|
|  This routine will copy all values in a FLASH sector into
|  a working configuration array:  config[].
|
|--------------------------------------------------------------------
*/
void cfg_init(void)
{
    BYTE i;


    PSBANK = 0x11;  /* (all) Flash R/W from 0x8000-0xFFFF access page 1
    /* copy all values from FLASH sector into XDATA array */
    for(i=0; i<CONFIG_SIZE; i++){
        /* Note: flash array is in CODE space */
        config[i] = cfg_dat_rd[i];
    }

    /* If CFG Version is different - force autoload of all defaults */
    if(config[CFG_VERS] != cfg_def[CFG_VERS]){
        cfg_load_def();
    }
}

/*
|--------------------------------------------------------------------
|  CFG_LOAD_DEF()  - load NV Defaults
|--------------------------------------------------------------------
*/
void cfg_load_def(void)
{
    BYTE addr;

    for(addr=0; addr<CONFIG_SIZE-1; addr++)  /* all except SERNO */
           config[addr] = cfg_def[addr];
    cfg_save();  /* copy to FLASH sector */
}


/*
|--------------------------------------------------------------------
|  CFG_SET_DIB_1() - store DIB PORT CONFIG Part 1
|--------------------------------------------------------------------
*/
void cfg_set_dib_1(
    BYTE ch,     // 0-15
    WORD id,
    WORD cap
    )
{
    BYTE addr;

    addr = CFG_DIB_BASE + (ch*CFG_DIB_NUM);

    // Has anything changed?
    if((id != config[addr+CFG_DIB_ID])
     || (cap != config[addr+CFG_DIB_CAP])) {

        dib_port_cfg[ch].cfg_id = config[addr+CFG_DIB_ID] = id;
        config[addr+CFG_DIB_CAP] = cap;
        dib_port_cfg[ch].cfg_escap = LOWBYTE(cap);
        dib_port_cfg[ch].cfg_lkcap = HIGHBYTE(cap);

        dib_stat[ch].new_flg |= 0x01;  // Part 1 changed

        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08){
            dib_shw_ch(ch);
            printf("** New ** ");
            dib_shw_cfg_1(ch);
        }
    }
}


/*
|--------------------------------------------------------------------
|  CFG_SET_DIB_2() - store DIB PORT CONFIG Part 2
|
|  Note: cfg_set_dib_2() must be called after cfg_set_dib_1()
|        for proper updates..
|--------------------------------------------------------------------
*/
void cfg_set_dib_2(
    BYTE ch,    // ch 0-15
    WORD r1,
    WORD r2
    )
{
    BYTE addr;

    addr = CFG_DIB_BASE + (ch*CFG_DIB_NUM);


    // Did anything change?
    if((r1 != config[addr+CFG_DIB_RSV1])
     || (r1 != config[addr+CFG_DIB_RSV2])) {

        dib_port_cfg[ch].cfg_rsv1 = config[addr+CFG_DIB_RSV1] = r1;
        dib_port_cfg[ch].cfg_rsv2 = config[addr+CFG_DIB_RSV2] = r2;

        dib_stat[ch].new_flg |= 0x02;    // Part 2 changed

        if((BYTE)config[CFG_DB_PRT] & DBPRT_NEW_08){
            dib_shw_ch(ch);
            printf("** New ** ");
            dib_shw_cfg_2(ch);
        }
    }

    // If either Part1 or Part2 changed - cause re-init
    if(dib_stat[ch].new_flg & 0x03)
        dib_stat[ch].new_flg |= 0x04;  // causes NO_DEVICE state..

}


/* end cfg.c */
