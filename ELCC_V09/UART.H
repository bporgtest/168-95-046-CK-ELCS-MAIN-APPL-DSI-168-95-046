/*  ELCS_UART.H   -  include file for UART.C  */



//  *** Global Values ***
//  These values are owned by UART.C module and
//  are "extern" to other modules.
//
#ifdef UART_C
  #define  _EXTRN_            // inside UART.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

#define  UART0_ENABLE    1     //1=include UART0 routines


#define  SBUFLEN    80
_EXTRN_ char xdata sbuf[SBUFLEN];


//  Direct normal console I/O to UART0
#define  getchar(x)   getchar0(x)
//#define  putchar(x)   putchar0(x)
#define  if_getchar(x)  if_getchar0(x)
#define  gets(s, mxlen)  gets0(s, mxlen)

#define  USE_IRQ_CH0  1        // 1=use interrupts for SIO0

#if UART0_ENABLE
#if USE_IRQ_CH0
/* TX buffer for interrupt routines */
#define  TX0_BUF_LEN  256     /* size of TX buffer - must be power of 2 */
#define  RX0_BUF_LEN  1024     /* size of RX buffer - must be power of 2 */
_EXTRN_ char xdata tx0_buf[TX0_BUF_LEN];
_EXTRN_ char xdata rx0_buf[RX0_BUF_LEN];
_EXTRN_ unsigned int xdata tx0_in, tx0_out;  /* head, tail ptrs to buffer */
_EXTRN_ unsigned int xdata rx0_in, rx0_out;  /* head, tail ptrs to buffer */
_EXTRN_ bit  tx0_busy;              /* 1=TX currently busy */
_EXTRN_ unsigned long xdata baud0;
#endif
#endif // UART0_ENABLE


//  *** Function Prototypes ***
#if UART0_ENABLE
  void uart0_init(void);
  void uart0_enable(void);
  void uart0_disable(void);
  void uart0_baud(unsigned long baud);
  void uart0_test_menu(void);
  char putchar0(char c);
  char *gets0(char *s, int mxlen);
  char if_getchar0(void);
  char getchar0(void);
  char _getkey0 (void);
  char if_getkey0(void);
#endif // UART0_ENABLE


void home_screen(void);
void clear_screen(void);
char if_getchar(void);
char putchar(char c);
char getchar(void);


//   *** Useful Defines ***
#define  ESC      0x1B
#define  CNTL_A   ('A' - 0x40)
#define  CNTL_C   ('C' - 0x40)
#define  CNTL_R   ('R' - 0x40)
#define  CNTL_S   ('S' - 0x40)


#undef _EXTRN_
