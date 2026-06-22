/*
|===========================================================
|  ELCS_CFG.H   -   Config Parameter Defines
|===========================================================
*/


// *** Global Values ***
// Values defined here are owned by CFG.C module and
// are "extern" to other modules.
//
#ifdef  CFG_C
  #define   _EXTRN_          // inside CFG.C
#else
  #define   _EXTRN_  extern  // all other modules
#endif

#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define BYTE_DEF
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif


//
//  Define an array in CODE space, starting at loc. 0xFE00.
//  This is the last available FLASH 512 byte block available,
//  which is used here for nv data.
//
//  Note: Last usable CODE memory is 0xFDFF.
//
//  It can then be read as a simple array:
//     val = cfg_dat_rd[i];
//  or written
//     cfg_dat_wr[i] = val;
//
//  Note special bits in PSCTL reg must be enabled for
//  access to be allowed.  When enabled, reads
//  are from CODE memory.  When enabled writes are to
//  XDATA memory.
//
//  NOTE:  Future version should be able to use one of the BANKS for NV storage.
//
//  Values can be READ from this sector by WORDS
#define  cfg_dat_rd ((int code *) 0xFE00)
//  Values can be WRITTEN to this sector (PSWE=1) (one byte at a time!)
#define  cfg_dat_wr ((BYTE xdata *) 0xFE00)


//  config[] array holds parameter values which are
//  accessed by various program routines at run time.
//  They are initialized to the values stored in FLASH and
//  can be updated using enter_config() routines.
//
#define  CONFIG_SIZE   128   // use only first half of 512 byte block
_EXTRN_  int xdata config[CONFIG_SIZE];

// Define locations of CONFIG[] array


//*** Debug Configuration ***
#define  CFG_DB_RATE            0     /* debug screen refresh rate */
#define  CFG_DB_TERM_TYPE       1     /* debug screen type (0=TV920, 1=ANSI) */
#define  CFG_DB_PRT             2     /* debug printout enable flags */
  #define  DBPRT_RSP_01       0x01      /* 1=show raw response data */
  #define  DBPRT_CMD_02       0x02      /* 1=show raw CMD data */
  #define  DBPRT_DAT_04       0x04      /* 1=show extra cmd DATA */
  #define  DBPRT_NEW_08       0x08      /* 1=show any new status changes */
  #define  DBPRT_RAWCAN_10    0x10      /* 1=show raw CAN msgs */
  #define  DBPRT_FLT_20       0x20      /* 1=show Fault info */
  #define  DBPRT_DIB_40       0x40      /* 1=show Minimum DIB Status */
  #define  DBPRT_COMM_80      0x80      /* 1=show DIB COMM status */
  #define  DBPRT_NC8_100    0x0100      /* 1=show NC8 data */
#define  CFG_EC1_TIM            3     /* How often to send EC1 (msec) */
#define  CFG_EC2_TIM            4     /* How often to send EC2 (msec) */
#define  CFG_DB1_TIM            5     /* How often to send DB1 (msec) */
#define  CFG_CAN_DS1_RX_TMOUT   6     /* DS1 timeout (msec) */
#define  CFG_CAN_NC1_RX_TMOUT   7     /* NC1 timeout (msec) */
//#define  CFG_CAN_NC3_RX_TMOUT   8     /* NC3 timeout (msec) */
//                              9        spare


// **** DIB Management Items ****
#define  CFG_BAUD_DIV          10     /* DIB Baud Divisor */
#define  CFG_RX_TMOUT          11     /* RX timeout (msec) */
#define  CFG_ID_DLY            12     /* Delay between ID reads (msec) */
#define  CFG_BOOT_DLY          13     /* Delay between Status reads in Boot mode (msec) */
#define  CFG_APP_DLY           14     /* Delay between Status reads in APP mode (msec) */
#define  CFG_APP_RUN_DLY       15     /* Delay between RUN mode Updates (msec) */

#define  CFG_CAN_DB1_DLY       16     /* Delay between DB1 CAN msgs (msec)(255max) */
#define  CFG_CPST_DB           17     /* CPSTAT debounce count (msec) */
//                             18        spare
//                             19        spare

//                             20    

#define  CFG_TDS_LOCK_TMOUT    21     /* TDS lock Timeout (msec) */
//                             22        spare
//                             23        spare
//                             24        spare
//                             25        spare
//                             26        spare
//                             27        spare
//                    ....
//                             59        spare


// *** DIB Configuration Items ***
#define  CFG_DIB_BASE          60
  #define  CFG_DIB_ID             0
  #define  CFG_DIB_CAP            1
  #define  CFG_DIB_RSV1           2
  #define  CFG_DIB_RSV2           3

  #define  CFG_DIB_NUM            4   // Number of CFG items for each DIB

#define  CFG_DIB_1_ID          60     /* ID for DIB */
#define  CFG_DIB_1_CAP         61     /* Capabilites */
#define  CFG_DIB_1_RSV1        62     /* Reserved */
#define  CFG_DIB_1_RSV2        63     /* Reserved */

#define  CFG_DIB_2_ID          64     /* ID for DIB */
#define  CFG_DIB_2_CAP         65     /* Capabilites */
#define  CFG_DIB_2_RSV1        66     /* Reserved */
#define  CFG_DIB_2_RSV2        67     /* Reserved */

#define  CFG_DIB_3_ID          68     /* ID for DIB */
#define  CFG_DIB_3_CAP         69     /* Capabilites */
#define  CFG_DIB_3_RSV1        70     /* Reserved */
#define  CFG_DIB_3_RSV2        71     /* Reserved */

#define  CFG_DIB_4_ID          72     /* ID for DIB */
#define  CFG_DIB_4_CAP         73     /* Capabilites */
#define  CFG_DIB_4_RSV1        74     /* Reserved */
#define  CFG_DIB_4_RSV2        75     /* Reserved */

#define  CFG_DIB_5_ID          76     /* ID for DIB */
#define  CFG_DIB_5_CAP         77     /* Capabilites */
#define  CFG_DIB_5_RSV1        78     /* Reserved */
#define  CFG_DIB_5_RSV2        79     /* Reserved */

#define  CFG_DIB_6_ID          80     /* ID for DIB */
#define  CFG_DIB_6_CAP         81     /* Capabilites */
#define  CFG_DIB_6_RSV1        82     /* Reserved */
#define  CFG_DIB_6_RSV2        83     /* Reserved */

#define  CFG_DIB_7_ID          84     /* ID for DIB */
#define  CFG_DIB_7_CAP         85     /* Capabilites */
#define  CFG_DIB_7_RSV1        86     /* Reserved */
#define  CFG_DIB_7_RSV2        87     /* Reserved */

#define  CFG_DIB_8_ID          88     /* ID for DIB */
#define  CFG_DIB_8_CAP         89     /* Capabilites */
#define  CFG_DIB_8_RSV1        90     /* Reserved */
#define  CFG_DIB_8_RSV2        91     /* Reserved */

#define  CFG_DIB_9_ID          92     /* ID for DIB */
#define  CFG_DIB_9_CAP         93     /* Capabilites */
#define  CFG_DIB_9_RSV1        94     /* Reserved */
#define  CFG_DIB_9_RSV2        95     /* Reserved */

#define  CFG_DIB_10_ID         96     /* ID for DIB */
#define  CFG_DIB_10_CAP        97     /* Capabilites */
#define  CFG_DIB_10_RSV1       98     /* Reserved */
#define  CFG_DIB_10_RSV2       99     /* Reserved */

#define  CFG_DIB_11_ID        100     /* ID for DIB */
#define  CFG_DIB_11_CAP       101     /* Capabilites */
#define  CFG_DIB_11_RSV1      102     /* Reserved */
#define  CFG_DIB_11_RSV2      103     /* Reserved */

#define  CFG_DIB_12_ID        104     /* ID for DIB */
#define  CFG_DIB_12_CAP       105     /* Capabilites */
#define  CFG_DIB_12_RSV1      106     /* Reserved */
#define  CFG_DIB_12_RSV2      107     /* Reserved */

#define  CFG_DIB_13_ID        108     /* ID for DIB */
#define  CFG_DIB_13_CAP       109     /* Capabilites */
#define  CFG_DIB_13_RSV1      110     /* Reserved */
#define  CFG_DIB_13_RSV2      111     /* Reserved */

#define  CFG_DIB_14_ID        112     /* ID for DIB */
#define  CFG_DIB_14_CAP       113     /* Capabilites */
#define  CFG_DIB_14_RSV1      114     /* Reserved */
#define  CFG_DIB_14_RSV2      115     /* Reserved */

#define  CFG_DIB_15_ID        116     /* ID for DIB */
#define  CFG_DIB_15_CAP       117     /* Capabilites */
#define  CFG_DIB_15_RSV1      118     /* Reserved */
#define  CFG_DIB_15_RSV2      119     /* Reserved */

#define  CFG_DIB_16_ID        120     /* ID for DIB */
#define  CFG_DIB_16_CAP       121     /* Capabilites */
#define  CFG_DIB_16_RSV1      122     /* Reserved */
#define  CFG_DIB_16_RSV2      123     /* Reserved */


//                            124
//                            125

// **** ELCS Configuration ****
#define   CFG_VERS            126     // CFG Default Version #
#define   CFG_SERNO           127     // Unit Serial Number




typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE   cfg_addr;    /* config[] addr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex byte (%02X) */
                        /* 3=hex word (%04X) */
    BYTE   action;      /* update action code */
} CFG_DEF;



/*
|-----------------------------------------------------
|  Each config parameter has these values:
|
|  typedef  struct {
|      char   desc[50];       prompt string
|      BYTE   size;           # of bytes:  1 or 2
|      BYTE   ee_addr;        EEPROM addr
|      int    min_data;       low limit
|      int    max_data;       high limit
|      BYTE   disp_format;    0=unsigned decimal (%6u)
|                             1=signed decimal (% 6d)
|                             2=hex byte (%02X)
|                             3=hex word (%04X)
|      BYTE   action;         update action code
|                                0=none
|                                1=set GG_ART
|  } CFG_DEF;
|
|-----------------------------------------------------
*/

_EXTRN_ CFG_DEF code cfg[]
    #ifdef CFG_C
    = {


   "TDS Lock Timeout..........................(mS)",
   CFG_TDS_LOCK_TMOUT,        /* config addr */
   0,                         /* min data */
   1000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "CAN EC1 TX Rate...........................(mS)",
   CFG_EC1_TIM,               /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "CAN EC2 TX Rate...........................(mS)",
   CFG_EC2_TIM,               /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "CAN DB1 TX Rate........................(x16mS)",
   CFG_DB1_TIM,               /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "CAN DB1 TX Delay..........................(mS)",
   CFG_CAN_DB1_DLY,           /* config addr */
   0,                         /* min data */
   255,                        /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */



   "CAN DS1 Timeout...........................(mS)",
   CFG_CAN_DS1_RX_TMOUT,      /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "CAN NC1 Timeout...........................(mS)",
   CFG_CAN_NC1_RX_TMOUT,      /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

#if 0 // not used
   "CAN NC3 Timeout...........................(mS)",
   CFG_CAN_NC3_RX_TMOUT,      /* config addr */
   0,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */
#endif

   "DIB Device Baud Divisor................(256-N)",
   CFG_BAUD_DIV,              /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB Run Poll Period.....................(msec)",
   CFG_APP_RUN_DLY,           /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB ID Poll Period......................(msec)",
   CFG_ID_DLY,                /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB BOOT Status Poll Period.............(msec)",
   CFG_BOOT_DLY,              /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB APP Status Poll Period..............(msec)",
   CFG_APP_DLY,               /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB RX Timeout..........................(msec)",
   CFG_RX_TMOUT,              /* config addr */
   1,                         /* min data */
   5000,                      /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "DIB CPSTAT Debounce.................(readings)",
   CFG_CPST_DB,               /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "Debug Print Enable Flags................(bits)",
   CFG_DB_PRT,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   2,                         /* disp format: hex byte */
   0,                         /* update action: none */

   "Debug Terminal Type..........(0=TV920, 1=VT52)",
   CFG_DB_TERM_TYPE,          /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */

   "Debug Refresh Rate...................(x25msec)",
   CFG_DB_RATE,               /* config addr */
   1,                         /* min data */
   100,                       /* max data */
   0,                         /* disp format: unsigned decimal */
   0,                         /* update action: none */


    }
    #endif
    ;


/* total number of config parameters */
_EXTRN_ const BYTE code NUM_CFG_DEF
   #ifdef CFG_C
   = sizeof(cfg)/
     sizeof(cfg[0])
   #endif
   ;


/*
|   Array of default values for CONFIG[]
|
|   This values are to be loaded into the config[] array once
|   when system is first initialized.
|
|   Unused locations are 0xFFFF to avoid extra FLASH writes.
*/
_EXTRN_ const int code cfg_def[CONFIG_SIZE]
    #ifdef CFG_C
     = {


/*  CFG_DB_RATE            0  */     20,     /* debug screen refresh rate */
/*  CFG_DB_TERM_TYPE       1  */      1,     /* 0=VT920 (XTALK), 1=ANSI debug terminal */
/*  CFG_DB_PRT             2  */   0x40,     /* debug printout enable flags */

/*  CFG_EC1_TIM            3  */     50,     /* How often to send EC1 (msec) */
/*  CFG_EC2_TIM            4  */   1000,     /* How often to send EC2 (msec) */
/*  CFG_DB1_TIM            5  */     20,     /* How often to send DB1 (x16 msec) */
/*  CFG_CAN_DS1_RX_TMOUT   6  */   2000,     /* DS1 timeout (msec) */
/*  CFG_CAN_NC1_RX_TMOUT   7  */   1000,     /* NC1 timeout (msec) */
/*  CFG_CAN_NC3_RX_TMOUT   8  */      0,     /* NC3 timeout (msec) */
/*                         9  */      0,      /* */

/*  CFG_BAUD_DIV          10  */     24,     /* Device Comm Baud Rate Divisor */
/*  CFG_RX_TMOUT          11  */     20,     /* RX timeout (msec) */
/*  CFG_ID_DLY            12  */   1000,     /* Delay between status reads (msec) */
/*  CFG_BOOT_DLY          13  */    500,     /* Delay between Status reads in Boot mode (msec) */
/*  CFG_APP_DLY           14  */    500,     /* Delay between Status reads in APP mode (msec) */
/*  CFG_APP_RUN_DLY       15  */     50,     /* Delay between RUN mode Updates (msec) */
/*  CFG_CAN_DB1_DLY       16  */      0,      /* Delay between DB1 CAN msgs (msec)(255max) */
/*  CFG_CPST_DB           17  */      0,      /* CPSTAT debounce count (readings ~16mS) */

/*                        18  */      0,      /* */
/*                        19  */      0,      /* */

/*                        20  */      0,      /* */
/*  CFG_TDS_LOCK_TMOUT    21  */    500,      /* TDS lock Timeout (msec) */
/*                        22  */      0,      /* */
/*                        23  */      0,      /* */
/*                        24  */      0,      /* */
/*                        25  */      0,      /* */
/*                        26  */      0,      /* */
/*                        27  */      0,      /* */
/*                        28  */      0,      /* */
/*                        29  */      0,      /* */

/*                        30  */      0,      /* */
/*                        31  */      0,      /* */
/*                        32  */      0,      /* */
/*                        33  */      0,      /* */
/*                        34  */      0,      /* */
/*                        35  */      0,      /* */
/*                        36  */      0,      /* */
/*                        37  */      0,      /* */
/*                        38  */      0,      /* */
/*                        39  */      0,      /* */

/*                        40  */      0,      /* */
/*                        41  */      0,      /* */
/*                        42  */      0,      /* */
/*                        43  */      0,      /* */
/*                        44  */      0,      /* */
/*                        45  */      0,      /* */
/*                        46  */      0,      /* */
/*                        47  */      0,      /* */
/*                        48  */      0,      /* */
/*                        49  */      0,      /* */

/*                        50  */      0,      /* */
/*                        51  */      0,      /* */
/*                        52  */      0,      /* */
/*                        53  */      0,      /* */
/*                        54  */      0,      /* */
/*                        55  */      0,      /* */
/*                        56  */      0,      /* */
/*                        57  */      0,      /* */
/*                        58  */      0,      /* */
/*                        59  */      0,      /* */


/*  CFG_DIB_1_ID          60  */      0,      /* Required ID for DIB */
/*  CFG_DIB_1_CAP         61  */      0,      /* Required Capabilites */
/*  CFG_DIB_1_RSV1        62  */      0,      /* Spare */
/*  CFG_DIB_1_RSV2        63  */      0,      /* Spare */

/*  CFG_DIB_2_ID          64  */      0,      /* Required ID for DIB */
/*  CFG_DIB_2_CAP         65  */      0,      /* Required Capabilites */
/*  CFG_DIB_2_RSV1        66  */      0,      /* Spare */
/*  CFG_DIB_2_RSV2        67  */      0,      /* Spare */

/*  CFG_DIB_3_ID          68  */      0,      /* Required ID for DIB */
/*  CFG_DIB_3_CAP         69  */      0,      /* Required Capabilites */
/*  CFG_DIB_3_RSV1        70  */      0,      /* Spare */
/*  CFG_DIB_3_RSV2        71  */      0,      /* Spare */

/*  CFG_DIB_4_ID          72  */      0,      /* Required ID for DIB */
/*  CFG_DIB_4_CAP         73  */      0,      /* Required Capabilites */
/*  CFG_DIB_4_RSV1        74  */      0,      /* Spare */
/*  CFG_DIB_4_RSV2        75  */      0,      /* Spare */

/*  CFG_DIB_5_ID          76  */      0,      /* Required ID for DIB */
/*  CFG_DIB_5_CAP         77  */      0,      /* Required Capabilites */
/*  CFG_DIB_5_RSV1        78  */      0,      /* Spare */
/*  CFG_DIB_5_RSV2        79  */      0,      /* Spare */

/*  CFG_DIB_6_ID          80  */      0,      /* Required ID for DIB */
/*  CFG_DIB_6_CAP         81  */      0,      /* Required Capabilites */
/*  CFG_DIB_6_RSV1        82  */      0,      /* Spare */
/*  CFG_DIB_6_RSV2        83  */      0,      /* Spare */

/*  CFG_DIB_7_ID          84  */      0,      /* Required ID for DIB */
/*  CFG_DIB_7_CAP         85  */      0,      /* Required Capabilites */
/*  CFG_DIB_7_RSV1        86  */      0,      /* Spare */
/*  CFG_DIB_7_RSV2        87  */      0,      /* Spare */

/*  CFG_DIB_8_ID          88  */      0,      /* Required ID for DIB */
/*  CFG_DIB_8_CAP         89  */      0,      /* Required Capabilites */
/*  CFG_DIB_8_RSV1        90  */      0,      /* Spare */
/*  CFG_DIB_8_RSV2        91  */      0,      /* Spare */

/*  CFG_DIB_9_ID          92  */      0,      /* Required ID for DIB */
/*  CFG_DIB_9_CAP         93  */      0,      /* Required Capabilites */
/*  CFG_DIB_9_RSV1        94  */      0,      /* Spare */
/*  CFG_DIB_9_RSV2        95  */      0,      /* Spare */

/*  CFG_DIB_10_ID         96  */      0,      /* Required ID for DIB */
/*  CFG_DIB_10_CAP        97  */      0,      /* Required Capabilites */
/*  CFG_DIB_10_RSV1       98  */      0,      /* Spare */
/*  CFG_DIB_10_RSV2       99  */      0,      /* Spare */

/*  CFG_DIB_11_ID        100  */      0,      /* Required ID for DIB */
/*  CFG_DIB_11_CAP       101  */      0,      /* Required Capabilites */
/*  CFG_DIB_11_RSV1      102  */      0,      /* Spare */
/*  CFG_DIB_11_RSV2      103  */      0,      /* Spare */

/*  CFG_DIB_12_ID        104  */      0,      /* Required ID for DIB */
/*  CFG_DIB_12_CAP       105  */      0,      /* Required Capabilites */
/*  CFG_DIB_12_RSV1      106  */      0,      /* Spare */
/*  CFG_DIB_12_RSV2      107  */      0,      /* Spare */

/*  CFG_DIB_13_ID        108  */      0,      /* Required ID for DIB */
/*  CFG_DIB_13_CAP       109  */      0,      /* Required Capabilites */
/*  CFG_DIB_13_RSV1      110  */      0,      /* Spare */
/*  CFG_DIB_13_RSV2      111  */      0,      /* Spare */

/*  CFG_DIB_14_ID        112  */      0,      /* Required ID for DIB */
/*  CFG_DIB_14_CAP       113  */      0,      /* Required Capabilites */
/*  CFG_DIB_14_RSV1      114  */      0,      /* Spare */
/*  CFG_DIB_14_RSV2      115  */      0,      /* Spare */

/*  CFG_DIB_15_ID        116  */      0,      /* Required ID for DIB */
/*  CFG_DIB_15_CAP       117  */      0,      /* Required Capabilites */
/*  CFG_DIB_15_RSV1      118  */      0,      /* Spare */
/*  CFG_DIB_15_RSV2      119  */      0,      /* Spare */

/*  CFG_DIB_16_ID        120  */      0,      /* Required ID for DIB */
/*  CFG_DIB_16_CAP       121  */      0,      /* Required Capabilites */
/*  CFG_DIB_16_RSV1      122  */      0,      /* Spare */
/*  CFG_DIB_16_RSV2      123  */      0,      /* Spare */


/*                       124  */      0,      /* */
/*                       125  */      0,      /* */

/*  CFG_VERS             126   */     1,      // CFG Default Version #
/*  CFG_SERNO            127   */     0       /* Serno */

}
#endif
;


/********************* DEVICE CONFIGURATION MENUS **************************/

typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE   cfg_addr;    /* config[] addr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex LOW byte (%02X) */
                        /* 3=hex HIGH byte (%02X) */
                        /* 4=hex word (%04X) */
    BYTE   action;      /* update action code */
} CFG_DEV_DEF;


_EXTRN_ CFG_DEV_DEF code dev_cfg[]
    #ifdef CFG_C
    = {

   {
     "Device ID............................(0-65535)",
     CFG_DIB_ID,                /* config addr */
     0,                         /* min data */
     65535,                     /* max data */
     0,                         /* disp format: unsigned decimal */
     0                          /* update action: none */
   },

   {
     "Device ESTOP Capabilities...............(bits)",
     CFG_DIB_CAP,               /* config addr */
     0,                         /* min data */
     255,                       /* max data */
     2,                         /* disp format: hex LOW byte */
     0                          /* update action: none */
   },

   {
     "Device LOCK Capabilities................(bits)",
     CFG_DIB_CAP,               /* config addr */
     0,                         /* min data */
     255,                       /* max data */
     3,                         /* disp format: hex HIGH byte */
     0                          /* update action: none */
   },

   {
     "Device Reserve Config 1.................(bits)",
     CFG_DIB_RSV1,              /* config addr */
     0,                         /* min data */
     65535,                     /* max data */
     4,                         /* disp format: hex word */
     0                          /* update action: none */
   },

   {
     "Device Reserve Config 2.................(bits)",
     CFG_DIB_RSV2,              /* config addr */
     0,                         /* min data */
     65535,                     /* max data */
     4,                         /* disp format: hex word */
     0                          /* update action: none */
   },


    }
    #endif
    ;



/* total number of config parameters */
_EXTRN_ const BYTE code NUM_CFG_DEV_DEF
   #ifdef CFG_C
   = sizeof(dev_cfg)/
     sizeof(dev_cfg[0])
   #endif
   ;



// *** function prototypes ***
void cfg_enter(void);
void cfg_util(void);
void cfg_save(void);
void cfg_init(void);
void cfg_load_def(void);
void cfg_dev_enter(void);
void cfg_set_dib_1(BYTE ch, WORD id, WORD cap);
void cfg_set_dib_2(BYTE ch, WORD r1, WORD r2);



#undef  _EXTRN_

/* end CFG.H */
