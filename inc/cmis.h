#ifndef CMIS_H
#define CMIS_H

#include <SI_EFM8BB50_Register_Enums.h>
#include "module_common_def.h"


#define LOWER_PAGE_ID           0     // lower page
#define UPPER_PAGE_ID           1     // upper page 0

#define FLASH_EMPTY_CHECK_STEP  32

// CMIS Memory Map
/************************************** LOWER PAGE *****************************/

/*Byte Addr bit name      description*/
/*0          SFF8024 identifier   19h表示OSFP8X*/
#define CMIS_OFFSET_LOWER_IDENTIFIER            0

/*1   revision  50h表示CMIS 5.0*/
#define CMIS_OFFSET_LOWER_REVISION              1

/*2   7 flat_mem        0表示paging（1表示只有page0可用）
      6 steppedConfig   0表示Intervention-free(1表示only step-by-step)
      3-2 MciSpeed(I2C)  00:I2C 400KHz(01:I2C 1MHz)*/
#define CMIS_OFFSET_LOWER_HW_MANAGEMENT       2
  #define CMIS_PAGE_LOWER_FLAT_MEM           (0x80)
  #define CMIS_PAGE_LOWER_INTERVENTION_FREE     (~0x40)
  #define CMIS_PAGE_LOWER_STEP_BY_STEP          (0x40)
  #define CMIS_LOWER_PAGE_I2C_400K     (~0x0C)
  #define CMIS_LOWER_PAGE_I2C_1M        (0x04)

/*3 3-1 Module State
    0 intl            显示intl中断 Pin的状态    */
#define CMIS_OFFSET_LOWER_STATUS             3
  #define CMIS_PAGE_LOWER_MODULE_STATE(i)   (1 << (1+i))
  #define CMIS_PAGE_LOWER_INTL_CLEAR     (~0x01)
  #define CMIS_PAGE_LOWER_INTL_SET       (0x01)

/*4 3 FlagsSummaryBnak0Page2Ch           1表示至少個FLAG設在BANK0的Page 2Ch
    2 FlagsSummaryBnak0Page14h           1表示至少個FLAG設在BANK0的Page 14h
    1 FlagsSummaryBnak0Page12h           1表示至少個FLAG設在BANK0的Page 12h
    0 FlagsSummaryBnak0Page11h           1表示至少個FLAG設在BANK0的Page 11h    */
#define CMIS_OFFSET_LOWER_FLAG_BANK0 4
  #define CMIS_PAGE_LOWER_FLAG_BANK0_SET(i)   (1 << i)

/*5 3 FlagsSummaryBnak1Page2Ch           1表示至少個FLAG設在BANK1的Page 2Ch
    2 FlagsSummaryBnak1Page14h           1表示至少個FLAG設在BANK1的Page 14h
    1 FlagsSummaryBnak1Page12h           1表示至少個FLAG設在BANK1的Page 12h
    0 FlagsSummaryBnak1Page11h           1表示至少個FLAG設在BANK1的Page 11h    */
#define CMIS_OFFSET_LOWER_FLAG_BANK1 5
  #define CMIS_PAGE_LOWER_FLAG_BANK1_SET(i)   (1 << i)

/*6 3 FlagsSummaryBnak2Page2Ch           1表示至少個FLAG設在BANK2的Page 2Ch
    2 FlagsSummaryBnak2Page14h           1表示至少個FLAG設在BANK2的Page 14h
    1 FlagsSummaryBnak2Page12h           1表示至少個FLAG設在BANK2的Page 12h
    0 FlagsSummaryBnak2Page11h           1表示至少個FLAG設在BANK2的Page 11h    */
#define CMIS_OFFSET_LOWER_FLAG_BANK2 6
  #define CMIS_PAGE_LOWER_FLAG_BANK2_SET(i)   (1 << i)

/*7 3 FlagsSummaryBnak3Page2Ch           1表示至少個FLAG設在BANK3的Page 2Ch
    2 FlagsSummaryBnak3Page14h           1表示至少個FLAG設在BANK3的Page 14h
    1 FlagsSummaryBnak3Page12h           1表示至少個FLAG設在BANK3的Page 12h
    0 FlagsSummaryBnak3Page11h           1表示至少個FLAG設在BANK3的Page 11h    */
#define CMIS_OFFSET_LOWER_FLAG_BANK3 7
  #define CMIS_PAGE_LOWER_FLAG_BANK3_SET(i)   (1 << i)

/*8 7 L_CDBCMDFLAG2  1表示有CDB COMMAND(參考PAGE01:163.7-6)
    6 L_CDBCMDFLAG1  1表示有CDB COMMAND(參考PAGE01:163.7-6)
    2 L_DATAPATHFIRMWAREERRORFLAG  1表示FIRMWARE ERROR(DSP FAIL)
    1 L_MODULEFIRMWAREERRORFLAG  1表示FIRMWARE ERROR(MODULE FAIL)
    0 L_MODULESTATECHANGEDFALG  1表示MODULESTATE CHANGED          */
#define CMIS_OFFSET_LOWER_MODULE_FLAG8        8
  #define CMIS_PAGE_LOWER_CDBCMD_FLAG   (0xC0)
  #define CMIS_PAGE_LOWER_DATAPATH_FIRMWARE_ERROR   (0x04)
  #define CMIS_PAGE_LOWER_MODULE_FIRWARE_ERROR   (0x02)
  #define CMIS_PAGE_LOWER_MODULE_STATE_CHANGED   (0x01)

/*9 7 L-Vcc low warning  电压报警和警告位，状态位锁定直到被读取操作清除或者
                            ResetL Pin复位（可选）,正常工作时状态为0
    6 L-Vcc high warning
    5 L-Vcc low alarm
    4 L-Vcc high alarm
    3 L-Temp low warning 温度报警和警告位，状态位锁定直到被读取操作清除
                                                或者ResetL Pin复位（可选）,正常工作时状态为0
    2 L-Temp high warning
    1 L-Temp low alarm
    0 L-Temp high alarm    */
#define CMIS_OFFSET_LOWER_MODULE_FLAG9   9
  #define CMIS_OFFSET_LOWER_L_VCC        9
  #define CMIS_OFFSET_LOWER_L_TEMP       9

  #define CMIS_PAGE_LOWER_LOW_WARN_L_VCC    (1 << (4 + 3))
  #define CMIS_PAGE_LOWER_HIGH_WARN_L_VCC   (1 << (4 + 2))
  #define CMIS_PAGE_LOWER_LOW_ALARM_L_VCC   (1 << (4 + 1))
  #define CMIS_PAGE_LOWER_HIGH_ALARM_L_VCC  (1 << (4 + 0))
  #define CMIS_PAGE_LOWER_LOW_WARN_L_TEMP    (1 << (3))
  #define CMIS_PAGE_LOWER_HIGH_WARN_L_TEMP   (1 << (2))
  #define CMIS_PAGE_LOWER_LOW_ALARM_L_TEMP   (1 << (1))
  #define CMIS_PAGE_LOWER_HIGH_ALARM_L_TEMP  (1 << (0))

/*10 7 L-AUX2 low warning
     6 L-AUX2 high warning
     5 L-AUX2 low alarm
     4 L-AUX2 high alarm
     3 L-AUX1 low warning
     2 L-AUX1 high warning
     1 L-AUX1 low alarm
     0 L-AUX1 high alarm     */
#define CMIS_OFFSET_LOWER_AUX2_AUX1_ALM_WARNING   10

/*11 7 L-CUSTMMON low warning
     6 L-CUSTMMON high warning
     5 L-CUSTMMON low alarm
     4 L-CUSTMMON high alarm
     3 L-AUX3 low warning
     2 L-AUX3 high warning
     1 L-AUX3 low alarm
     0 L-AUX3 high alarm   */
#define CMIS_OFFSET_LOWER_CUSTOMMON_AUX3_BIAS          11
//  #define CMIS_PAGE_LOWER_HIGH_ALARM_TX_BIAS_MASK(i)  (1 << (4 * i + 3))
//  #define CMIS_PAGE_LOWER_LOW_ALARM_TX_BIAS_MASK(i) (1 << (4 * i + 2))
//  #define CMIS_PAGE_LOWER_HIGH_WARN_TX_BIAS_MASK(i) (1 << (4 * i + 1))
//  #define CMIS_PAGE_LOWER_LOW_WARN_TX_BIAS_MASK(i)    (1 << (4 * i + 0))

/*12-13 reserved   */
#define CMIS_OFFSET_LOWER_RESERVED_BYTE12          12

/*14    temp MSB  有符号，每个字节表示1/256C,所以表达范围为-128C--+128C
  15    temp LSB   */
#define CMIS_OFFSET_LOWER_TEMP_MSB              14
#define CMIS_OFFSET_LOWER_TEMP_LSB              15

/*16    Vol MSB 无符号，每个字节表示100uV,所以表达范围为0-6.55V
  17    Vol LSB   */
#define CMIS_OFFSET_LOWER_VOL_MSB               16
#define CMIS_OFFSET_LOWER_VOL_LSB               17

/*18    AUX1 MSB  有符号，每个字节表示1/32767,所以表达范围为-100%--+100%
  19    AUX1 LSB   */
#define CMIS_OFFSET_LOWER_AUX1_MSB              18
#define CMIS_OFFSET_LOWER_AUX1_LSB              19

/*20    AUX2 MSB  有符号，每个字节表示1/32767,所以表达范围为-100%--+100%
  21    AUX2 LSB   */
#define CMIS_OFFSET_LOWER_AUX2_MSB              20
#define CMIS_OFFSET_LOWER_AUX2_LSB              21

/*22    AUX3 MSB  有符号，每个字节表示1/32767,所以表达范围为-100%--+100%
  23    AUX3 LSB   */
#define CMIS_OFFSET_LOWER_AUX3_MSB              22
#define CMIS_OFFSET_LOWER_AUX3_LSB              23

/*24    CUSTOMMON MSB  有符号，每个字节表示1/32767,所以表达范围为-100%--+100%
  25    CUSTOMMON LSB   */
#define CMIS_OFFSET_LOWER_CUSTOMMON_MSB              24
#define CMIS_OFFSET_LOWER_CUSTOMMON_LSB              25

/*26
    6 LowPwrAllowRequstHW   1b:(default)
    5 SquelchMethodSelect
    4 LowPwrRequstSW    1b:LPMODE
    3 SoftwareReset     1b:Software RESET
 */
#define CMIS_PAGE_LOWER_MODULE_LEVEL_CONTROL   26
  #define CMIS_OFFSET_LOWER_PWR_CTL    26
     #define CMIS_PAGE_LOWER_LOWPWR_ALLOW_REQESTES_HW   0x40
     #define CMIS_PAGE_LOWER_SQUELCH_METHOD_SELECT      0x20
     #define CMIS_PAGE_LOWER_LOWPWR_REQESTES_SW         0x10
     #define CMIS_PAGE_LOWER_LOWPWR_SOFTWARE_RESET      0x08

/*27-30 reserved   */
#define CMIS_OFFSET_LOWER_RESERVED_BYTE27       27

/*31   7-6   CDBCmdCompletMask2-1
       2     DataPathFirmwareErrorMask
       1     ModuleFirmwareErrorMask
       0     ModuleStateChangeMask   */
#define CMIS_OFFSET_LOWER_MODULE_LEVEl_MASK31   31
  #define CMIS_PAGE_LOWER_CDBCMDCOMPLE2_MASK     0x80
  #define CMIS_PAGE_LOWER_CDBCMDCOMPLE1_MASK     0x40
  #define CMIS_PAGE_LOWER_DATAPATH_FIRMWRAEERROR_MASK     0x04
  #define CMIS_PAGE_LOWER_MOUDULE_FIRMWAR_EERROR_MASK     0x02
  #define CMIS_PAGE_LOWER_MODULE_STATE_CHANGE_MASK    0x01


/*32   7-4   high&low VCC alarm和warning的masking bit
       3-0   high&low TEMP alarm和warning的masking bit
   */
#define CMIS_OFFSET_LOWER_MODULE_LEVEl_MASK32   32
  #define CMIS_OFFSET_LOWER_HIGH_LOW_VCC_MASK     32
    #define CMIS_PAGE_LOWER_LOW_WARN_VCC_MASK       0x80
    #define CMIS_PAGE_LOWER_HIGH_WARN_VCC_MASK      0x40
    #define CMIS_PAGE_LOWER_LOW_ALARM_VCC_MASK      0x20
    #define CMIS_PAGE_LOWER_HIGH_ALARM_VCC_MASK     0x10
  #define CMIS_OFFSET_LOWER_HIGH_LOW_TEMP_MASK     32
    #define CMIS_PAGE_LOWER_LOW_WARN_TEMP_MASK      0x08
    #define CMIS_PAGE_LOWER_HIGH_WARN_TEMP_MASK     0x04
    #define CMIS_PAGE_LOWER_LOW_ALARM_TEMP_MASK     0x02
    #define CMIS_PAGE_LOWER_HIGH_ALARM_TEMP_MASK    0x01

/*33   7-4   high&low AUX2 alarm和warning的masking bit
       3-0   high&low AUX1 alarm和warning的masking bit
   */
#define CMIS_OFFSET_LOWER_MODULE_LEVEl_MASK33   33
  #define CMIS_OFFSET_LOWER_HIGH_LOW_AUX2_MASK     33
    #define CMIS_PAGE_LOWER_LOW_WARN_AUX2_MASK       0x80
    #define CMIS_PAGE_LOWER_HIGH_WARN_AUX2_MASK      0x40
    #define CMIS_PAGE_LOWER_LOW_ALARM_AUX2_MASK      0x20
    #define CMIS_PAGE_LOWER_HIGH_ALARM_AUX2_MASK     0x10
  #define CMIS_OFFSET_LOWER_HIGH_LOW_AUX1_MASK     33
    #define CMIS_PAGE_LOWER_LOW_WARN_AUX1_MASK      0x08
    #define CMIS_PAGE_LOWER_HIGH_WARN_AUX1_MASK     0x04
    #define CMIS_PAGE_LOWER_LOW_ALARM_AUX1_MASK     0x02
    #define CMIS_PAGE_LOWER_HIGH_ALARM_AUX1_MASK    0x01

/*34   7-4   high&low CUSTOMMON alarm和warning的masking bit
       3-0   high&low AUX3 alarm和warning的masking bit
   */
#define CMIS_OFFSET_LOWER_MODULE_LEVEl_MASK34   34
  #define CMIS_OFFSET_LOWER_HIGH_LOW_CUSTOMMON_MASK     34
    #define CMIS_PAGE_LOWER_LOW_WARN_CUSTOMMON_MASK       0x80
    #define CMIS_PAGE_LOWER_HIGH_WARN_CUSTOMMON_MASK      0x40
    #define CMIS_PAGE_LOWER_LOW_ALARM_CUSTOMMON_MASK      0x20
    #define CMIS_PAGE_LOWER_HIGH_ALARM_CUSTOMMON_MASK     0x10
  #define CMIS_OFFSET_LOWER_HIGH_LOW_AUX3_MASK     34
    #define CMIS_PAGE_LOWER_LOW_WARN_AUX3_MASK      0x08
    #define CMIS_PAGE_LOWER_HIGH_WARN_AUX3_MASK     0x04
    #define CMIS_PAGE_LOWER_LOW_ALARM_AUX3_MASK     0x02
    #define CMIS_PAGE_LOWER_HIGH_ALARM_AUX3_MASK    0x01

/*35-36 reserved   */
#define CMIS_OFFSET_LOWER_RESERVED_BYTE35       35

/*37    CDB Status 1    0
  38    CDB Status 2    0
      7    CDBIsBusy
      6    CDBHasFailed
      5-0  CDBCommandResult
 */
#define CMIS_OFFSET_LOWER_CDB_STATUS1           37
#define CMIS_OFFSET_LOWER_CDB_STATUS2           38
  #define CMIS_PAGE_LOWER_CDB_BUSY          0x80
  #define CMIS_PAGE_LOWER_CDB_FAIL          0x40
  #define CMIS_PAGE_LOWER_CDB_RESULT        0x3F

/*39    MouduleActiveFirmwareMajorRevision    0
  40    MouduleActiveFirmwareMinorRevision    0
 */
#define CMIS_OFFSET_LOWER_FW_MAJOR_REV           39
#define CMIS_OFFSET_LOWER_FW_MINOR_REV           40

/*  41    ModuleFaultCause    0
  */
#define CMIS_OFFSET_LOWER_MOSULE_FAULT           41
  #define CMIS_PAGE_LOWER_NO_FAULT                0x00
  #define CMIS_PAGE_LOWER_TEC_RUNAWAY             0x01
  #define CMIS_PAGE_LOWER_DATA_MEMORY_CORRUPT     0x02
  #define CMIS_PAGE_LOWER_PROGRAM_MEMORY_CORRUPT  0x03

/*42-84 reserved   */
#define CMIS_OFFSET_LOWER_RESERVED_BYTE42       42

/*85 Media Type Encodings   */
#define CMIS_OFFSET_LOWER_MEDIA_TYPE       85
  #define CMIS_PAGE_LOWER_UNDEFINED                0x00
  #define CMIS_PAGE_LOWER_MMF                      0x01
  #define CMIS_PAGE_LOWER_SMF                      0x02
  #define CMIS_PAGE_LOWER_PASSIVE_COPPER_CABLE     0x03
  #define CMIS_PAGE_LOWER_ACTIVE_CABLE             0x04
  #define CMIS_PAGE_LOWER_BASE_T                   0x05

//86-89 AppDescriptor1------------------------------------------------------
/*86  7-0 HostInetrfaceIDApp1
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP1            86

/*87  7-0 MediaInetrfaceIDApp1
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP1           87

/*88  7-4  HostLaneCountApp1
      3-0  MediaLaneCountApp1
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP1             88
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP1            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP1           0x0F

/*89  7-0 HostLaneAssignmentOptionsApp1
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP1         89

//90-93 AppDescriptor2------------------------------------------------------
/*90  7-0 HostInetrfaceIDApp2
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP2            90

/*91  7-0 MediaInetrfaceIDApp2
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP2           91

/*92  7-4  HostLaneCountApp2
      3-0  MediaLaneCountApp2
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP2             92
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP2            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP2           0x0F

/*93  7-0 HostLaneAssignmentOptionsApp2
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP2         93

//94-96 AppDescriptor3------------------------------------------------------
/*94  7-0 HostInetrfaceIDApp3
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP3            94

/*95  7-0 MediaInetrfaceIDApp3
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP3           95

/*96  7-4  HostLaneCountApp3
      3-0  MediaLaneCountApp3
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP3             96
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP3            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP3           0x0F

/*97  7-0 HostLaneAssignmentOptionsApp3
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP3         97

//98-101 AppDescriptor4------------------------------------------------------
/*98  7-0 HostInetrfaceIDApp4
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP4            98

/*99  7-0 MediaInetrfaceIDApp4
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP4           99

/*100  7-4  HostLaneCountApp4
      3-0  MediaLaneCountApp4
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP4             100
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP4            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP4           0x0F

/*101  7-0 HostLaneAssignmentOptionsApp4
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP4         101

//102-105 AppDescriptor5------------------------------------------------------
/*102  7-0 HostInetrfaceIDApp5
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP5            102

/*103  7-0 MediaInetrfaceIDApp5
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP5           103

/*104  7-4  HostLaneCountApp5
      3-0  MediaLaneCountApp5
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP5             104
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP5            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP5           0x0F

/*105  7-0 HostLaneAssignmentOptionsApp5
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP5         105

//106-109 AppDescriptor6------------------------------------------------------
/*106  7-0 HostInetrfaceIDApp6
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP6            106

/*107  7-0 MediaInetrfaceIDApp6
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP6           107

/*108  7-4  HostLaneCountApp6
      3-0  MediaLaneCountApp6
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP6             108
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP6            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP6           0x0F

/*109  7-0 HostLaneAssignmentOptionsApp6
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP6         109

//110-113 AppDescriptor7------------------------------------------------------
/*110  7-0 HostInetrfaceIDApp7
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP7            110

/*111  7-0 MediaInetrfaceIDApp7
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP7           111

/*112  7-4  HostLaneCountApp7
      3-0  MediaLaneCountApp7
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP7             112
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP7            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP7           0x0F

/*113  7-0 HostLaneAssignmentOptionsApp7
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP7         113

//114-117 AppDescriptor8------------------------------------------------------
/*114  7-0 HostInetrfaceIDApp8
   */
#define CMIS_OFFSET_LOWER_HOST_INTERFACE_ID_APP8            114

/*115  7-0 MediaInetrfaceIDApp8
   */
#define CMIS_OFFSET_LOWER_MEDIA_INTERFACE_ID_APP8           115

/*116  7-4  HostLaneCountApp8
      3-0  MediaLaneCountApp8
   */
#define CMIS_OFFSET_LOWER_HOST_MEDIA_COUNT_APP8             116
  #define CMIS_PAGE_LOWER_HOST_COUNT_APP8            0xF0
  #define CMIS_PAGE_LOWER_MEDIA_COUNT_APP8           0x0F

/*117  7-0 HostLaneAssignmentOptionsApp8
   */
#define CMIS_OFFSET_LOWER_HOST_LANE_ASSIGNMENT_APP8         117


/*118-121   password change entry area   */
#define CMIS_OFFSET_LOWER_PSW_CHG_ENTRY_AREA_BYTE118    118
#define CMIS_OFFSET_LOWER_PSW_CHG_ENTRY_AREA_BYTE119    119
#define CMIS_OFFSET_LOWER_PSW_CHG_ENTRY_AREA_BYTE120    120
#define CMIS_OFFSET_LOWER_PSW_CHG_ENTRY_AREA_BYTE121    121

/*122-125   password entry area   */
#define CMIS_OFFSET_LOWER_PSW_ENTRY_AREA_BYTE122        122
#define CMIS_OFFSET_LOWER_PSW_ENTRY_AREA_BYTE123        123
#define CMIS_OFFSET_LOWER_PSW_ENTRY_AREA_BYTE124        124
#define CMIS_OFFSET_LOWER_PSW_ENTRY_AREA_BYTE125        125

/*126   bank_select   */
#define CMIS_OFFSET_LOWER_BANK_SELECT_BYTE       126

/*127   page_select   */
#define CMIS_OFFSET_LOWER_PAGE_SELECT_BYTE       127

/************************************ END LOWER PAGE ******************************/

/************************************ UPPER PAGE ******************************/
#define CMIS_OFFSET_PAGE_00H_START                       128
#define CMIS_PAGE_00H_CHECK_CODE_BASE_START         CMIS_OFFSET_PAGE_00H_START

#define CMIS_OFFSET_PAGE_00H_IDENTIFIER                  128

#define CMIS_OFFSET_PAGE_00H_VENDOR_NAME           129//129-144
#define CMIS_OFFSET_PAGE_00H_VENDOR_OUI            145//145-147
#define CMIS_OFFSET_PAGE_00H_VENDOR_PN             148//148-163
#define CMIS_OFFSET_PAGE_00H_VENDOR_REV            164//164-165
#define CMIS_OFFSET_PAGE_00H_VENDOR_SN             166//166-181
#define CMIS_OFFSET_PAGE_00H_DATE_CODE             182//182-189
#define CMIS_OFFSET_PAGE_00H_CLEI_CODE             190//190-199

#define CMIS_OFFSET_PAGE_00H_POWER_CLASS               200
/* Module power characteristics */
  #define CMIS_PAGE_00H_POWER_CLASS_MASK     0xE0
  #define CMIS_PAGE_00H_POWER_CLASS_8        0xE0


#define CMIS_OFFSET_PAGE_00H_MAX_POWER_CONSUMPTION     201
  #define CMIS_PAGE_00H_MAX_POWER_30W     0x78//30W:30*4=120=0x78


#define CMIS_OFFSET_PAGE_00H_CABLE_ASSEMBLY_LINK_LENGTH  202
#define CMIS_OFFSET_PAGE_00H_MEDIA_CONNCTOR_TYPE         203
#define CMIS_OFFSET_PAGE_00H_COPPER_CABLE_ATTENUATION_5GHZ  204
#define CMIS_OFFSET_PAGE_00H_COPPER_CABLE_ATTENUATION_7GHZ  205
#define CMIS_OFFSET_PAGE_00H_COPPER_CABLE_ATTENUATION_12P9GHZ  206
#define CMIS_OFFSET_PAGE_00H_COPPER_CABLE_ATTENUATION_25P8GHZ  207

/*208-209 reserved   */
#define CMIS_OFFSET_PAGE_00H_RESERVED_BYTE208            208

#define CMIS_OFFSET_PAGE_00H_MEDIALANE_UNSUPPORT_LANE    210
#define CMIS_OFFSET_PAGE_00H_FAR_END_CONFIGURATION       211
#define CMIS_OFFSET_PAGE_00H_MEDIA_INTERFACE_TYPE        212

/*213-221 reserved   */
#define CMIS_OFFSET_PAGE_00H_RESERVED_BYTE213            213

#define CMIS_PAGE_00H_CHECK_CODE_BASE_END                       221
#define CMIS_PAGE_00H_CHECK_CODE_BASE                           222

/*223-255 Vendor Spec   */
#define CMIS_OFFSET_PAGE_00H_VENDOR_SPEC                 223

/*245 Module Status   */
#define CMIS_OFFSET_VENDOR_MODULE_LOG                    245
  // 245~246: records module abnormal events

/*247 LWPn Status   */
#define CMIS_OFFSET_PAGE_00H_LWPN_STATUS                 247
#define LPWN_STATUS_CURRENT_BIT                          0x01  // Bit 0: 1b = Low Power Mode / LPWn active
#define LPWN_STATUS_TRANSITION_BIT                       0x10  // Bit 4: 1b = State transition occurred (write 1 to clear)

SI_SBIT(M_LPWN_PIN, SFR_P0, 0);

/*248 IntL Control   */
#define CMIS_OFFSET_PAGE_00H_INTL_CONTROL                248

/*249-252 Insertion Counter   */
#define CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER           249
  // 249~250: software_counter

#define CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_SW        251
  // 251~252: hardware counter

/*253-254 Cut off Temperature   */
#define CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW        253

/*255 Power Consumption   */
#define CMIS_OFFSET_PAGE_00H_POWER_CONSUMPTION           255

#define CMIS_OFFSET_PAGE_00H_MAX                         255

/************************************ END UPPER PAGE ******************************/


#define CMIS_CHECKSUM_RANGE     CMIS_PAGE_00H_CHECK_CODE_BASE-CMIS_OFFSET_PAGE_00H_START

#define MODULE_PWD_SIZE         4
#define WL_HEADER_EMPTY         0xFFFF
#define EMPTY_COUNT_THRESHOLD   4       // if > 4, means cmis page data may corrupt

// Factory CODE tables (defined in src/cmis_eeprom_data.c)
extern code uint8_t fw_ver[];
extern code uint8_t _lp0_eeprom_init_data[CMIS_PAGE_SIZE];
extern code uint8_t _p0_eeprom_init_data[CMIS_PAGE_SIZE];

// Memory structure
extern xdata uint8_t cmis_page_buffer[ALL_PAGES_SIZE];

// module password
extern uint8_t PwdWriteBuf[MODULE_PWD_SIZE];

// Function prototypes
void cmis_load_page(uint8_t page);
void cmis_init(void);
uint8_t cmis_password_check(void);
uint8_t cmis_page_checksum(uint8_t *uxdata, uint16_t len);
void cmis_lpwn_init(void);
void cmis_lpwn_process(void);
void cmis_lpwn_handle_write(uint8_t val);

#endif
