
//=============================================================
//   ELCC.H   -   Defines for ELCC.C
//
//=============================================================

#define USE_PLL      0      // 0=Use Internal 24.0Mhz, 1=Use PLL=48.0Mhz


//  Version numbers follow form of:  x.yy
//      x = major version:  0..9
//      y = minor version: 00..99

#define Version_Name   "ELCC_App"
#define Version_Major     0
#define Version_Minor     9    // Ver 0.9
#define Version_Year     12    // base year 2000
#define Version_Month     2    // Feb
#define Version_Day       2

#define DIB_Version     "1"  // Compatible with DIB Protocol Version Number

// Boot version storage area
#define bootVersion ((int code *) 0xFFC)
// Low byte is Minor ver
// High byte is Major ver

//
//  Flash Memory Map (C8051F580):
//       0x1FC00-1FFFF reserved for SiLabs
//       0x1FA00-1FBFF reserved for flash lock byte
//       0x10000-1F9FF Unused (Banked) code blocks
//       0x0FE00-0FFFF NV application Data storage
//       0x01000-0FDFF Application Code
//       0x00000-00FFF Boot Loader
//


// *** Common Defines **
#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long DWORD;
  typedef unsigned long uint32;     // 32 bit unsigned value
  #define BYTE_DEF
#endif

#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
  /* note: this macro allows clean BYTE to WORD conversions (without hassles with sign extension */
  #define BTOW(msb, lsb)((((msb)&0xFF)<<8) | ((lsb)&0xFF))
#endif


#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif



//  *** Global Values ***
//  These values are owned by HPT.C module and
//  are "extern" to other modules.
//
#if defined(ELCC_C)
  #define  _EXTRN_            // inside HPT.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

// General Purpose Bit Mask Arrays
_EXTRN_  const BYTE xdata bit_mask[8]
    #ifdef ELCC_C
    = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
    }
    #endif
    ;

_EXTRN_  const WORD xdata bit_mask16[16]
    #ifdef ELCC_C
    = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080,
    0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000, 0x8000,
    }
    #endif
    ;



_EXTRN_ WORD xdata timer;    // inc every 1msec.

#if 0   // not currenly used
_EXTRN_ WORD xdata adc0_val[9];  // ADC0 values
   #define  ADC0_AN0         0   // spare  TP8
   #define  ADC0_AN1         1   // spare  TP9  (under U2)
   #define  ADC0_AN2         2   // spare  TP10
   #define  ADC0_AN3         3   // spare  TP11 (under U2)
   #define  ADC0_AN4         4   // spare  TP12
   #define  ADC0_AN5         5   // spare  TP13 (under U2)
   #define  ADC0_AN6         6   // spare  TP14
   #define  ADC0_AN7         7   // spare  TP15 (under U2)
   #define  ADC0_BTEMP       8   // Board Temperature

_EXTRN_ BYTE xdata btemp_degc; // board temperature (Deg C)
_EXTRN_ bit  adc0_fault;       // 1=ADC0 fault has occurred (stuck)
#endif


_EXTRN_ bit  ea_flg;           // hold copy of EA flag bit
_EXTRN_ bit  sw_rst_flg;       // 1=execute full Software reset
_EXTRN_ BYTE xdata dipsw;      // current state of DIPSW
_EXTRN_ bit  shw_device_flg;   // 1=auto show device status data
_EXTRN_ WORD xdata app_begin;  // Low Addr for APP
_EXTRN_ WORD xdata app_end;    // High Addr for APP
_EXTRN_ BYTE xdata rst_source; // Initial Reset Source

_EXTRN_ BYTE xdata app_run_mode;  // 1=Rapid update RUN mode
_EXTRN_ BYTE xdata sys_estop;   // 1=System ESTOP, 0=Run
_EXTRN_ BYTE xdata sys_lock;    // 1=System LOCK, 0=Run
_EXTRN_ BYTE xdata sys_config_valid;  // 1=System Config is valid

_EXTRN_ BYTE xdata reset_flag;  // 1=EC recently Reset
_EXTRN_ bit  run_enable;        // 1=normal RUN mode enabled, 0=debug mode

#define  NUM_LOCK_CH    17
#define  TDS_LOCK_CH    16
_EXTRN_ BYTE xdata sys_lock_ch[NUM_LOCK_CH];   // 0=Unlock, 1=Lock
  // Holds current state of each system lock source.
  // lock channel bits:
  // 0-15 = DIB channels
  // 16 = TDS
  //

_EXTRN_ BYTE xdata sys_state;   // System State
  #define  SYS_INIT_ST     0    // System Initializing
  #define  SYS_SVC_ST      1    // Service Mode
  #define  SYS_SETUP_ST    2    // Setup Mode
  #define  SYS_RUN_ST      3    // Run Mode
  #define  SYS_BAD_ST      4

#define NUM_SYSST   5
_EXTRN_ const char code * code sysst_nam[]
  #ifdef ELCC_C
    = {
   "InitSt  ",         /*  0  */
   "SvcSt   ",         /*  1  */
   "SetupSt ",         /*  2  */
   "RunSt   ",         /*  3  */
   "??St    ",         /*  4  */
   }
  #endif
;



_EXTRN_ BYTE xdata sys_fault_code;   // System fault code
  #define  SYS_FLT_NONE           0
  #define  SYS_FLT_DEVFLT         1   // device fault
  #define  SYS_FLT_UNKNOWN        2

_EXTRN_ WORD xdata sys_fault_val;   // system fault debug value

_EXTRN_ const char code * code sys_fault_nam[]
  #ifdef ELCC_C
    = {
   "NoFault     ",         /*  0  */
   "DeviceFault ",         /*  1  */
   "??Flt       ",         /*  9  */
   }
  #endif
;


_EXTRN_ BYTE xdata sys_ready;   // System Ready State
// sys_ready state
#define  RDY_NRDY         0    // Not ready for run (Init or fault)
#define  RDY_RUN_OK       1    // Ready for Run State
#define  RDY_DEV_STOP     2    // One or more devices set Stop
#define  RDY_SWLOCK_OK    3    // Ready for SW Ilock (all devices clear)
#define  RDY_REMOTE_RUN   4    // Remote RUN State (all clear)
#define  RDY_LOCAL_RUN    5    // Local RUN state (all clear)




_EXTRN_ BYTE xdata cpu_ok_lamp;
  #define  CPUOK_OFF       0
  #define  CPUOK_RED       1
  #define  CPUOK_GRN       2
  #define  CPUOK_FL_RED    3
  #define  CPUOK_FL_GRN    4

_EXTRN_ BYTE xdata pwr_lamp;
  #define  PWR_OFF         0
  #define  PWR_ORG         1
  #define  PWR_BLU         2
  #define  PWR_FL_ORG      3
  #define  PWR_FL_BLU      4

_EXTRN_ BYTE xdata stat_lamp;
  #define  STAT_OFF         0
  #define  STAT_ORG         1
  #define  STAT_BLU         2
  #define  STAT_FL_ORG      3
  #define  STAT_FL_BLU      4


// TDS Software Lock State (also sets LED)
_EXTRN_  BYTE xdata tds_lock;    // 0:NoLock 1:LockON 2:LockOff
   #define TDS_LOCK_NONE      0   // Local mode - Lock disabled (LED OFF)
   #define TDS_LOCK_ON        1   // Remote mode - Lock ON (LED ORG)
   #define TDS_LOCK_OFF       2   // Remote mode - Lock OFF (LED BLU)
_EXTRN_  BYTE xdata tds_lock_req;   // Lock request from TDS, 1:TDS_LOCK_ON, 2:TDS_LOCK_OFF

_EXTRN_  WORD xdata tds_lock_timer;  // lock timeout timer (xmsec)

_EXTRN_ const char code * code tds_lock_nam[]
  #ifdef ELCC_C
    = {
   "Lock_None   ",         /*  0  */
   "Lock_On     ",         /*  1  */
   "Lock_Off    ",         /*  2  */
   }
  #endif
;

// State from NC indicates the current state of the Etherent link
_EXTRN_  BYTE xdata tds_link;    // 0:NoConnection 1:ConnInit 2:Conn OK 3:Fault
// also sets FP lamp
   #define TDS_LINK_NONE    0    // 0:NoNetwork connection (LED OFF)
   #define TDS_LINK_LISTEN  1    // 1:Server Listening (LED ORG)
   #define TDS_LINK_CONN    2    // 2:Connected (LED BLU)
   #define TDS_LINK_FAULT   3    // 3:Fault (LED Flashing ORG)

_EXTRN_ const char code * code tds_link_nam[]
  #ifdef ELCC_C
    = {
   "Link_None      ",         /*  0  */
   "Link_Listen    ",         /*  1  */
   "Link_Connected ",         /*  2  */
   "Link_Fault     ",         /*  3  */
   }
  #endif
;

_EXTRN_  BYTE xdata tds_run_cmd;  // 0:Goto Setup  1:Goto Run


// Network Comm status values
_EXTRN_ BYTE xdata nc_state;
   #define    NC_IDLE_ST    0   // IDLE (no EC Comm)
   #define    NC_INIT_ST    1   // Init (reading EC data)
   #define    NC_RUN_ST     2   // RUN (EC Comm OK)

_EXTRN_ BYTE xdata nc_error;
   #define    NC_NO_ERR     0   // no error

_EXTRN_ BYTE xdata nc_rotsw;
_EXTRN_ BYTE xdata nc_link;
_EXTRN_ BYTE xdata nc_ver_min;
_EXTRN_ BYTE xdata nc_ver_maj;
_EXTRN_ BYTE xdata nc_ver_day;
_EXTRN_ BYTE xdata nc_ver_month;
_EXTRN_ BYTE xdata nc_ver_year;
_EXTRN_ WORD xdata nc_serno;



// Front Panel Display status values
_EXTRN_ BYTE xdata ds_state;
_EXTRN_ BYTE xdata ds_error;
_EXTRN_ BYTE xdata ds_dipsw;
_EXTRN_ BYTE xdata ds_btn_1_8;      // Debounced Buttons 1-8
_EXTRN_ BYTE xdata ds_btn_9_16;     // Debounced Buttons 9-16
_EXTRN_ BYTE xdata ds_btn_17_18;    // Debounced Button 17 & LOCAL(18)
#define  NUM_BTNS  18
_EXTRN_ BYTE xdata ds_btn_st[NUM_BTNS];
#define  TDS_CH_BTN  16
#define  LOCAL_BTN   17
_EXTRN_ BYTE xdata local_mode;    // 0=Remote Mode, 1=Front Panel Local Mode

_EXTRN_ BYTE xdata ds_ver_min;
_EXTRN_ BYTE xdata ds_ver_maj;
_EXTRN_ BYTE xdata ds_ver_day;
_EXTRN_ BYTE xdata ds_ver_month;
_EXTRN_ BYTE xdata ds_ver_year;
_EXTRN_ WORD xdata ds_serno;






/*  Port Usage   */
/*  Port Usage   */
sbit   VREF         = P0^0;   /* P0.0 VREF (analog) */
sbit   SCK          = P0^1;   /* P0.1 SPI Serial Clock Output */
sbit   SDI          = P0^2;   /* P0.2 SPI Serial Data input (MISO) */
sbit   SDO          = P0^3;   /* P0.3 SPI Serial Data Output (MOSI) */
sbit   CTX0         = P0^4;   /* P0.4 UART0 TX Debug output */
sbit   CRX0         = P0^5;   /* P0.5 UART0 RX Debug input */
sbit   CAN_TX       = P0^6;   /* P0.6 CAN Comm */
sbit   CAN_RX       = P0^7;   /* P0.7 CAN Comm */

sbit   NSS          = P1^0;   /* P1.0 SPI Slave Select (0=Enabled) */
sbit   P1_1         = P1^1;   /* P1.1 */
sbit   SYSCLK       = P1^2;   /* P1.2 SYSCLK to CPLDS */
sbit   TX_485       = P1^3;   /* P1.3 RS485 TX to Devices */
sbit   RX_485       = P1^4;   /* P1.4 RS485 RX From Devices */
sbit   P1_5         = P1^5;   /* P1.5  */
  #define  UART_BLIP    P1_5       /* Test blip each UART ISR */
sbit   P1_6         = P1^6;   /* P1.6  */
  #define  MAIN_BLIP    P1_6      /* test Blip each main loop */
sbit   P1_7         = P1^7;   /* P1.7  */
  #define  DIB_BLIP     P1_7      /* test blip each DIB UART ISR */

sbit   PWR_ENB_09   = P2^0;   /* P2.0 Power Enable 09 Status Input, 1=Power Enabled, 0=Power Disabled */
sbit   SYS_ES_STAT  = P2^1;   /* P2.1 System E-Stop STatus Input, 1=Stop, 0=Run */
sbit   RX_EN        = P2^2;   /* P2.2 RS485 RX Enable, 0=TX, 1=RX */
sbit   PWR_ENB_01   = P2^3;   /* P2.3 Device Power Enable Output, 1=Enable, 0=Disable */
sbit   P2_4         = P2^4;   /* P2.4  */
sbit   P2_5         = P2^5;   /* P2.5  */
sbit   MON_24VSW    = P2^6;   /* P2.6 24V Switched Monitor (Analog In) */
sbit   MON_24V      = P2^7;   /* P2.7 24V Supply monitor (Analog In) */

sbit   C_LED1_N     = P3^0;   /* P3.0 Status LED #1 Output, 0=On, 1=Off */
  #define  BLINK_LED_N  C_LED1_N
sbit   C_LED2_N     = P3^1;   /* P3.1 Status LED #2 Output, 0=On, 1=Off */
  #define  STAT_LED_N   C_LED2_N
sbit   P3_2         = P3^2;   /* P3.2  */
  #define  TMR_ISR_BLIP   P3_2     /* blip each 1.0msec timer isr */
sbit   P3_3         = P3^3;   /* P3.3  */
sbit   P3_4         = P3^4;   /* P3.4  */
sbit   P3_5         = P3^5;   /* P3.5  */
sbit   P3_6         = P3^6;   /* P3.6  */
sbit   P3_7         = P3^7;   /* P3.7  */



// Note: P4 ports are not bit addressible
#define  DIPSW1       0x01    /* P4.0 DIPSW #1 Input, 0=On, 1=Off */
#define  DIPSW2       0x02    /* P4.1 DIPSW #2 Input, 0=On, 1=Off */
#define  DIPSW3       0x04    /* P4.2 DIPSW #3 Input, 0=On, 1=Off */
#define  DIPSW4       0x08    /* P4.3 DIPSW #4 Input, 0=On, 1=Off */
//     P4_4           0x10    /* P4.4 (spare) */
//     P4_5           0x20    /* P4.5 (spare) */
//     P4_6           0x40    /* P4.6 (spare) */
//     P4_7           0x80    /* P4.7 (spare) */



// *** ELCS.C Prototypes ***
void init(void);
void show_vers(void);
void show_dib_vers(void);
void delay(int dly);
void analog_init(void);
WORD adc0_convert(BYTE ch);
void adc_update(void);
BYTE get_board_temp(void);
BYTE cnv_board_temp(WORD adc);
void show_serno(void);
int min(int a, int b);
int max(int a, int b);
void show_debug_data(void);
void do_new_btn(BYTE btn);
void shw_btn(BYTE btn);
void sys_state_update(void);
void sys_set_state(BYTE st);
void shw_sys_state(void);
void sys_estop_update(void);
void shw_sys_estop(void);
void sys_lock_ch_set(BYTE ch, BYTE lock);
void shw_sys_lock(void);
void shw_lock_ch(BYTE ch);
void shw_local_mode(void);
void local_mode_set(BYTE loc);
void shw_ch(BYTE ch);
//void tds_bypass_set(BYTE bp);
//void shw_tds_bypass(void);
void tds_update(void);
void tds_link_set(BYTE link);
void shw_tds_link(void);
void tds_lock_set(BYTE lock_req);
void shw_tds_lock(void);
void sys_set_flt(BYTE new_fault, int fault_val);
void shw_sys_flt(void);
void set_tds_run(BYTE run);
void shw_tds_run(void);
void clear_faults(void);
void shw_lock_stat(void);
void shw_run_enable(void);



// *** DBG.C prototypes ***
void do_debug_menu(void);
void do_sw_reset(void);
void shut_down(void);
BYTE get_int(int *val);
BYTE get_byte(BYTE *val);
BYTE get_hex_word(WORD *val);
BYTE get_word(WORD *val);
void shw_onoff(BYTE on);
void shw_bin(BYTE on);
void crlf(void);
void do_debug_exit(void);
BYTE get_yes(void);
BYTE get_ch(BYTE *ch);


#undef _EXTRN_


/* end DBT.h */