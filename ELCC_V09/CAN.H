/*  CAN.H   -  CAN defines for F580 CAN routines  */


#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define BYTE_DEF
#endif

//  *** Global Values ***
//  These values are owned by CAN.C module and
//  are "extern" to other modules.
//
#ifdef CAN_C
  #define  _EXTRN_            // inside UART.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif


/*
|  *** Summary of CAN Object Usage for ELCS ***
|
|   obj  dir  Msg      ID    Mask      Usage
|-----------------------------------------------------------------
|    1   TX   ECxx  300-3FF  0x7FF     All Send Messages
|        TX   DBxx  400-4FF  0x7FF     All Send Messages
|    2   RX   NC1   201      0x7FF     NC Status Messages
|    3   RX   NC2   202      0x7FF     NC Version Messages
|    4   RX   NC3   203      0x7FF     TDS Heartbeat messages
|    5   RX   NC4   204      0x7FF     NC Cmd response messages
|    6   RX   NC8   208      0x7FF     NC Action Cmd messages
|    7   RX   DS1   501      0x7FF     DS Status Messages
|    8   RX   DS2   502      0x7FF     DS Version Messages
| 
|
*/

//  CAN message ID's used by ELSC System
#define   NC1_ID       0x201   /* Net Control Status */
#define   NC2_ID       0x202   /* Net Control Version data */
#define   NC3_ID       0x203   /* TDS Heartbeat */
#define   NC4_ID       0x204   /* EC Cmd Response */
#define   NC8_ID       0x208   /* Net Control Action Request to EC */
#define   NC9_ID       0x209   /* Net Control Action Request to DS */
#define   EC1_ID       0x301   /* ELCS Status */
#define   EC2_ID       0x302   /* ELCS Version data */
#define   EC3_ID       0x303   /* NC Action cmd response */
#define   EC8_ID       0x308   /* ELCS Action cmd to NC */
#define   EC9_ID       0x309   /* ELCS Action cmd to DS */
#define   DB1_BASE_ID  0x401   /* DIB Status ch:0-F */
#define   DB2_BASE_ID  0x402   /* DIB Config ch:0-F */
#define   DB3_BASE_ID  0x403   /* DIB Version ch:0-F */
#define   DB4_BASE_ID  0x404   /* DIB Name ch:0-F */
#define   DS1_ID       0x501   /* Display Status */
#define   DS2_ID       0x502   /* Display version */
#define   DS3_ID       0x503   /* EC Cmd response */
#define   DS4_ID       0x504   /* NC Cmd response */


//  Action Commands
/* Common Commands */
#define   ACT_NOP        0x00     // NoOp - echo data
#define   ACT_RST        0x01     // Reset device
#define   ACT_GET_VER    0x02     // request SW Version
#define   ACT_SET_CFG    0x03     // Set Config parameter
#define   ACT_GET_CFG    0x04     // Get Config Parameter

// Action Cmds from NC
#define   ACT_SW_LOCK    0x20     // Software Interlock Heartbeat
#define   ACT_RUN_MODE   0x21     // Set Setup/Run Mode
#define   ACT_CLR_FLT    0x22     // Clear Faults
#define   ACT_SET_DOUT   0x23     // Set Digital Outputs
#define   ACT_PLS_DOUT   0x24     // Pulse Digital Outputs
#define   ACT_SET_ENB    0x25     // Set Lock Enables
#define   ACT_SET_PCFG   0x26     // Set Port Config
#define   ACT_GET_PCFG   0x27     // Get Port Config
#define   ACT_SAV_PCFG   0x28     // Save Port Config to NV
#define   ACT_CLR_RST    0x29     // Clear RESET flag
#define   ACT_RESEND     0x2A     // Resend all CAN data


//  *** Configuration Defines ***
//  To save memory and processing time, only define the maximum
//  number of RX object required.   Currently as many as 16 objects
//  can be handled (1 TX + 15 RX).  This can easily be expanded to
//  the full 32 if needed.
#define  CAN_NUM_OBJ    10              // # of OBJ's to handle (MAX 16)

_EXTRN_ BYTE xdata can_tx_data[8];    /* data to transmit */
_EXTRN_ bit can_tx_busy;  /* 1 = current TX in progress (don't call can_send()) */

//  For each RX object in use, define an 10 byte buffer
//  to hold 8 bytes of RX data and 2 bytes for RX ID.
//     data[0..7] = actual data bytes received
//     data[8] = LSB of actual RX ID
//     data[9] = MSB of actual RX ID
//  Define a RX flag which is set when data is stored in buffer.
#if CAN_NUM_OBJ >= 2
  _EXTRN_ BYTE xdata can_rx2_data[10];  /* data received from obj 2 */
  _EXTRN_ bit can_rx2_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx2_cnt;       /* count # of packets rcv'd */
  _EXTRN_ bit can_nc1_ok;               /* 1=Comm OK */
  _EXTRN_ WORD can_rx2_tmr;             /* timeout timer */
#endif

#if CAN_NUM_OBJ >= 3
  _EXTRN_ BYTE xdata can_rx3_data[10];  /* data received from obj 3 */
  _EXTRN_ bit can_rx3_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx3_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 4
  _EXTRN_ BYTE xdata can_rx4_data[10];  /* data received from obj 4 */
  _EXTRN_ bit can_rx4_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx4_cnt;       /* count # of packets rcv'd */
  _EXTRN_ bit can_nc3_ok;               /* 1=Comm OK */
  _EXTRN_ WORD can_rx4_tmr;             /* timeout timer */
#endif

#if CAN_NUM_OBJ >= 5
  _EXTRN_ BYTE xdata can_rx5_data[10];  /* data received from obj 5 */
  _EXTRN_ bit can_rx5_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx5_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 6
  _EXTRN_ BYTE xdata can_rx6_data[10];  /* data received from obj 6 */
  _EXTRN_ bit can_rx6_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx6_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 7
  _EXTRN_ BYTE xdata can_rx7_data[10];  /* data received from obj 7 */
  _EXTRN_ bit can_rx7_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx7_cnt;       /* count # of packets rcv'd */
  _EXTRN_ bit can_ds1_ok;               /* 1=Comm OK */
  _EXTRN_ WORD can_rx7_tmr;             /* timeout timer */
#endif

#if CAN_NUM_OBJ >= 8
  _EXTRN_ BYTE xdata can_rx8_data[10];  /* data received from obj 8 */
  _EXTRN_ bit can_rx8_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx8_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 9
  _EXTRN_ BYTE xdata can_rx9_data[10];  /* data received from obj 9 */
  _EXTRN_ bit can_rx9_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx9_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 10
  _EXTRN_ BYTE xdata can_rx10_data[10];  /* data received from obj 10 */
  _EXTRN_ bit can_rx10_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx10_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 11
  _EXTRN_ BYTE xdata can_rx11_data[10];  /* data received from obj 11 */
  _EXTRN_ bit can_rx11_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx11_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 12
  _EXTRN_ BYTE xdata can_rx12_data[10];  /* data received from obj 12 */
  _EXTRN_ bit can_rx12_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx12_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 13
  _EXTRN_ BYTE xdata can_rx13_data[10];  /* data received from obj 13 */
  _EXTRN_ bit can_rx13_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx13_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 14
  _EXTRN_ BYTE xdata can_rx14_data[10];  /* data received from obj 14 */
  _EXTRN_ bit can_rx14_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx14_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 15
  _EXTRN_ BYTE xdata can_rx15_data[10];  /* data received from obj 15 */
  _EXTRN_ bit can_rx15_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx15_cnt;       /* count # of packets rcv'd */
#endif

#if CAN_NUM_OBJ >= 16
  _EXTRN_ BYTE xdata can_rx16_data[10];  /* data received from obj 16 */
  _EXTRN_ bit can_rx16_flag;             /* 1=RX data ready */
  _EXTRN_ BYTE xdata can_rx16_cnt;       /* count # of packets rcv'd */
#endif

_EXTRN_ WORD xdata can_timer;           /* inc every 1.0msec */
_EXTRN_ BYTE xdata rx_pkt_cnt, tx_pkt_cnt;  /* inc each RX, TX packet */
_EXTRN_ BYTE xdata can_stat;            /* CAN status register image */
_EXTRN_ BYTE xdata can_overrun_cnt;     /* # of overrun packets */
_EXTRN_ bit  can_boff;                  /* 1=current in BUSOFF state */
_EXTRN_ BYTE xdata can_lerr;            /* Last Error */
_EXTRN_ BYTE xdata can_ecnt;            /* # of errors reported */
_EXTRN_ BYTE xdata can_stat_cnt;        /* # of status interrupts */
_EXTRN_ BYTE xdata can_tx_tmr;          /* TX timeout timer (x10msec) */

_EXTRN_ WORD xdata can_tx_id;           /* ID of last TX pkt */
_EXTRN_ BYTE xdata can_act_tmr;         /* Action message timeout timer (x10msec) */

_EXTRN_ bit  can_act_busy;              /* 1=Action Cmd pending */
_EXTRN_ WORD xdata can_act_id;          /* ID of last (current) ACT message */

_EXTRN_ BYTE can_dbx_flag[NUM_DIB_CH];  /* Time to send DBx msg, 0x1=DB1, 0x2=DB2, 0x4=DB3, 0x8=DB4 */
  #define  DB1_RDY  0x01      // send DB1 (Status)
  #define  DB2_RDY  0x02      // send DB2 (config)
  #define  DB3_RDY  0x04      // send DB3 (version)
  #define  DB4_RDY  0x08      // send DB4 (name)
_EXTRN_ bit  can_ec1_flag;              /* 1=Time to send EC1 msg */
_EXTRN_ bit  can_ec2_flag;              /* 1=Time to send EC2 msg */

_EXTRN_ BYTE can_db4_ndx[NUM_DIB_CH];   /* DB4 string index (between messages) */

//_EXTRN_ BYTE can_db1_dly[NUM_DIB_CH];   /* delay counts between DB1 messages */

//  *** Function Prototypes ***
void can_init(void);
void can_update(void);
void can_set_rx_obj(
    BYTE  obj,       /* object #, 2..32 */
    WORD   id,       /* message ID,  0x000-0x7FF */
    WORD mask        /* ID mask, 1=must match, 0=skip bit */
    );
void can_send(WORD id);
void can_show_stat(void);
void can_tmr_task(void);
void can_send_db1(BYTE ch);
void can_send_db2(BYTE ch);
void can_send_db3(BYTE ch);
void can_send_db4(BYTE ch);
void can_send_ec1(void);
void can_send_ec2(void);
void can_decode_ds1(void);
void can_clear_ds1(void);
void can_decode_ds2(void);
void can_clear_ds2(void);
void can_decode_nc1(void);
void can_clear_nc1(void);
void can_decode_nc2(void);
void can_clear_nc2(void);
// void can_decode_nc3(void);
//void can_clear_nc3(void);
void can_decode_nc4(void);
void can_decode_nc8(void);




#undef _EXTRN_

