/*
|=========================================================================
|
|  DBG.C
|
|  Debug Routines for ELCC 
|
|  Routines in this module:
|    do_debug_menu() - process debug commands
|    SHOW_DEBUG_DATA() - show misc. debug data on debug terminal
|    DO_SW_RESET()  -   execute software reset
|    DO_SW_RESET()  -   execute software reset
|    GET_INT()  -  enter integer value from keyboard
|    GET_HEX_WORD()  -  enter HEX WORD value from keyboard
|    GET_WORD()  -  enter WORD value from keyboard
|    SHW_ONOFF()  -  print ON/OFF message
|    SHW_BIN()  -  print 1/0 Binary message
|    CRLF() - print CR, LF
|    SHW_FAIL()  -  print FAIL message
|    CHK_BOOT_MODE()  -  check if BOOT mode is active
|    CHK_APP_MODE()  -  check if APP mode is active
|    GET_YES()  -  return True if 'Y' or 'y' is entered
|=========================================================================
*/

#include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include <string.h>      // strcpy
#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines

#include "uart.h"    // UART.C defines
#include "elcc.h"    // project defines
#include "dib.h"     // DIB defines
#include "cfg.h"     // CFG defines
#include "can.h"     // CAN defines
#include "svc.h"     // SVC defines

bit db_show_flag;

/*** Local Prototypes ***/
void show_debug_data(void);
void dbg_act_cmd(void);
BYTE get_vel(int *vel);
BYTE get_pos(int *pos);
BYTE chk_boot_mode(void);
BYTE chk_app_mode(void);
BYTE chk_unlock(void);

BYTE chk_run_mode(void);


/*
|---------------------------------------------------
|   DO_DEBUG_MENU()  -  handle debug menu tasks
|---------------------------------------------------
*/
void do_debug_menu(void)
{
    char c;
    static BYTE xdata db_timer = 0;
    BYTE xdata btemp;


    if(db_show_flag){
        btemp = LOWBYTE(timer);  /* global 10msec ticker.. */
        if (btemp-db_timer > 50){  /* every 50x10msec = 1/2 second */
            home_screen();
            show_debug_data();
            db_timer = btemp;
        }
    }

    c = if_getkey0();  /* get character w/o echo (if available) */
    if(c){
        {
            if(isprint(c) && (c != ':'))
            {
                putchar(c);
            }

            c = toupper(c); 
            switch(c)
            {
                case '?':
                    show_vers();
                    show_serno();
                    printf("\n *** ELCS Commands *** ");
                    printf("\n A - Show debug data              E - show CAN status    ");
                    printf("\n S - toggle SERVICE mode          T - show Locks ");
                    printf("\n V - show Version                 X - Clear screen");
                    printf("\n^A - Toggle debug data show     ");

                    if(sys_state != SYS_RUN_ST){
                        printf("\n *** Setup Mode Commands *** ");
                        printf("\n B - Enter Device Configuration   C - Enter Config values");
                        printf("\n D - show DIB status              Q - restart DIB ");
                        printf("\n U - CFG Utility menu             W - Clear Faults");
//                        printf("\n^R - software RESET");
                        printf("\n^R - software RESET               R - toggle RUN enable");
                        if(sys_svc_mode){
                            // Service Menu Uses:  F, G, H, I, J, K, L, M, N, O, P
                            svc_shw_menu();  
                        }
                    }
                    // Unused:  R, Y
                    break;

                case 'A':
                    show_debug_data();
                    break;

                case 'B': /* set Device Config values */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        cfg_dev_enter();
                    }
                    break;

                case 'C': /* set Config values */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        cfg_enter();
                    } 
                    break;

                case 'D': /* Show DIB Status */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        btemp = 0;
                        if(get_ch(&btemp)){  // return 0-15
                            printf("\n** DIB[%bu] Status**", btemp+1);
                            dib_shw_stat(btemp, 1);  // long format
                            dib_shw_config(btemp);
                            dib_shw_id(btemp);
                            dib_shw_cpstat(btemp, 0xFF);

                        }
                    }
                    break;

                case 'E':  /* show CAN status */
                    can_show_stat();
                    break;

                case 'R':  /* toggle RUN enable */
                    // optionally prevent DIB's from entering RUN mode
                    run_enable = !run_enable;
                    shw_run_enable();                    
                    break;

                case 'S':  /* toggle Service */
                    set_svc_mode(!sys_svc_mode);
                    break;

                case 'Q': /* restart DIB */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        btemp = 0;
                        if(get_ch(&btemp)){  // return: 0-15
                            dib_set_st(btemp, DEV_NODEVICE_ST);
                        }
                    }
                    break;

                case 'T':   /* show LOCK status */
                    shw_lock_stat();
                    break;

                case 'U':  /* CFG util */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        cfg_util();
                    }
                    break;

                case 'V':  /* show Version */
                    show_vers();
                    show_serno();
                    break;

                case 'W':   /* clear faults */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        clear_faults();
                    }
                    break;

                case 'X':
                    clear_screen();
                    break;

                case CNTL_A:  /* toggle continuous SHOW status */
                    db_show_flag = !db_show_flag;
                    if(db_show_flag){
                        clear_screen();
                    }
                    break;

                case CNTL_R:  /* software RESET */
                    if(chk_run_mode()){  // not allowed in RUN mode
                        printf("\nReset ELCS: 1=HW Reset, 2=Exit to ELCS Boot Loader: ");
                        c = getchar();
                        if(c == '1')
                            do_sw_reset();
                        else if(c == '2')
                            do_debug_exit();
                    }
                    break;

                case '\n':  /* ignore LineFeeds */
                    break;

                default:
                    if(!svc_do_cmd(c)) {
                        // any unclaimed cmd ends here...
                        db_show_flag = 0;
                        shw_device_flg = 0;
                    }
                    break;

            } /* end switch(c) */
            if(c != ':')
                crlf(); // printf("\n");
        }
    }
}


/*
|--------------------------------------------------------------
|  GET_INT()  -  enter integer value from keyboard
|--------------------------------------------------------------
*/
#if 1
BYTE get_int(int *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif

/*
|--------------------------------------------------------------
|  GET_BYTE()  -  enter BYTE value from keyboard
|--------------------------------------------------------------
*/
#if 1
BYTE get_byte(BYTE *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif

#if 1
/*
|--------------------------------------------------------------
|  GET_HEX_WORD()  -  enter HEX WORD value from keyboard
|--------------------------------------------------------------
*/
BYTE get_hex_word(WORD *val){
    WORD w_temp;

    w_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%x", &w_temp)==1)
        *val = w_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif

#if 0
/*
|--------------------------------------------------------------
|  GET_WORD()  -  enter WORD value from keyboard
|--------------------------------------------------------------
*/
BYTE get_word(WORD *val){
    WORD w_temp;

    w_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%u", &w_temp)==1)
        *val = w_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif


#if 0
BYTE get_pos(int *pos)
{
    printf("\nEnter Position [%d]: ", *pos);
    return(get_int(pos));
}

#endif

/*
|-------------------------------------------------------------------------
|  GET_CH() - prompt and enter channel 1-16.  Return 0-15.
|--------------------------------------------------------------------------
*/
BYTE get_ch(BYTE *ch)   // pass: 0-15
{
    BYTE new_val;
    
    new_val = (*ch)+1;   // default   
    printf("\nEnter Channel [%bd]: ", new_val);
    if(get_byte(&new_val)){  // anything entered (or just Enter)?
        // Restrict CH to 1..16
        if(new_val == 0)
            new_val = 1;
        else if(new_val > 16)
            new_val = 16;
        // convert to index range: 0-15
        *ch = new_val-1;
        return(1);  // new value entered
    }    
    else {
        return(0);  // nothing entered
    }
}



/*
|-------------------------------------------------------------------------
|  DO_SW_RESET()  -   execute software reset
|--------------------------------------------------------------------------
*/
void do_sw_reset(void)
{
    printf("\n** Software Reset...");

    while(tx0_busy){};  /* wait for UART message to send. */
    shut_down();  /* turn everything off */
    EA = 0;

    SFRPAGE = 0;
    RSTSRC = 0x10;  /* (0) force S/W reset */

}




/*
|-------------------------------------------------------------------------
|   SHW_ONOFF()  -  print ON/OFF message
|--------------------------------------------------------------------------
*/
void shw_onoff(BYTE on)
{
    if(on)
        printf("ON   ");
    else
        printf("OFF  ");
}


/*
|-------------------------------------------------------------------------
|   SHW_BIN()  -  print 1/0 Binary message
|--------------------------------------------------------------------------
*/
void shw_bin(BYTE on)
{
    if(on)
        printf("1 ");
    else
        printf("0 ");
}


/*
|-------------------------------------------------------------------------
|   CRLF() - print CR, LF
|--------------------------------------------------------------------------
*/
void crlf(void)
{
    printf("\n");
}


/*
|-------------------------------------------------------------------------
|  DO_DEBUG_EXIT()  -  Exit to Boot Loader
|--------------------------------------------------------------------------
*/
void do_debug_exit(void)
{
    void (*f)(void);

    printf("\n** Exiting to Boot Loader...");
    while(tx0_busy){};  /* wait for message to send. */
    shut_down();  /* turn everything off */
    EA = 0;

    /* jump to absolute addr 0x00AB */
    f = 0x00BB;
    f();

}


#if 1
/*
|-------------------------------------------------------------------------
|  GET_YES()  -  return True if 'Y' or 'y' is entered
|--------------------------------------------------------------------------
*/
BYTE get_yes(void)
{
    if(toupper(getchar()) == 'Y')
        return(1);
    else
        return(0);
}
#endif


/*
|-------------------------------------------------------------------------
|  CHK_RUN_MODE() - test for RUN mode 
|
|  Test for RUN mode and print lockout message if so.
|--------------------------------------------------------------------------
*/
BYTE chk_run_mode(void)
{
    if(sys_state == SYS_RUN_ST){
        printf("\n*** Run Mode Lockout ***");
        return(0);  // no cmds
    }
    else
        return(1);  // OK for cmds
}


/* end DBG.C */


