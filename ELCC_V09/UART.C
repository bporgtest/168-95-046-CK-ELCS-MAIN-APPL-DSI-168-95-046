/*  
|=========================================================================
|
|  UART.C  - Uart routines for ELCC
|
|  Routines to handle Serial Port UART0 task using
|  SiLabs C8051F580.
|
|  Channel 0 Routine -  Debug Port
|    UART0_INIT()  -  initialize serial debug channel
|    UART0_ENABLE()  -  Enable UART0 for operation
|    UART0_DISABLE()  -  Disable UART0 operations
|    if_getchar0()  - return serial character (if available)
|    getchar0() - get character (with echo)
|    _getkey0() - low level get character (no echo)
|    gets0() - input string
|    PUTCHAR0() - send char to terminal
|    if_getkey0()  - return character (if available) (no echo)
|
|
|  Console Routines
|    PUTCHAR() - send char to host
|    HOME_SCREEN()  -  send cursor to terminal home (upper left)
|    CLEAR_SCREEN()  -  clear terminal screen
|
|  These routines are setup to work in conjunction with the
|  Keil library routines:
|    getchar()
|    printf()
|    scanf()
|    etc...
|
|  Notes:
|    1)  CAUTION!!! - these routines set the SFRPAGE register to 0
|        to access the serial registers.   Calling routines must remember
|        to restore SFRPAGE values as needed between printouts.
|
|
|  Created:  4/28/03  S. Taylor
|  Updated:  4/29/03  S. Taylor
|=========================================================================
*/

#include "compiler_defs.h"    // Compiler macros
#include "C8051F580_defs.h"   // Register Defines
#include <stdio.h>       // printf...
#include <ctype.h>       // isprint()
#include "elcc.h"
#include "cfg.h"     // CFG defines


#define UART_C
#include "uart.h"    // global defines
#undef  UART_C

/*** local prototypes ***/
#if USE_IRQ_CH0
void low_putc0(char c);
#endif

/*
|-------------------------------------------------------------------------
|   UART0_INIT()  -  initialize serial debug channel
|--------------------------------------------------------------------------
*/
#if UART0_ENABLE
void uart0_init(void)
{

    /* Setup UART0
     |  Format:  8N1
     |  Use dedicated Baud Rate Generator:
     |  for: 19200 baud
     |     Reload = 65536-(sysclk/2*baud)=65536-(24.0E6/2/19200)=65536-625=64911
     |  for: 115200 baud
     |     Reload = 65536-(sysclk/2*baud)=65536-(24.0E6/2/115200)=65536-104.16=65432
     |
     */
    #define BAUD_19200   64911 
    #define BAUD_115200  65432

    SFRPAGE = CONFIG_PAGE;        //Port SFR's on Configuration page (0F)
    if(dipsw & DIPSW1){  // 115200
        SBRLH0 = HIGHBYTE(BAUD_115200);  // (0F)
        SBRLL0 = LOWBYTE(BAUD_115200);
    }
    else {  // 19200
        SBRLH0 = HIGHBYTE(BAUD_19200);  // (0F)
        SBRLL0 = LOWBYTE(BAUD_19200);
    }
    SBCON0 = 0x43;   // (0F) Enable, prescale = 1

    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */
    SMOD0 = 0x0C;    // (0) 8 bits, no parity
    SCON0 = 0x10;    // (0) RX Enable

    uart0_enable();

}

/*
|-------------------------------------------------------------------------
|  UART0_ENABLE()  -  Enable UART0 for operation
|--------------------------------------------------------------------------
*/
void uart0_enable(void)
{
#if USE_IRQ_CH0
    TI0 = 0;         // ready to send
    RI0 = 0;         // none received
    REN0 = 1;        // RX enable
//    PS = 1;          // high priority
    PS = 0;          // low priority
    tx0_in = 0;      // FIFO head pointer
    tx0_out = 0;     // FIFO tail pointer
    rx0_in = 0;      // FIFO head pointer
    rx0_out = 0;     // FIFO tail pointer
    tx0_busy = 0;
    ES0 = 1;         // enable UART0 interrupts (RX & TX)
#else  // use polled mode
    TI0 = 1;         // start with TX Ready
    RI0 = 0;         // none received
    ES0 = 0;         // disable UART0 interrupts
#endif
}

/*
|-------------------------------------------------------------------------
|  UART0_DISABLE()  -  Disable UART0 operations
|--------------------------------------------------------------------------
*/
#if 0  // not currently used
void uart0_disable(void)
{
    REN0 = 0;        // RX disable
    SFRPAGE = CONFIG_PAGE;        //Port SFR's on Configuration page (0F)
    SBCON0 = 0x0;   // (0F) disable baud clock
    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */

#if USE_IRQ_CH0
    tx0_busy = 0;
#endif
    ES0 = 0;         // disable UART0 interrupts
}
#endif

/*
|-------------------------------------------------------------------------
|  UART0_BAUD()  -  set UART0 Baud Rate
|
|  This function will setup UART0 for the specifed baud rate.
|--------------------------------------------------------------------------
*/
#if 0   // no used - needs updated...
void uart0_baud(unsigned long baud)
{
    //  Reload = 65536-(tmr2clk/16*baud)
    //  Tmr2clk = SYSCLK = 24.5MHZ
    //  SYSCLK / 16 = 24500000/16 = 1531250
    WORD cnt;

    baud0 = baud;    // remember
    SFRPAGE = TMR2_PAGE;   /* also UART0_PAGE (0) */
    TMR2CN = 0x00;   /* stop timer 2 */
    TMR2CF = 0x0A;   /* SYSCLK, enable T2 toggle, cnt up */
    cnt = 65536-((1531250L+(baud>>1))/baud);
    RCAP2L = LOWBYTE(cnt);
    RCAP2H = HIGHBYTE(cnt);
    TMR2L = 0xFF;    // immediate reload
    TMR2H = 0xFF;    //
    TMR2CN = 0x04;   /* Autoreload timer, RUN=1 */

}
#endif

/*
|--------------------------------------------------------------
|  if_getchar0()  - return serial character (if available)
|
|  return next character if available, otherwise
|  return NULL (0);
|--------------------------------------------------------------
*/
#if 1
char if_getchar0(void)
{
    char c;

#if USE_IRQ_CH0
    if(rx0_in != rx0_out){
        c = getchar0();
    }
    else {
        c = 0;  /* none ready */
    }
#else  // polled mode
    SFRPAGE = UART0_PAGE;   /* page 0 */
    if(RI0){
        c = getchar0();
    }
    else{
        c = 0;
    }
#endif
    return(c);
}
#endif

/*
|--------------------------------------------------------------
|  getchar0() - get character (with echo)
|
|  return next character - wait if needed
|--------------------------------------------------------------
*/
char getchar0(void)
{
    char c;

    c = _getkey0();
    putchar0(c);  /* echo */
    return(c);
}

/*
|--------------------------------------------------------------
|  _getkey0() - low level get character (no echo)
|
|  return next character - wait if needed
|--------------------------------------------------------------
*/
char _getkey0 (void)
{
    char c;

#if USE_IRQ_CH0   // interrupt version
    while(rx0_in == rx0_out){};  /* wait for character ready */

    c = rx0_buf[rx0_out];
    rx0_out = (rx0_out + 1) & (RX0_BUF_LEN-1);

#else   // polled mode
    SFRPAGE = UART0_PAGE;   /* page 0 */
    while(!RI0){};  /* wait for character ready */
    c = SBUF0;
    RI0 = 0;
#endif
    return(c);
}


/*
|--------------------------------------------------------------
|  if_getkey0()  - return character (if available) (no echo)
|
|  return next character if available, otherwise
|  return NULL (0);
|--------------------------------------------------------------
*/
char if_getkey0(void)
{
    char c;

#if USE_IRQ_CH0
    if(rx0_in != rx0_out){
        c = _getkey0();
    }
    else {
        c = 0;  /* none ready */
    }
#else  // polled mode
    SFRPAGE = UART0_PAGE;   /* page 0 */
    if(RI0){
        c = _getkey0();
    }
    else{
        c = 0;
    }
#endif
    return(c);
}



/*
|--------------------------------------------------------------
|  gets0() - input string
|
|  This routine replaces the standard library version of gets().
|  This version will abort on any <ESC> or <Cntrl-C> key and
|  will leave an <ESC> character in the first string position.
|  Otherwise it works the same as the normal gets().
|
|  Note:  this routine includes MXLEN parameter to match the
|         verion in the Keil library, even though this isn't
|         standard ANSI.
|--------------------------------------------------------------
*/
char *gets0(char *s, int mxlen)
{
    char c;
    char *ps;

    ps = s;   /* mark beginning of string */
    while(1){
        c = _getkey0();  /* no echo */
#if 1
        if(c == '\r'){
            putchar0('\n');   /* also echo's '\r' */
            break;
        }
#else
        if(c == '\n'){
            putchar0(c);
            break;
        }
#endif
        else if(c == ESC){  /* abort on <ESC> */
            s = ps;  /* dump any char's so far */
            *s++ = ESC;
            break;
        }
        else if(c == CNTL_C){
            s = ps;
            *s++ = ESC;
            break;
        }
        else if(c == '\b'){  /* BKSP */
            if(s > ps){  /* any char in string? */
                putchar0('\b');
                putchar0(' ');
                putchar0('\b');
                s--;
            }
            else{   /* return with just <BKSP> in buffer */
                s = ps;
                *s++ = c;
                break;
            }
        }
        else if((s-ps) >= mxlen) {   /* stop when full */
            break;
        }
        else{
            *s++ = c;
            putchar0(c);  /* echo */
        }
    }
    *s = '\0';
    if((c == ESC)||(c == CNTL_C))
        return(0);
    else
        return(s);
}

/*
|-------------------------------------------------------------------------
|  PUTCHAR0() - send char to terminal
|     expands '\n' into CR LF
|--------------------------------------------------------------------------
*/
char putchar0(char c)  {

#if USE_IRQ_CH0  //  Interrupt version
    if (c == '\n')
        low_putc0('\r');
    low_putc0(c);
    return (c);

#else  // use simple polled mode
    SFRPAGE = UART0_PAGE;   /* page 0 */
    if (c == '\n')  {
        while (!TI0);
        TI0 = 0;
        SBUF0 = '\r';                /* output CR  */
    }
    while (!TI0);
    TI0 = 0;
    return (SBUF0 = c);

#endif
}


#if USE_IRQ_CH0
/*
|--------------------------------------------------------------------
|   LOW_PUTC0()  -  low level PUTC for IRQ mode
|--------------------------------------------------------------------
*/
void low_putc0(char c)
{

    SFRPAGE = ACTIVE_PAGE;   /* page 0 */
    if(tx0_busy){
        // if buffer is full then wait for room
        while((tx0_in+1 & (TX0_BUF_LEN-1)) == tx0_out){};

        // push into FIFO
        tx0_buf[tx0_in] = c;
        tx0_in = (tx0_in+1) & (TX0_BUF_LEN-1);
    }
    else{
        /* if empty then send directly (will get interrupt when done) */
        tx0_busy = 1;
        SBUF0 = c;
    }
}

/*
|--------------------------------------------------------------------
|   SIO0_ISR()  -   UART0 interrupt service routine
|
|   This routine is executed either at the completion of
|   a TX operation or when a new character is received.
|
|   For TX interrupts, send next character from FIFO, if available.
|   For RX interrupts, grab character and store in RX_BUFF.
|
|--------------------------------------------------------------------
*/
void sio0_isr(void) interrupt 4   /* vector at 0x0023 */
{
//    P2_5_BLIP = 1;

    SFRPAGE = ACTIVE_PAGE;   /* just to be safe (should be automatically set) */

    if(TI0){  /* previous TX complete - now ready for next char? */
        TI0 = 0;
        if(tx0_in != tx0_out){  /* not empty */
            SBUF0 = tx0_buf[tx0_out];
            tx0_out = (tx0_out + 1) & (TX0_BUF_LEN-1);
            tx0_busy = 1;
        }
        else{  /* nothing more to send */
            tx0_busy = 0;
        }
    }

    if(RI0) {
        RI0 = 0;

        // push into FIFO
        rx0_buf[rx0_in] = SBUF0;

        // Advance buffer (unless already full)
        if((rx0_in+1 & (RX0_BUF_LEN-1)) != rx0_out)
            rx0_in = (rx0_in+1) & (RX0_BUF_LEN-1);
    }

//    P2_5_BLIP = 0;

}
#endif  // use INT_CH0

#endif  // UART0_ENABLE


//=================================================================================================
//============================= CONSOLE ROUTINES ====================================================
//=================================================================================================



/*
|-------------------------------------------------------------------------
|  PUTCHAR() - send char to host
|     expands '\n' into CR LF
|
|  This routine is called by PRINT and other library routines.
|  Here we direct it UART0.
|--------------------------------------------------------------------------
*/
char putchar (char c)  {
    return(putchar0(c));
}

// note about GETCHAR():
//
// Note Linker insists on using the getchar() routine
// built into the C-libarary and will not let us link
// in a new version here.    However since the library
// getchar() just calls _getkey() we can customize this
// routine to point to UART0 here.
char _getkey(void)
{
    return(_getkey0());
}


/*
|-------------------------------------------------------------------------
|   HOME_SCREEN()  -  send cursor to terminal home (upper left)
|--------------------------------------------------------------------------
*/
void home_screen(void)
{
#if 0
    if((BYTE)config[CFG_DB_TERM_TYPE] == 1){  /* ANSI terminal (Hyperterminal) */
        putchar(ESC);
        putchar('H');
    }
    else{   /* TV920 terminal */
        putchar(0x1E);   /* home cursor (no clear screen) */
    }
#else
        putchar(ESC);
        putchar('H');
#endif
}

/*
|-------------------------------------------------------------------------
|   CLEAR_SCREEN()  -  clear terminal screen
|--------------------------------------------------------------------------
*/
void clear_screen(void)
{
#if 0
    if((BYTE)config[CFG_DB_TERM_TYPE] == 1){  /* ANSI terminal (Hyperterminal) */
        putchar(ESC);
        putchar('H');
        putchar(ESC);
        putchar('J');  /* clr screen */
    }
    else{   /* TV920 terminal */
        putchar(26);   /* ^Z = home & clr screen */
    }
#else
        putchar(ESC);
        putchar('H');
        putchar(ESC);
        putchar('J');  /* clr screen */
#endif
}

/* end uart.c */
