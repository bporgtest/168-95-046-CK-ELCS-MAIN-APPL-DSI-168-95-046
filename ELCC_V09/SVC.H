//
// SVC.H
//

//  *** Global Values ***
//  These values are owned by SVC.C module and
//  are "extern" to other modules.
//
#ifdef SVC_C
  #define  _EXTRN_            // inside SVC.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif


_EXTRN_ BYTE xdata sys_svc_mode;
_EXTRN_ BYTE xdata dib_svc_ch;


// Hold config for device in service mode
_EXTRN_ xdata DIB_CFG_REC   svc_cfg;



//
// Define locations of DIB CONFIG[] array
//
// Note: DIB config values can be accessed directly by location
//       using NV Read/Write routines -OR- with Get/Set cfg
//       command.
//

// ID Configuration Block
#define   CFG_ID_BLOCK              0   // Start of ID Block
#define   CFG_DEV_ID                0   // Device ID
#define   CFG_CAPABILITIES          1   // E-Stop Capabilites
#define   CFG_ID_RESV1              2   // Spare ID
#define   CFG_ID_RESV2              3   // Spare ID
#define   CFG_DEV_NAM               4   // Device Name String [0][1]
#define   CFG_DEV_NAM_2             5   // [2][3]
#define   CFG_DEV_NAM_4             6   // [4][5]
#define   CFG_DEV_NAM_6             7   // [6][7]
#define   CFG_DEV_NAM_8             8   // [8][9]
#define   CFG_DEV_NAM_10            9   // [10][11]
#define   CFG_DEV_NAM_12           10   // [12][13]
#define   CFG_DEV_NAM_14           11   // [14][15]
#define   CFG_DEV_NAM_16           12   // [16][17]
#define   CFG_DEV_NAM_18           13   // [18][19]
#define   CFG_ID_CRC               14   // CRC for ID Block

#define   CFG_COMM_TMOUT           15   // Comm Timeout (msec)

/* rest are spare till end */


#define   CFG_VERS                126   // CFG Default Version # 
#define   CFG_SERNO               127   // Unit Serial Number 





typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE  *ram_addr;    /* local RAM ptr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex byte (%02X) */
                        /* 3=hex word (%04X) */
    BYTE   action;      /* update action code */
} DIB_CFG_DEF;


#define  FMT_UD6     0    /* 0=unsigned decimal (%6u) */
#define  FMT_SD6     1    /* 1=signed decimal (% 6d) */
#define  FMT_H2      2    /* 2=hex byte (%02X) */
#define  FMT_H4      3    /* 3=hex word (%04X) */
#define  FMT_S20     4    /* 4=String (%20.20S) */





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

_EXTRN_ DIB_CFG_DEF code dib_cfg_menu[]
    #ifdef SVC_C
    = {

   "Device ID............................(val)",
   &svc_cfg.id,               /* ram addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_UD6,                   /* disp format: unsigned decimal */
   1,                         /* update action: send cfg */

   "ID....................(string)",
   &svc_cfg.name,             /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_S20,                   /* disp format: String 20 */
   1,                         /* update action: send cfg */

   "E-Stop Capabilities.............(bit mask)",
   &svc_cfg.estop_cap,     /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: Hex Byte */
   1,                         /* update action: send cfg */

   "Lock Capabilities...............(bit mask)",
   &svc_cfg.lock_cap,      /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: Hex Byte */
   1,                         /* update action: send cfg */

   "CFG Reserved Byte 1..................(Hex)",
   &svc_cfg.resv_1,        /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: unsigned decimal */
   1,                         /* update action: send cfg */

   "CFG Reserved Byte 2..................(Hex)",
   &svc_cfg.resv_2,        /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: unsigned decimal */
   1,                         /* update action: send cfg */

   "CFG Reserved Byte 3..................(Hex)",
   &svc_cfg.resv_3,        /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: unsigned decimal */
   1,                         /* update action: send cfg */

   "CFG Reserved Byte 4..................(Hex)",
   &svc_cfg.resv_4,        /* config addr */
   0,                         /* min data */
   65535,                     /* max data */
   FMT_H2,                    /* disp format: unsigned decimal */
   1,                         /* update action: send cfg */


    }
    #endif
    ;


/* total number of config parameters */
_EXTRN_ const BYTE code NUM_DIB_CFG
   #ifdef SVC_C
   = sizeof(dib_cfg_menu)/
     sizeof(dib_cfg_menu[0])
   #endif
   ;




// Prototypes
void svc_update(void);
svc_shw_menu(void);
BYTE svc_do_cmd(char cmd);
BYTE chk_boot_mode(void);
BYTE chk_app_mode(void);
BYTE chk_unlock(void);
void auto_flash_load(void);
void dib_hex_load(void);
BYTE hexbyte(void);
BYTE hexnib(void);
void dib_goto_boot(void);
void dib_goto_app(void);
void dib_set_type(BYTE new_type);
void dib_shw_type(void);
void dib_cfg_enter(void);
BYTE dib_clrdev_stat(void);
void dib_nv_menu(void);
BYTE dib_get_nv(BYTE addr, BYTE sel, BYTE num, int nv_data[]);
BYTE dib_set_nv(BYTE addr, BYTE num, int nv_data[]);
BYTE dib_set_nv_byte(BYTE addr, BYTE* nv_data, BYTE numBytes);
BYTE dib_nv_default(void);
void dib_reset_device(void);
void dib_set_unlock(BYTE unlock);
//void dib_shw_lock(void);
void dib_erase_flash(void);
void dib_write_flash(WORD addr, BYTE num, BYTE buf[]);
void dib_flash_dump(void);
void dib_read_flash(WORD addr, BYTE num, BYTE buf[]);
BYTE dib_get_stat(BYTE ch);
void dib_chk_crc(void);
void dib_set_crc(BYTE sel);
void dib_shw_crc(void);
BYTE dib_set_config(BYTE ch);
void shw_dib_svc_ch(void);
void set_svc_mode(BYTE mode);







