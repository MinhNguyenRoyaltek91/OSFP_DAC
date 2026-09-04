//-----------------------------------------------------------------------------
// OSFP_DAC_main.h
//-----------------------------------------------------------------------------
// Copyright 2014 Silicon Laboratories, Inc.
// http://developer.silabs.com/legal/version/v11/Silicon_Labs_Software_License_Agreement.txt
//
// Header for main file:

#ifndef SMBUS_SLAVE_MULTIBYTE_H_
#define SMBUS_SLAVE_MULTIBYTE_H_

//-----------------------------------------------------------------------------
// Pin Definitions
//-----------------------------------------------------------------------------
// Note: OSFP Flat Memory Module has no ModSel pin; I2C slave is always active.
//#define FEATURE_I2C_GPIO_ENABLE

#ifdef FEATURE_I2C_GPIO_ENABLE
#define I2C_EN_PORT  SFR_P0            // TBD: actual port
#define I2C_EN_BIT   7                 // TBD: actual pin
SI_SBIT (I2C_EN_PIN, I2C_EN_PORT, I2C_EN_BIT);
#endif

//-----------------------------------------------------------------------------
// Global Constants
//-----------------------------------------------------------------------------
#define  READ                     0x01 // SMBus READ command

#define  SLAVE_ADDR               0xA0 // Device addresses (7 bits,
                                       // lsb is a don't care)

// Status vector - top 4 bits only
#define  SMB_SRADD                0x20 // (SR) slave address received
                                       //    (also could be a lost
                                       //    arbitration)
#define  SMB_SRSTO                0x10 // (SR) STOP detected while SR or ST,
                                       //    or lost arbitration
#define  SMB_SRDB                 0x00 // (SR) data byte received, or
                                       //    lost arbitration
#define  SMB_STDB                 0x40 // (ST) data byte transmitted
#define  SMB_STSTO                0x50 // (ST) STOP detected during a
                                       //    transaction; bus error
// End status vector definition

//-----------------------------------------------------------------------------
// User Definitions
//-----------------------------------------------------------------------------
extern uint8_t host_access_offset;      // store access offset
extern bool bFirstPowerUp;
extern uint8_t Module_Access_State;     // true: RW ok, false: Read only
extern bool bWrite_Buf_Data_to_Flash;   // true: write SMB buf to flash
extern bool bWrite_PWD;                 // true: host write password
extern bool bPage_Select_Written;       // true: page select has been written

//-----------------------------------------------------------------------------
// Global VARIABLES
//-----------------------------------------------------------------------------
extern bool DATA_READY;                 // Set to '1' by the SMBus ISR
                                       // when a new data byte has been
                                       // received.

//-----------------------------------------------------------------------------
// User Functions
//-----------------------------------------------------------------------------


#endif // SMBUS_SLAVE_MULTIBYTE_H_

