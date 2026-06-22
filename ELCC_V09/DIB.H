
//  *** Global Values ***
//  These values are owned by DIB.C module and
//  are "extern" to other modules.
//
#ifdef DIB_C
  #define  _EXTRN_            // inside UART.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

#define   APP_DIB_BASE   0x1000     // Start of DIB App
#define   APP_DIB_END    0xF7FF     // End of DIB app


// Serial Communication buffers
#define  DIB_TX_SIZ    (64 + 5)
_EXTRN_ BYTE xdata dib_tx_msg[DIB_TX_SIZ];
  #define  TX_STRT_0     0
  #define  TX_TYPE_1     1
  #define  TX_DLEN_2     2
  #define  TX_DATA_3     3

#define  DIB_RX_SIZ     128
_EXTRN_ BYTE xdata dib_rx_msg[DIB_RX_SIZ];
  #define  RX_STRT_0     0
  #define  RX_TYPE_1     1
  #define  RX_DLEN_2     2
  #define  RX_DATA_3     3

#define  DIB_ENQ_05    0x05    // StartByte for Response Messages
#define  DIB_SOH_01    0x01    // StartByte for Command Messages


// Commands Supported by DIB Bootloader and App
#define  DIB_PING_CMD      0x00  // Ping Command
#define  DIB_PONG_RSP      0x01  // Pong Response
#define  DIB_GETID_CMD     0x02  // Get Device ID command
#define  DIB_ID_RSP        0x03  // Device ID Response
#define  DIB_GETSTAT_CMD   0x04  // Generic Get status command
#define  DIB_RESET_CMD     0x06  // Reset device command
#define  DIB_RESET_RSP     0x07  // Reset Ack Response
#define  DIB_GETNAME_CMD   0x08  // Get Name cmd
#define  DIB_GETNAME_RSP   0x09  // Get Name response
#define  DIB_BOOTST_CMD    0x10  // HP Boot Status cmd (same 0x04)
#define  DIB_BOOTST_RSP    0x11  // HP Boot Status Response
#define  DIB_FERASE_CMD    0x12  // Flash Erase commnad
#define  DIB_FERASE_RSP    0x13  // Flash Erase ACK response
#define  DIB_CKCRC_CMD     0x14  // Verify CRC cmd
#define  DIB_CKCRC_RSP     0x15  // Verify CRC response
#define  DIB_FRD_CMD       0x16  // Flash Read command
#define  DIB_FRD_RSP       0x17  // Flash Read Response
#define  DIB_FWR_CMD       0x18  // Flash Write command
#define  DIB_FWR_RSP       0x19  // Flash Write response
#define  DIB_SETCRC_CMD    0x1A  // Set Flash CRC cmd
#define  DIB_SETCRC_RSP    0x1B  // Set Flash CRC rsp
#define  DIB_RUNAPP_CMD    0x1C  // Run App cmd
#define  DIB_RUNAPP_RSP    0x1D  // Run App rsp
#define  DIB_UNLOCK_CMD    0x1E  // Lock/Unlock Flash commands
#define  DIB_UNLOCK_RSP    0x1F  // Lock/Unlock response
#define  DIB_NVRD_CMD      0x20  // NV Read cmd
#define  DIB_NVRD_RSP      0x21  // NV Read response
#define  DIB_NVWR_CMD      0x22  // NV Write cmd
#define  DIB_NVWR_RSP      0x23  // NV Write response
#define  DIB_NVDEF_CMD     0x24  // NV Load Defaults cmd
#define  DIB_NVDEF_RSP     0x25  // NV Load Defaults response
#define  DIB_DIBSTAT_CMD   0x40  // Get HP Status cmd
#define  DIB_DIBSTAT_RSP   0x41  // Get HP Status response

// DIB App Cmds
#define  DIB_DIBSTAT_CMD   0x40  // Get DIB Status cmd
#define  DIB_DIBSTAT_RSP   0x41  // Get DIB Status response
#define  DIB_DIBUPDATE_CMD 0x42  // Set DIB Update cmd
#define  DIB_DIBGETCFG_CMD 0x44  // Get ID cmd
#define  DIB_DIBGETCFG_RSP 0x45  // Get ID response
#define  DIB_DIBSETCFG_CMD 0x46  // Set ID cmd
#define  DIB_DIBSETCFG_RSP 0x47  // Set ID response
#define  DIB_RUNBOOT_CMD   0x48  // Goto BOOT cmd
#define  DIB_RUNBOOT_RSP   0x49  // Goto BOOT rsp
#define  DIB_CLRSTAT_CMD   0x4A  // Clear Status cmd
#define  DIB_CLRSTAT_RSP   0x4B  // Clear Status Rsp

_EXTRN_ BYTE xdata dib_ch;       // currently selected channel for udpate
_EXTRN_ BYTE xdata dib_rx_cnt;   // RX byte counter
_EXTRN_ BYTE xdata dib_rx_size;  // expected size of RX msg
_EXTRN_ bit  dib_rx_rdy;   // 1=message received, ready to process
_EXTRN_ bit  dib_tx_busy;  // 1=char is being sent
_EXTRN_ WORD xdata dib_crc;                 // running CRC for message checks
_EXTRN_ WORD xdata dib_timer;      // decrement every 1msec


_EXTRN_ BYTE xdata dib_cfg_valid;  // True when all devices match configuration
_EXTRN_ BYTE xdata dib_all_clear;  // 1=All Devices are Clear of E-stops and Interlocks


//---- DIB ID Record -------
// holds ID data received from device
typedef  struct {                   //
    WORD device_id;         // Detected Device ID
    WORD serno;             // Device Serial Number
    BYTE ver_major;         // Device Major Version
    BYTE ver_minor;         // Device Minor Version
    BYTE ver_day;           // Device Version Day
    BYTE ver_month;         // Device Version Month
    BYTE ver_year;          // Device Version Year
    BYTE bootmode;          // 0=App, 1=Boot
    BYTE boot_ver_major;    // Device bootload major version
    BYTE boot_ver_minor;    // Device bootload minor version
    BYTE ver_hwcfg;         // Device protocol version for compatibility + (HWCFG << 4)
    char software_name[21]; // Device software Name String
} DIB_ID_REC;


//---- DIB BOOT Record -------
// holds bootloader data received from device
typedef struct {
    // Boot Status
    BYTE flash_stat;        // Boot Loader Flash Status
//    BYTE dipsw;             // dipsw state  (*** Use APPSTAT ***)
    WORD boot_timer;        // Boot Loader Timer
    WORD app_end;           // ending addr of APP
    BYTE app_size;          // App Size (# of 512byte blocks)

    // Verify CRC
    WORD boot_crc;          // Bootloader CRC
    WORD expected_boot_crc; // Expected Bootloader CRC
    WORD app_crc;           // App CRC
    WORD expected_app_crc;  // Expected App CRC

} DIB_BOOTSTAT_REC;

   // Flash Status bits
   #define   BOOT_CRC_OK    0x01  //   1=Boot Loader CRC is OK
   #define   APP_CRC_OK     0x02  //   1=App CRC is OK
   #define   APP_FOUND      0x04  //   1=App found (not erased)
   #define   FLASH_UNLOCK   0x08  //   1=Flash UnLocked

// ----- DIB Status Values ------
//  Holds run-time status data recieved from device
//  and local status values used in managing device
typedef struct {
    // Values from DIB
    BYTE esl_stat;        // Estop & Lock status
    BYTE dio_stat;        // DIO Status
    BYTE state;           // DIB State
    BYTE comm_stat;       // Comm Status
    BYTE error;           // Error Code from device
    BYTE dipsw;           // DIPSW state
    BYTE resv1;           // reserved status values
    BYTE resv2;
    BYTE resv3;
    BYTE aux_sel;         // selects value sent in DB1.7

    // Values To DIB
    BYTE esl_cmd;         // Estop Lock Command
    BYTE dout_cmd;        // DOUT cmd

    // Local Values
    BYTE cpstat;          // CPLD Status
    BYTE cpstat_lst;      // previous CPLD Status
    BYTE cpstat_db;       // cpstat debounce count
    BYTE lnk_st;          // Link Status
    BYTE devst;           // Device State Machine level
    BYTE device_mode;     // 0=unknown, 1=Boot, 2=App
    BYTE intlk_flt;       // 0=Interlock OK, 1=Fault
    BYTE fault_code;      // fault code (0=none)
    WORD fault_val;       // fault value
    BYTE comm_cnt;        // Misc state counter
    BYTE cfg_valid;       // 1=Configuration is valid
    BYTE new_flg;         // 0x1=Part1 CFG has changed, 0x2=Part2 Changed, 0x4=Re-init
//    BYTE loc_lock_enable; // 1=Local Lock Enabled, 0=Disabled
    BYTE rem_lock_enable; // 1=Remote Lock Enabled, 0=Disabled
    BYTE lock_enable;     // 1=Lock Enabled, 0=Disabled (current mode)
    BYTE estop_bypass;    // 1=EStop Bypassed (no local Estop, 0=Enabled (local Estop used)
    BYTE loc_estop;       // 0:No ES, 1:Estop On, 2:Estop Off
    BYTE loc_lock;        // 0:no lock, 1:Lock On, 2:Lock Off, 3:Lock Disabled
    BYTE link;            // 0:no dev, 1:dev init, 2:dev OK, 3:dev fault
    BYTE cfg_cap;         // Configured Capabilites: 0x01 Loc Lock
    BYTE dly_cnt;         // Init startup delay (x16msec)
    BYTE ready;           // 1:Ready for System Run  0:Estop, Lock or fault

}  DIB_STAT_REC;

  // Estop & Lock status bits
  #define  LOOP_LOCK 0x01  //   Bit 0 [0x01] = LOOP_LOCK, state of Lock continuity loop, 0=Loop Open (not connected), 1=Loop Closed (device connected)
  #define  DEV_LOCK  0x02  //   Bit 1 [0x02] = DEV_LOCK, state of System Lock at device, 0=UnLock, 1=Lock
  #define  LOC_LOCK  0x04  //   Bit 2 [0x04] = LOC_LOCK, state of Local Lock from device, 0=UnLock, 1=Lock
  #define  SYS_LOCK  0x08  //   Bit 3 [0x08] = SYS_LOCK, state of System Lock going to device, 0=UnLock, 1=Lock
  #define  LOOP_ES   0x10  //   Bit 4 [0x10] = LOOP_ES, state of ES continuity loop, 0=Loop Open (not connected), 1=Loop closed (device connected)
  #define  DEV_ES    0x20  //   Bit 5 [0x20] = DEV_ES, state of ES at device, 0=Run (relay on), 1=Stop (relay off)
  #define  LOC_ES    0x40  //   Bit 6 [0x40] = LOC_ES, state of Local ES input from device, 0=Run (+24V present), 1=Stop
  #define  SYS_ES    0x80  //   Bit 7 [0x80] = SYS_ES, state of ES output to device, 0=Run (+24V present), 1=Stop


  // DIO Status
  #define  DIN_1    0x01     // Bit 0 [0x01] = DIn 1, 0=Off (high), 1=On (low)
  #define  DIN_2    0x02     // Bit 1 [0x02] = DIn 2, 0=Off (high), 1=On (low)
  #define  DIN_3    0x04     // Bit 2 [0x04] = DIn 3, 0=Off (high), 1=On (low)
  #define  DIN_4    0x08     // Bit 3 [0x08] = DIn 4, 0=Off (high), 1=On (low)
  #define  DOUT_1   0x10     // Bit 4 [0x10] = DOut 1, 0=Off (high), 1=On (low)
  #define  DOUT_2   0x20     // Bit 5 [0x20] = DOut 2, 0=Off (high), 1=On (low)
  #define  DOUT_3   0x40     // Bit 6 [0x40] = DOut 3, 0=Off (high), 1=On (low)
  #define  DOUT_4   0x80     // Bit 7 [0x80] = DOut 4, 0=Off (high), 1=On (low)

  // DIB Reported State
  #define   INIT_ST       0
  #define   NOT_RDY_ST    1
  #define   LOCK_ST       2
  #define   UNLOCK_ST     3
  // states unique to ROB and RBC DIB's
  #define   OVERRIDE_ST   4   // SysLock is OVERRIDEN by toggle Switch
  #define   HP_EN_ST      5   // SysLock is overriden by HP Enable
  #define   LIMIT_ST      6   // SysLock is blocked by Travel Limit condition


#define NUM_DIB_ST   7
_EXTRN_ const char code * code dibst_nam[]
  #ifdef DIB_C
    = {
   "InitSt    ",         /*  0  */
   "NotRdySt  ",         /*  1  */
   "LockSt    ",         /*  2  */
   "UnLockSt  ",         /*  3  */
   "OverrideSt",         /*  4  */
   "HPEnbSt   ",         /*  5  */
   "LimitSt   ",         /*  6  */
   "UnKnownSt ",         /*  7  */
   }
  #endif
;

  // esl_cmd
  #define  ESL_LOCK_CMD     0x01    // 1=Lock, 0=Unlock
  #define  ESL_ESTOP_CMD    0x02    // 1=Stop, 0=Run
  #define  ESL_RUN_CMD      0x04    // 1=RunMode (tight timeout), 0=StandbyMode (loose timeout)
  #define  ESL_LOCK_BYPASS  0x08    // 1=Lock is bypassed, 0=Normal  
  #define  ESL_UPDATE_CMD   0x80    // 1=Update ESL cmd

  // DOUT_CMD
  #define  DOUT_1_CMD       0x01    // 1=DOUT1 On (low), 0=Off
  #define  DOUT_2_CMD       0x02    // 1=DOUT2 On (low), 0=Off
  #define  DOUT_3_CMD       0x04    // 1=DOUT3 On (low), 0=Off
  #define  DOUT_4_CMD       0x08    // 1=DOUT4 On (low), 0=Off
  #define  DOUT_UPDATE_CMD  0x80    // 1=Update DOUT cmd

  // DIB Comm Status
  #define  COMM_OK          0x01    // 1=Comm connection is active
  #define  COMM_ID          0x02    // 1=Device ID Data has been sent
  #define  COMM_CFG         0x04    // 1=DIB CFG data has been sent
  #define  COMM_RUN         0x08    // 1=RUN mode (tight timout), 0=Loose timeout
  #define  COMM_RSV2        0x10
  #define  COMM_RSV1        0x20
  #define  COMM_RST_EVT     0x40    // 1=Reset Occurrred
  #define  COMM_TMOUT_EVT   0x80    // 1=Comm Timeout Event Occurred

  // DIB Error Code
  #define  DIB_NO_ERROR       0      // No Error
  #define  DIB_CFG_CRC_ERR    1      // Config CRC Fault
  #define  DIB_CFG_DEF_ERR    2      // Config Defaults Loaded
  #define  DIB_BADCRC_ERR     3      // Comm CRC error
  #define  DIB_BADCMD_ERR     4      // Comm Bad Command error
  #define  DIB_BADLEN_ERR     5      // Comm Bad Length error
  #define  DIB_FIFO_ERR       6      // Comm FIFO overrun error
  #define  DIB_TMOUT_ERR      7      // Comm Timeout error
  #define  DIB_NRDY_ERR       8      // Not Ready in RUN error
  #define  DIB_ESCAB_ERR      9      // EStop Cable Unplugged
  #define  DIB_LKCAB_ERR     10      // Lock Cable Unplugged
  #define  DIB_ESSTAT_ERR    11      // Sys EStop Status Error
  #define  DIB_LKSTAT_ERR    12      // Sys Lock Status Error
  #define  DIB_CANOVR_ERR    13      // CAN RX overrun error
  #define  DIB_V1LOW_ERR     14      // Voltage #1 Low error (V24)
  #define  DIB_V2LOW_ERR     15      // Voltage #2 Low error (VAMM)


#define NUM_DIB_ERR   16
_EXTRN_ const char code * code diberr_nam[]
  #ifdef DIB_C
    = {
   "No_Err      ",         /*  0  */
   "CFG_CRC_Err ",         /*  1  */
   "CFG_DEF_Err ",         /*  2  */
   "BadCRC_Err  ",         /*  3  */
   "BadCmd_Err  ",         /*  4  */
   "BadLen_Err  ",         /*  5  */
   "FIFO_Err    ",         /*  6  */
   "TimeOut_Err ",         /*  7  */
   "NotRdy_Err  ",         /*  8  */
   "ESCable_Err ",         /*  9  */
   "LKCable_Err ",         /* 10  */
   "ESStat_Err  ",         /* 11  */
   "LKStat_Err  ",         /* 12  */
   "CANovr_Err  ",         /* 13  */
   "V1Low_Err   ",         /* 14  */
   "V2Low_Err   ",         /* 15  */
   "UnKnown_Err ",         /* 16  */
   }
  #endif
;

  // DIB Dipsw
  #define  SW1   0x01           // DIPSW #1
  #define  SW2   0x02           // DIPSW #2
  #define  SW3   0x04           // DIPSW #3
  #define  SW4   0x08           // DIPSW #4 = ON = BOOT Mode on reset

  // cpstat: CPLD Status
  #define  CP_LOC_ST   0x01    // 1=Local ES Relay closed (Run), 0=Open (Stop)
  #define  CP_BYP_ST   0x02    // 1=ES Relay is Bypassed, 0=Not Bypassed (normal)
  #define  CP_ILL_ST   0x04    // 1=Low Interlock, R < 900
  #define  CP_ILH_ST   0x08    // 1=High Interlock, R > 1100
  #define  CP_P_ST     0x10    // 1=+24V Power is present, 0=No device power
  #define  CP_DEV_FLT  0x20    // 1=Device Intlk Fault Exists (this ch), 0=No Device Intlk Fault
  #define  CP_SPR_40   0x40    // spare
  #define  CP_SPR_80   0x80    // spare

  // lnk_st: Link Status
  #define  LK_ACT      0x01    // 1=Link is Active
  #define  LK_STOP     0x02    // 1=Local ESTOP or Local LOCK active
  #define  LK_SPR_04   0x04    // spare
  #define  LK_SPR_08   0x08    // spare
  #define  LK_SPR_10   0x10    // spare
  #define  LK_SPR_20   0x20    // spare
  #define  LK_SPR_40   0x40    // spare
  #define  LK_SPR_80   0x80    // spare

  // Device States
  #define  DEV_NODEVICE_ST   0   // No Device
  #define  DEV_FAULT_ST      1   // Fault state
  #define  DEV_SVC_ST        2   // Service State
  #define  DEV_INIT_ST       3   // Initializing
  #define  DEV_NOTUSED_ST    4   // Device Not Used
//  #define  DEV_STANDBY_ST    5   // Standby   *** No longer used ***
  #define  DEV_NO_LOC_ST     6   // No Local ESTOP or LOCK State
  #define  DEV_LOC_ESTOP_ST  7   // Local E-Stop State
  #define  DEV_ESTOP_CLR_ST  8   // Local E-Stop Clear (no Lock) State
  #define  DEV_LOCK_DIS_ST   9   // Lock Disabled State
  #define  DEV_LOC_LOCK_ST  10   // Local Lock State
  #define  DEV_UNLOCK_ST    11   // Unlocked State
  #define  DEV_UNKNOWN_ST   12   // Bad State

#define NUM_DEVST   12
_EXTRN_ const char code * code devst_nam[]
  #ifdef DIB_C
    = {
   "NoDevSt   ",         /*  0  */
   "FltSt     ",         /*  1  */
   "SvcSt     ",         /*  2  */
   "InitSt    ",         /*  3  */
   "NotUsedSt ",         /*  4  */
   "StdbySt   ",         /*  5  */
   "NoLocSt   ",         /*  6  */
   "EStopSt   ",         /*  7  */
   "ESClrSt   ",         /*  8  */
   "DisableSt ",         /*  9  */
   "LockSt    ",         /* 10  */
   "UnLockSt  ",         /* 11  */
   "??St      ",         /* 12  */
   }
  #endif
;


  // device_mode
  #define  DEV_NONE    0         // No device found
  #define  DEV_BOOT    1         // Boot loader mode
  #define  DEV_APP     2         // App Mode

  // fault_code  (ELCC generated)
  #define  DEV_FLT_NONE        0     // No device fault
  #define  DEV_FLT_STATE       1     // Bad State Error
  #define  DEV_FLT_INTLK       2     // Interlock HW fault
  #define  DEV_FLT_NOCOMM      3     // Comm Fault
  #define  DEV_FLT_BADID       4     // Bad ID fault
  #define  DEV_FLT_ESCAP       5     // Bad ES Cap fault
  #define  DEV_FLT_LKCAP       6     // Bad Lock Cap fault
  #define  DEV_FLT_ESBYP       7     // Invalid ESTOP Bypass
  #define  DEV_FLT_NODEV       8     // Device Not Preset

//  next 13 are DIB reported faults
  #define  DEV_FLT_ERROR          9       // Device Reports Error
  #define  DEV_FLT_CFG_CRC_ERR    9       // (1) Config CRC Fault
  #define  DEV_FLT_CFG_DEF_ERR    10      // (2) Config Defaults Loaded
  #define  DEV_FLT_BADCRC_ERR     11      // (3) Comm CRC error
  #define  DEV_FLT_BADCMD_ERR     12      // (4) Comm Bad Command error
  #define  DEV_FLT_BADLEN_ERR     13      // (5) Comm Bad Length error
  #define  DEV_FLT_FIFO_ERR       14      // (6) Comm FIFO overrun error
  #define  DEV_FLT_TMOUT_ERR      15      // (7) Comm Timeout error
  #define  DEV_FLT_NRDY_ERR       16      // (8) Not Ready in RUN error
  #define  DEV_FLT_ESCAB_ERR      17      // (9) EStop Cable Unplugged
  #define  DEV_FLT_LKCAB_ERR      18      // (10) Lock Cable Unplugged
  #define  DEV_FLT_ESSTAT_ERR     19      // (11) Sys EStop Status Error
  #define  DEV_FLT_LKSTAT_ERR     20      // (12) Sys Lock Status Error
  #define  DEV_FLT_CANOVR_ERR     21      // (13) CAN RX overrun error  (SIM ONLY)
  #define  DEV_FLT_V1LOW_ERR      22      // (14) V1 (DIB Supply) Low
  #define  DEV_FLT_V2LOW_ERR      23      // (15) V2 (Ext supply) Low

  #define  DEV_FLT_UNKNOWN    24     // Unknown Fault


_EXTRN_ const char code * code dev_flt_nam[]
  #ifdef DIB_C
    = {
   "NoFault     ",         /*  0  */
   "BadState    ",         /*  1  */
   "IntlkFault  ",         /*  2  */
   "NoCommFault ",         /*  3  */
   "BadIDFault  ",         /*  4  */
   "ESCAPFault  ",         /*  5  */
   "LKCAPFault  ",         /*  6  */
   "ESBypFault  ",         /*  7  */
   "NoDevFault  ",         /*  8  */

   "CFGCRCFault ",         /*  9  */
   "CFGDEFFault ",         /* 10  */
   "CommCRCFault",         /* 11  */
   "CommCmdFault",         /* 12  */
   "CommLenFault",         /* 13  */
   "CommFIFOFlt ",         /* 14  */
   "CommTmOutFlt",         /* 15  */
   "NotReadyFlt ",         /* 16  */
   "ESCableFlt  ",         /* 17  */
   "LKCableFlt  ",         /* 18  */
   "ESStatFlt   ",         /* 19  */
   "LKStatFlt   ",         /* 20  */
   "CANOVRFlt   ",         /* 21  */
   "V1LowFlt    ",         /* 22  */
   "V2LowFlt    ",         /* 23  */

   "??UnknownFlt",         /* 24  */
   }
  #endif
;

_EXTRN_ xdata BYTE new_dib_stat;  // 1=some DIB status has changed

// ---- Device Configuration Values -----
// Holds capablities and ID values received from device
typedef struct {
    // Values from Device
    WORD id;     // Detected Device ID
    BYTE estop_cap;
    BYTE lock_cap;
    BYTE resv_1;
    BYTE resv_2;
    BYTE resv_3;
    BYTE resv_4;
    char name[21];   // Device Name String

}  DIB_CFG_REC;





//  PORT CONFIG RECORD
//  Hold NV data for current ELCC hard configuration
//  Read from NV at startup
//  Written to NV on change
typedef struct {
    // Values from local config[] - copied at startup
    WORD cfg_id;          // ID for DIB
    BYTE cfg_escap;       // required ESTOP cap
    BYTE cfg_lkcap;       // required Lock Cap
    WORD cfg_rsv1;        // spare
    WORD cfg_rsv2;        // spare
}  DIB_PORT_CFG_REC;
#define  PORT_CFG_SIZE  (sizeof(DIB_PORT_CFG_REC))

// E-Stop Capabilities:
#define  ESCAP_GEN_1         0x01    // Device generates Local ES #1
#define  ESCAP_GEN_2         0x02    // Device generates Local ES #2
#define  ESCAP_GEN_3         0x04    // Device generates Local ES #3
#define  ESCAP_GEN_4         0x08    // Device generates Local ES #4
#define  ESCAP_REQUIRED      0x10    // Device requires System E-Stop
#define  ESCAP_STAT_AVAIL    0x20    // Device provides System E-Stop status
#define  ESCAP_RST_TO_CLR    0x40    // Device requires reset to clear Local E-stop
#define  ESCAP_RSV_7         0x80    // Reserved

// Lock Capabilities:
#define  LKCAP_GEN           0x01    // Device can generate Local Lock
#define  LKCAP_REQUIRED      0x02    // Device requires System Lock
#define  LKCAP_STAT_AVAIL    0x04    // Device provides System Lock status
#define  LKCAP_RST_TO_CLR    0x08    // Device requires reset to clear Local Lock
#define  LKCAP_RSV_4         0x10    // Reserved
#define  LKCAP_RSV_5         0x20    // Reserved
#define  LKCAP_RSV_6         0x40    // Reserved
#define  LKCAP_RSV_7         0x80    // Reserved




#define  NUM_DIB_CH   16
_EXTRN_ xdata DIB_CFG_REC   dib_cfg[NUM_DIB_CH];
_EXTRN_ xdata DIB_STAT_REC  dib_stat[NUM_DIB_CH];
_EXTRN_ xdata DIB_BOOTSTAT_REC  dib_bootstat[NUM_DIB_CH];
_EXTRN_ xdata DIB_ID_REC  dib_id[NUM_DIB_CH];
_EXTRN_ xdata DIB_PORT_CFG_REC   dib_port_cfg[NUM_DIB_CH];

_EXTRN_ xdata BYTE dib_pwr_enb;    // current Power status (1=On)
_EXTRN_ xdata BYTE dib_pwr_ok;     // 1=Power Status is OK
_EXTRN_ xdata BYTE dib_intlk_cnt;  // Power Delay counter


// Initialization startup delay (x16msec)
// Stagger init for each channel..
_EXTRN_ xdata BYTE dib_init_dly[NUM_DIB_CH]
  #ifdef DIB_C
    = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150}
  #endif
;

//  *** Function Prototypes ***
void dib_init(void);
void dib_update(void);
void dib_set_st(BYTE ch, BYTE new_state);
void dib_shw_st(BYTE ch);
void dib_set_flt(BYTE ch, BYTE new_fault, int fault_val);
void dib_shw_flt(BYTE ch);

char dib_tx(char c);
int dib_do_cmd(BYTE dib_cmd, BYTE siz, WORD tmout);
  #define  DIB_OK              0   // OK command was successful
  #define  DIB_RX_TMOUT       -1   // Timeout waiting for response
  #define  DIB_BAD_CRC        -2   // Bad CRC in response
  #define  DIB_BAD_RSP        -3   // Bad Response message (various issues)

BYTE dib_cpld_io(BYTE ch, BYTE enb);
  // Enable Bits
//  #define  CP_STP_LED  0x08
//  #define  CP_LNK_LED  0x04
// swap LEDS (schematic is wrong)
  #define  CP_LNK_LED  0x08
  #define  CP_STP_LED  0x04
  #define  CP_COM_ENB  0x02
  #define  CP_WR_ENB   0x01

void dib_calc_crc(BYTE val);
void dib_shw_rsp(void);
void dib_shw_cmd(void);
void dib_shw_cpstat(BYTE ch, BYTE prtmsk);
void dib_set_pwr(BYTE on);
BYTE dib_get_id(BYTE ch);
void dib_clr_id(BYTE ch);
void dib_shw_id(BYTE ch);
void dib_shw_deviceid(BYTE ch);
void dib_get_sw_name(BYTE ch);
//BYTE dib_get_stat(BYTE ch);
BYTE dib_get_appstat(BYTE ch);
BYTE dib_get_bootstat(BYTE ch);
BYTE dib_set_update(BYTE ch, BYTE esl_cmd, BYTE dout_cmd);
BYTE dib_rx_stat(BYTE ch);
void dib_shw_stat(BYTE ch, BYTE ll);
void dib_shw_flash_stat(BYTE ch);
void dib_shw_dipsw(BYTE ch);
void dib_shw_lock(BYTE ch);
void dib_shw_app_siz(BYTE ch);
void dib_shw_app_end(BYTE ch);
void dib_shw_sys_es(BYTE ch);
void dib_shw_loc_es(BYTE ch);
void dib_shw_dev_es(BYTE ch);
void dib_shw_loop_es(BYTE ch);
void dib_shw_sys_lock(BYTE ch);
void dib_shw_loc_lock(BYTE ch);
void dib_shw_dev_lock(BYTE ch);
void dib_shw_loop_lock(BYTE ch);
void dib_shw_dout(BYTE ch, BYTE io_ch);
void dib_shw_din(BYTE ch, BYTE io_ch);
void dib_shw_tmout(BYTE ch);
void dib_shw_rst(BYTE ch);
void dib_shw_rsv1(BYTE ch);
void dib_shw_rsv2(BYTE ch);
void dib_shw_run(BYTE ch);
void dib_shw_commcfg(BYTE ch);
void dib_shw_commid(BYTE ch);
void dib_shw_commok(BYTE ch);
void dib_shw_state(BYTE ch);
void dib_shw_err(BYTE ch);
void dib_shw_eslcmd(BYTE ch);
void shw_ok(BYTE ok);


void dib_set_mode(BYTE ch, BYTE new_mode);
void dib_shw_mode(BYTE ch);
BYTE dib_get_config(BYTE ch);
void dib_shw_config(BYTE ch);
void dib_clr_config(BYTE ch);
void dib_clr_boot_stat(BYTE ch);
void dib_clr_app_stat(BYTE ch);
BYTE dib_clrdev_cmd(void);
void dib_shw_ch(BYTE ch);


#if 0
void dib_set_type(BYTE new_type);
void dib_shw_type(void);
void dib_shw_flash_stat(void);
void dib_shw_lock(void);
void dib_set_unlock(BYTE unlock);
void dib_goto_boot(void);
void dib_goto_app(void);
void dib_erase_flash(void);
void dib_reset_device(void);
void dib_chk_crc(void);
void dib_shw_crc(void);
void dib_set_crc(BYTE sel);
void dib_write_flash(WORD addr, BYTE num, BYTE buf[]);
void dib_read_flash(WORD addr, BYTE num, BYTE buf[]);
BYTE dib_get_nv(BYTE addr, BYTE sel, BYTE num, int nv_data[]);
BYTE dib_set_nv(BYTE addr, BYTE num, int nv_data[]);
BYTE dib_nv_default(void);

//BYTE dib_set_nv_byte(BYTE addr, BYTE* nv_data, BYTE numBytes);
BYTE dib_set_config(void);
void dib_cfg_enter(void);
void dib_shw_cmd(void);
#endif
void dib_set_esl_cmd(BYTE ch, BYTE esl_cmd);
void dib_clear_all(void);
void dib_cfg_init(void);
void dib_set_dout(BYTE ch, BYTE sel, BYTE on, BYTE tim);
void dib_set_enables(WORD enb);
void dib_shw_cfg_1(BYTE ch);
void dib_shw_cfg_2(BYTE ch);
BYTE dib_lock_enable_set(BYTE ch, BYTE bp);
void shw_dib_lock_enable(BYTE ch);
void dib_shw_rdy(BYTE ch);
void dib_chk_run_st(void);


#undef _EXTRN_
