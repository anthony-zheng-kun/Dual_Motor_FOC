//============================================================================
//============================================================================
//
// FILE:	Dev_Init.c
//
// TITLE:	Device initialization for F28335 series
//
// Version: 2025 Nov 22
//============================================================================
//============================================================================
#include "DSP28x_Project.h"

void myInitPll(Uint16 val, Uint16 divsel);
void myInitPieCtrl(void);
void myInitPeripheralClocks(void);

void DeviceInit(void) {

  //
  // Step 1. Initialize System Control:
  // PLL, WatchDog, enable Peripheral Clocks
  // This example function is found in the DSP2833x_SysCtrl.c file.
  //
  //
  // Disable the watchdog
  //
  DisableDog();

  // SYSTEM CLOCK speed based on Crystal = 20 MHz (R1.1 controlCARD)
  // 0xF =  150   MHz		(15)
  // 0xE =  140   MHz		(14)
  // 0xD =  130   MHz		(13)
  // 0xC =  120   MHz		(12)
  // 0xB =  110   MHz		(11)
  // 0xA =  100	MHz		(10)
  // 0x9 =  90	MHz		(9)
  // 0x8 =  80	MHz		(8)
  // 0x7 =  70	MHz		(7)
  // 0x6 =  60	MHz		(6)
  // 0x5 =  50	MHz		(5)
  // 0x4 =  40	MHz		(4)
  // 0x3 =  30	MHz		(3)
  // 0x2 =  20	MHz		(2)

  // SYSTEM CLOCK speed based on Crystal = 25 MHz (R1 controlCARD)
  // 0xF =  187.5 MHz		(15)
  // 0xE =  175   MHz		(14)
  // 0xD =  162.5 MHz		(13)
  // 0xC =  150   MHz		(12)
  // 0xB =  137.5 MHz		(11)
  // 0xA =  125	MHz		(10)
  // 0x9 =  112.5	MHz		(9)
  // 0x8 =  100	MHz		(8)
  // 0x7 =  87.5	MHz		(7)
  // 0x6 =  75	MHz		(6)
  // 0x5 =  62.5	MHz		(5)
  // 0x4 =  50	MHz		(4)
  // 0x3 =  37.5	MHz		(3)
  // 0x2 =  25	MHz		(2)

  // SYSTEM CLOCK speed based on Crystal = 30 MHz (F28335BGA R1.2 controlCARD
  // and up or F28335PGF)
  // 0xA =  150	MHz		(10)
  // 0x9 =  135	MHz     (9)
  // 0x8 =  120	MHz		(8)
  // 0x7 =  105	MHz		(7)
  // 0x6 =  90	MHz		(6)
  // 0x5 =  75	MHz		(5)
  // 0x4 =  60  MHz		(4)
  // 0x3 =  45	MHz		(3)
  // 0x2 =  30	MHz     (2)

  // Initialize the PLL control: PLLCR and DIVSEL
  // DSP28_PLLCR and DSP28_DIVSEL are defined in DSP2833x_Examples.h
  //
  myInitPll(DSP28_PLLCR, DSP28_DIVSEL);

  DINT;         // Global Disable all Interrupts
  IER = 0x0000; // Disable CPU interrupts
  IFR = 0x0000; // Clear all CPU interrupt flags

  // Initialise interrupt controller and Vector Table
  // to defaults for now. Application ISR mapping done later.
  myInitPieCtrl();
  InitPieVectTable();

  myInitPeripheralClocks();
}

void myInitPll(Uint16 val, Uint16 divsel) {
  //
  // Make sure the PLL is not running in limp mode
  //
  if (SysCtrlRegs.PLLSTS.bit.MCLKSTS != 0) {
    //
    // Missing external clock has been detected
    // Replace this line with a call to an appropriate
    // SystemShutdown(); function.
    //
    asm("        ESTOP0");
  }

  //
  // DIVSEL MUST be 0 before PLLCR can be changed from
  // 0x0000. It is set to 0 by an external reset XRSn
  // This puts us in 1/4
  //
  if (SysCtrlRegs.PLLSTS.bit.DIVSEL != 0) {
    EALLOW;
    SysCtrlRegs.PLLSTS.bit.DIVSEL = 0;
    EDIS;
  }

  //
  // Change the PLLCR
  //
  if (SysCtrlRegs.PLLCR.bit.DIV != val) {
    EALLOW;

    //
    // Before setting PLLCR turn off missing clock detect logic
    //
    SysCtrlRegs.PLLSTS.bit.MCLKOFF = 1;
    SysCtrlRegs.PLLCR.bit.DIV = val;
    EDIS;

    //
    // Optional: Wait for PLL to lock.
    // During this time the CPU will switch to OSCCLK/2 until
    // the PLL is stable.  Once the PLL is stable the CPU will
    // switch to the new PLL value.
    //
    // This time-to-lock is monitored by a PLL lock counter.
    //
    // Code is not required to sit and wait for the PLL to lock.
    // However, if the code does anything that is timing critical,
    // and requires the correct clock be locked, then it is best to
    // wait until this switching has completed.
    //

    //
    // Wait for the PLL lock bit to be set.
    //

    //
    // The watchdog should be disabled before this loop, or fed within
    // the loop via ServiceDog().
    //

    //
    // Uncomment to disable the watchdog
    //
    DisableDog();

    while (SysCtrlRegs.PLLSTS.bit.PLLLOCKS != 1) {
      //
      // Uncomment to service the watchdog
      //
      // ServiceDog();
    }

    EALLOW;
    SysCtrlRegs.PLLSTS.bit.MCLKOFF = 0;
    EDIS;
  }

  //
  // If switching to 1/2
  //
  if ((divsel == 1) || (divsel == 2)) {
    EALLOW;
    SysCtrlRegs.PLLSTS.bit.DIVSEL = divsel;
    EDIS;
  }

  //
  // NOTE: ONLY USE THIS SETTING IF PLL IS BYPASSED (I.E. PLLCR = 0) OR OFF
  // If switching to 1/1
  // * First go to 1/2 and let the power settle
  //   The time required will depend on the system, this is only an example
  // * Then switch to 1/1
  //
  if (divsel == 3) {
    EALLOW;
    SysCtrlRegs.PLLSTS.bit.DIVSEL = 2;
    DELAY_US(50L);
    SysCtrlRegs.PLLSTS.bit.DIVSEL = 3;
    EDIS;
  }
}

void myInitPieCtrl(void) {
  //
  // Disable Interrupts at the CPU level
  //
  DINT;

  //
  // Disable the PIE
  //
  PieCtrlRegs.PIECTRL.bit.ENPIE = 0;

  //
  // Clear all PIEIER registers
  //
  PieCtrlRegs.PIEIER1.all = 0;
  PieCtrlRegs.PIEIER2.all = 0;
  PieCtrlRegs.PIEIER3.all = 0;
  PieCtrlRegs.PIEIER4.all = 0;
  PieCtrlRegs.PIEIER5.all = 0;
  PieCtrlRegs.PIEIER6.all = 0;
  PieCtrlRegs.PIEIER7.all = 0;
  PieCtrlRegs.PIEIER8.all = 0;
  PieCtrlRegs.PIEIER9.all = 0;
  PieCtrlRegs.PIEIER10.all = 0;
  PieCtrlRegs.PIEIER11.all = 0;
  PieCtrlRegs.PIEIER12.all = 0;

  //
  // Clear all PIEIFR registers
  //
  PieCtrlRegs.PIEIFR1.all = 0;
  PieCtrlRegs.PIEIFR2.all = 0;
  PieCtrlRegs.PIEIFR3.all = 0;
  PieCtrlRegs.PIEIFR4.all = 0;
  PieCtrlRegs.PIEIFR5.all = 0;
  PieCtrlRegs.PIEIFR6.all = 0;
  PieCtrlRegs.PIEIFR7.all = 0;
  PieCtrlRegs.PIEIFR8.all = 0;
  PieCtrlRegs.PIEIFR9.all = 0;
  PieCtrlRegs.PIEIFR10.all = 0;
  PieCtrlRegs.PIEIFR11.all = 0;
  PieCtrlRegs.PIEIFR12.all = 0;
}

void myInitPeripheralClocks(void) {
  EALLOW;

  //
  // HISPCP/LOSPCP prescale register settings, normally it will be set to
  // default values
  //
  SysCtrlRegs.HISPCP.all = 0x0002;
  SysCtrlRegs.LOSPCP.all = 0x0002;

  //
  // XCLKOUT to SYSCLKOUT ratio.  By default XCLKOUT = 1/4 SYSCLKOUT
  // XTIMCLK = SYSCLKOUT/2
  //
  XintfRegs.XINTCNF2.bit.XTIMCLK = 1;

  //
  // XCLKOUT = XTIMCLK/2
  //
  XintfRegs.XINTCNF2.bit.CLKMODE = 1;

  //
  // Enable XCLKOUT
  //
  XintfRegs.XINTCNF2.bit.CLKOFF = 0;

  //
  // Peripheral clock enables set for the selected peripherals.
  // If you are not using a peripheral leave the clock off
  // to save on power.
  //
  // Note: not all peripherals are available on all 2833x derivates.
  // Refer to the datasheet for your particular device.
  //
  // This function is not written to be an example of efficient code.
  //
  SysCtrlRegs.PCLKCR0.bit.ADCENCLK = 1; // ADC

  //
  //                          *IMPORTANT*
  // The ADC_cal function, which  copies the ADC calibration values from TI
  // reserved OTP into the ADCREFSEL and ADCOFFTRIM registers, occurs
  // automatically in the Boot ROM. If the boot ROM code is bypassed during
  // the debug process, the following function MUST be called for the ADC to
  // function according to specification. The clocks to the ADC MUST be
  // enabled before calling this function.
  // See the device data manual and/or the ADC Reference
  // Manual for more information.
  //
  ADC_cal();

  SysCtrlRegs.PCLKCR0.bit.I2CAENCLK = 1;   // I2C
  SysCtrlRegs.PCLKCR0.bit.SCIAENCLK = 1;   // SCI-A
  SysCtrlRegs.PCLKCR0.bit.SCIBENCLK = 1;   // SCI-B
  SysCtrlRegs.PCLKCR0.bit.SCICENCLK = 0;   // SCI-C
  SysCtrlRegs.PCLKCR0.bit.SPIAENCLK = 1;   // SPI-A
  SysCtrlRegs.PCLKCR0.bit.MCBSPAENCLK = 1; // McBSP-A
  SysCtrlRegs.PCLKCR0.bit.MCBSPBENCLK = 1; // McBSP-B
  SysCtrlRegs.PCLKCR0.bit.ECANAENCLK = 1;  // eCAN-A
  SysCtrlRegs.PCLKCR0.bit.ECANBENCLK = 1;  // eCAN-B

  SysCtrlRegs.PCLKCR0.bit.TBCLKSYNC = 0;  // Disable TBCLK within the ePWM
  SysCtrlRegs.PCLKCR1.bit.EPWM1ENCLK = 1; // ePWM1
  SysCtrlRegs.PCLKCR1.bit.EPWM2ENCLK = 1; // ePWM2
  SysCtrlRegs.PCLKCR1.bit.EPWM3ENCLK = 1; // ePWM3
  SysCtrlRegs.PCLKCR1.bit.EPWM4ENCLK = 1; // ePWM4
  SysCtrlRegs.PCLKCR1.bit.EPWM5ENCLK = 1; // ePWM5
  SysCtrlRegs.PCLKCR1.bit.EPWM6ENCLK = 1; // ePWM6
  SysCtrlRegs.PCLKCR0.bit.TBCLKSYNC = 1;  // Enable TBCLK within the ePWM

  SysCtrlRegs.PCLKCR1.bit.ECAP3ENCLK = 0; // eCAP3
  SysCtrlRegs.PCLKCR1.bit.ECAP4ENCLK = 0; // eCAP4
  SysCtrlRegs.PCLKCR1.bit.ECAP5ENCLK = 0; // eCAP5
  SysCtrlRegs.PCLKCR1.bit.ECAP6ENCLK = 0; // eCAP6
  SysCtrlRegs.PCLKCR1.bit.ECAP1ENCLK = 0; // eCAP1
  SysCtrlRegs.PCLKCR1.bit.ECAP2ENCLK = 0; // eCAP2
  SysCtrlRegs.PCLKCR1.bit.EQEP1ENCLK = 1; // eQEP1
  SysCtrlRegs.PCLKCR1.bit.EQEP2ENCLK = 1; // eQEP2

  SysCtrlRegs.PCLKCR3.bit.CPUTIMER0ENCLK = 1; // CPU Timer 0
  SysCtrlRegs.PCLKCR3.bit.CPUTIMER1ENCLK = 1; // CPU Timer 1
  SysCtrlRegs.PCLKCR3.bit.CPUTIMER2ENCLK = 1; // CPU Timer 2

  SysCtrlRegs.PCLKCR3.bit.DMAENCLK = 1;    // DMA Clock
  SysCtrlRegs.PCLKCR3.bit.XINTFENCLK = 1;  // XTIMCLK
  SysCtrlRegs.PCLKCR3.bit.GPIOINENCLK = 1; // GPIO input clock

  EDIS;
}

void myInitGpio() {
  EALLOW;
  //--------------------------------------------------------------------------------------
  //                EPWM 1~3
  //--------------------------------------------------------------------------------------
  //
  // Enable internal pull-up for the selected pins
  // Pull-ups can be enabled or disabled by the user.
  // This will enable the pullups for the specified pins.
  // Comment out other unwanted lines.
  //
  GpioCtrlRegs.GPAPUD.bit.GPIO0 = 0; // Enable pull-up on GPIO0 (EPWM1A)
  GpioCtrlRegs.GPAPUD.bit.GPIO1 = 0; // Enable pull-up on GPIO1 (EPWM1B)
  GpioCtrlRegs.GPAPUD.bit.GPIO2 = 0; // Enable pull-up on GPIO0 (EPWM2A)
  GpioCtrlRegs.GPAPUD.bit.GPIO3 = 0; // Enable pull-up on GPIO1 (EPWM2B)
  GpioCtrlRegs.GPAPUD.bit.GPIO4 = 0; // Enable pull-up on GPIO0 (EPWM3A)
  GpioCtrlRegs.GPAPUD.bit.GPIO5 = 0; // Enable pull-up on GPIO1 (EPWM3B)

  //
  // Configure ePWM-1 pins using GPIO regs
  // This specifies which of the possible GPIO pins will be ePWM1 functional
  // pins. Comment out other unwanted lines.
  //
  GpioCtrlRegs.GPAMUX1.bit.GPIO0 = 1; // Configure GPIO0 as EPWM1A
  GpioCtrlRegs.GPAMUX1.bit.GPIO1 = 1; // Configure GPIO1 as EPWM1B
  GpioCtrlRegs.GPAMUX1.bit.GPIO2 = 1; // Configure GPIO0 as EPWM2A
  GpioCtrlRegs.GPAMUX1.bit.GPIO3 = 1; // Configure GPIO1 as EPWM2B
  GpioCtrlRegs.GPAMUX1.bit.GPIO4 = 1; // Configure GPIO0 as EPWM3A
  GpioCtrlRegs.GPAMUX1.bit.GPIO5 = 1; // Configure GPIO1 as EPWM3B

  //--------------------------------------------------------------------------------------
  //                EPWM 4~6
  //--------------------------------------------------------------------------------------
  //
  // Enable internal pull-up for the selected pins
  // Pull-ups can be enabled or disabled by the user.
  // This will enable the pullups for the specified pins.
  // Comment out other unwanted lines.
  //
  GpioCtrlRegs.GPAPUD.bit.GPIO6 = 0;  // Enable pull-up on GPIO6 (EPWM4A)
  GpioCtrlRegs.GPAPUD.bit.GPIO7 = 0;  // Enable pull-up on GPIO7 (EPWM4B)
  GpioCtrlRegs.GPAPUD.bit.GPIO8 = 0;  // Enable pull-up on GPIO8 (EPWM5A)
  GpioCtrlRegs.GPAPUD.bit.GPIO9 = 0;  // Enable pull-up on GPIO9 (EPWM5B)
  GpioCtrlRegs.GPAPUD.bit.GPIO10 = 0; // Enable pull-up on GPIO10 (EPWM6A)
  GpioCtrlRegs.GPAPUD.bit.GPIO11 = 0; // Enable pull-up on GPIO11 (EPWM6B)

  //
  // Configure ePWM-1 pins using GPIO regs
  // This specifies which of the possible GPIO pins will be ePWM1 functional
  // pins. Comment out other unwanted lines.
  //
  GpioCtrlRegs.GPAMUX1.bit.GPIO6 = 1;  // Configure GPIO6 as EPWM4A
  GpioCtrlRegs.GPAMUX1.bit.GPIO7 = 1;  // Configure GPIO7 as EPWM4B
  GpioCtrlRegs.GPAMUX1.bit.GPIO8 = 1;  // Configure GPIO8 as EPWM5A
  GpioCtrlRegs.GPAMUX1.bit.GPIO9 = 1;  // Configure GPIO9 as EPWM5B
  GpioCtrlRegs.GPAMUX1.bit.GPIO10 = 1; // Configure GPIO10 as EPWM6A
  GpioCtrlRegs.GPAMUX1.bit.GPIO11 = 1; // Configure GPIO11 as EPWM6B

  //--------------------------------------------------------------------------------------
  //                EPWM TZ
  //--------------------------------------------------------------------------------------
  //  GPIO-12 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX1.bit.GPIO12 = 1; // 0=GPIO,  1=TZ1,  2=CANTX-B,  3=MDX-B
  //  GpioCtrlRegs.GPADIR.bit.GPIO12 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO12 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO12 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-13 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX1.bit.GPIO13 = 1; // 0=GPIO,  1=TZ2,  2=CANRX-B,  3=MDR-B
  //	GpioCtrlRegs.GPADIR.bit.GPIO13 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO13 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO13 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //                        SCIB/HALL Sensor GPIO
  //--------------------------------------------------------------------------------------
  //  GPIO-14 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX1.bit.GPIO14 = 0; // 0=GPIO,  1=TZ3,  2=SCITX-B,  3=MCLKX-B
  GpioCtrlRegs.GPADIR.bit.GPIO14 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO14 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO14 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-15 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX1.bit.GPIO15 = 0; // 0=GPIO,  1=TZ4,  2=SCIRX-B,  3=MFSX-B
  GpioCtrlRegs.GPADIR.bit.GPIO15 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO15 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO15 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //                       CANB TX/RX
  //--------------------------------------------------------------------------------------
  //  GPIO-16 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO16 =
      2; // 0=GPIO,  1=SPISIMO-A,  2=CANTX-B,  3=TZ5
  // GpioCtrlRegs.GPADIR.bit.GPIO16 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO16 = 1;	// uncomment if --> Set Low
  //  initially 	GpioDataRegs.GPASET.bit.GPIO16 = 1;		//
  //  uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //   GPIO-17 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO17 =
      2; // 0=GPIO,  1=SPISOMI-A,  2=CANRX-B,  3=TZ6
  // GpioCtrlRegs.GPADIR.bit.GPIO17 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO17 = 1;	// uncomment if --> Set Low
  //  initially 	GpioDataRegs.GPASET.bit.GPIO17 = 1;		//
  //  uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //                       SCI B
  //--------------------------------------------------------------------------------------
  //  GPIO-18 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO18 =
      2; // 0=GPIO,  1=SPICLK-A,  2=SCITX-B,  3=CANRX-A
  // GpioCtrlRegs.GPADIR.bit.GPIO18 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO18 = 1;	// uncomment if --> Set Low
  //  initially 	GpioDataRegs.GPASET.bit.GPIO18 = 1;		//
  //  uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //   GPIO-19 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO19 =
      2; // 0=GPIO,  1=SPISTE-A,  2=SCIRX-B,  3=CANTX-A
  // GpioCtrlRegs.GPADIR.bit.GPIO19 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO19 = 1;	// uncomment if --> Set Low
  //  initially 	GpioDataRegs.GPASET.bit.GPIO19 = 1;		//
  //  uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------

  /*
  //  GPIO-20 - PIN FUNCTION = --Spare--
          GpioCtrlRegs.GPAMUX2.bit.GPIO20 = 1;	// 0=GPIO,  1=EQEPA-1,  2=MDX-A,
  3=CANTX-B GpioCtrlRegs.GPADIR.bit.GPIO20 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO20 = 1;	// uncomment if --> Set Low
  initially
  //	GpioDataRegs.GPASET.bit.GPIO20 = 1;		// uncomment if --> Set
  High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-21 - PIN FUNCTION = --Spare--
          GpioCtrlRegs.GPAMUX2.bit.GPIO21 = 1;	// 0=GPIO,  1=EQEPB-1,  2=MDR-A,
  3=CANRX-B GpioCtrlRegs.GPADIR.bit.GPIO21 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO21 = 1;	// uncomment if --> Set Low
  initially
  //	GpioDataRegs.GPASET.bit.GPIO21 = 1;		// uncomment if --> Set
  High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-22 - PIN FUNCTION = --Spare--
          GpioCtrlRegs.GPAMUX2.bit.GPIO22 = 0;	// 0=GPIO,  1=EQEPS-1,
  2=MCLKX-A,  3=SCITX-B GpioCtrlRegs.GPADIR.bit.GPIO22 = 0;		//
  1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO22 = 1;	// uncomment if --> Set Low
  initially
  //	GpioDataRegs.GPASET.bit.GPIO22 = 1;		// uncomment if --> Set
  High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-23 - PIN FUNCTION = --Spare--
          GpioCtrlRegs.GPAMUX2.bit.GPIO23 = 1;	// 0=GPIO,  1=EQEPI-1, 2=MFSX-A,
  3=SCIRX-B GpioCtrlRegs.GPADIR.bit.GPIO23 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO23 = 1;	// uncomment if --> Set Low
  initially
  //	GpioDataRegs.GPASET.bit.GPIO23 = 1;		// uncomment if --> Set
  High initially
  //--------------------------------------------------------------------------------------
  */

  //  GPIO-24 - PIN FUNCTION = --Spare--
  // P204 QEP 引脚
  GpioCtrlRegs.GPAMUX2.bit.GPIO24 = 2; // 0=GPIO,  1=ECAP1,  2=EQEPA-2,  3=MDX-B
  GpioCtrlRegs.GPADIR.bit.GPIO24 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO24 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO24 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-25 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO25 = 2; // 0=GPIO,  1=ECAP2,  2=EQEPB-2,  3=MDR-B
  GpioCtrlRegs.GPADIR.bit.GPIO25 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO25 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO25 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-26 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO26 =
      2; // 0=GPIO,  1=ECAP3,  2=EQEPI-2,  3=MCLKX-B
  GpioCtrlRegs.GPADIR.bit.GPIO26 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO26 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO26 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-27 - PIN FUNCTION = --Spare--
  // Motor2 的EN引脚
  GpioCtrlRegs.GPAMUX2.bit.GPIO27 = 0; // 0=GPIO,  1=ECAP4,  2=EQEPS-2, 3=MFSX-B
  GpioCtrlRegs.GPADIR.bit.GPIO27 = 1;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO27 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO27 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-28 - PIN FUNCTION = SCI-RX
  GpioCtrlRegs.GPAMUX2.bit.GPIO28 = 1; // 0=GPIO,  1=SCIRX-A,  2=Resv,  3=Resv
  //	GpioCtrlRegs.GPADIR.bit.GPIO28 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO28 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO28 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-29 - PIN FUNCTION = SCI-TX
  GpioCtrlRegs.GPAMUX2.bit.GPIO29 = 1; // 0=GPIO,  1=SCITXD-A,  2=XA19,  3=Resv
  //	GpioCtrlRegs.GPADIR.bit.GPIO29 = 0;		// 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO29 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO29 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-30 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPAMUX2.bit.GPIO30 = 0; // 0=GPIO,  1=CANRX-A,  2=XA18,  3=Resv
  GpioCtrlRegs.GPADIR.bit.GPIO30 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO30 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPASET.bit.GPIO30 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-31 - PIN FUNCTION = LED2 (for Release 1.1 and up F2833x controlCARDs)
  GpioCtrlRegs.GPAMUX2.bit.GPIO31 = 0; // 0=GPIO,  1=CANTX-A,  2=XA17,  3=Resv
  GpioCtrlRegs.GPADIR.bit.GPIO31 = 1;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPACLEAR.bit.GPIO31 = 1;	// uncomment if --> Set Low
  // initially
  GpioDataRegs.GPASET.bit.GPIO31 = 1; // uncomment if --> Set High initially
  //--------------------------------------------------------------------------------------
  //--------------------------------------------------------------------------------------
  //  GPIO-32 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX1.bit.GPIO32 =
      0; // 0=GPIO,  1=I2C-SDA,  2=SYNCI,  3=ADCSOCA
  GpioCtrlRegs.GPBDIR.bit.GPIO32 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO32 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO32 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-33 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX1.bit.GPIO33 =
      0; // 0=GPIO,  1=I2C-SCL,  2=SYNCO,  3=ADCSOCB
  GpioCtrlRegs.GPBDIR.bit.GPIO33 = 0; // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO33 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO33 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-34 - PIN FUNCTION = LED3 (for Release 1.1 and up F2833x controlCARDs)
  GpioCtrlRegs.GPBMUX1.bit.GPIO34 = 0; // 0=GPIO,  1=ECAP1,  2=Resv,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO34 = 1;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO34 = 1;	// uncomment if --> Set Low
  // initially
  GpioDataRegs.GPBSET.bit.GPIO34 = 1; // uncomment if --> Set High initially
  //--------------------------------------------------------------------------------------
  //--------------------------------------------------------------------------------------
  //  GPIO-35 - PIN FUNCTION = --Spare-- (SCI-TX on R1 F2833x controlCARD)
  GpioCtrlRegs.GPBMUX1.bit.GPIO35 = 0; // 0=GPIO,  1=SCIA-TX,  2=Resv,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO35 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO35 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO35 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-36 - PIN FUNCTION = --Spare-- (SCI-RX on R1 F2833x controlCARD)
  GpioCtrlRegs.GPBMUX1.bit.GPIO36 = 0; // 0=GPIO,  1=SCIA-RX,  2=Resv,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO36 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO36 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO36 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-38 - PIN FUNCTION = LED2 (for Release 1 F2833x controlCARDs)
  GpioCtrlRegs.GPBMUX1.bit.GPIO38 = 0; // 0=GPIO,  1=Resv,  2=Resv,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO38 = 1;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO38 = 1;	// uncomment if --> Set Low
  // initially
  GpioDataRegs.GPBSET.bit.GPIO38 = 1; // uncomment if --> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-39 - PIN FUNCTION = LED3 (for Release 1 F2833x controlCARDs)
  GpioCtrlRegs.GPBMUX1.bit.GPIO39 = 0; // 0=GPIO,  1=Resv,  2=XA16,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO39 = 1;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO39 = 1;	// uncomment if --> Set Low
  // initially
  GpioDataRegs.GPBSET.bit.GPIO39 = 1; // uncomment if --> Set High initially
  //--------------------------------------------------------------------------------------

  //  GPIO-48 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO48 = 0; // 0=GPIO,  1=ECAP5,  2=XD31,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO48 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO48 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO48 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-49 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO49 = 0; // 0=GPIO,  1=ECAP6,  2=XD30,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO49 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO49 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO49 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------

  // P203 的QEP 引脚
  GpioCtrlRegs.GPBMUX2.bit.GPIO50 = 1; // EQEP1A=1   XD29 =2/3
  GpioCtrlRegs.GPBDIR.bit.GPIO50 = 0;  // 1=OUTput,  0=INput

  GpioCtrlRegs.GPBMUX2.bit.GPIO51 = 1; // EQEP1B (I) =1,   XD28 (I/O)  =2/3
  GpioCtrlRegs.GPBDIR.bit.GPIO51 = 0;  // 1=OUTput,  0=INput

  GpioCtrlRegs.GPBMUX2.bit.GPIO53 = 1; // EQEP1I =1,  XD26 (I/O) = 2/3
  GpioCtrlRegs.GPBDIR.bit.GPIO53 = 0;  // 1=OUTput,  0=INput

  //  GPIO-58 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO58 = 0; // 0=GPIO,  1=MCLKR-A,  2=XD21,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO58 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO58 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO58 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-59 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO59 = 0; // 0=GPIO,  1=MFSR-A,  2=XD20,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO59 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO59 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO59 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-60 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO60 = 0; // 0=GPIO,  1=MCLKR-B,  2=XD19,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO60 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO60 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO60 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-61 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO61 = 0; // 0=GPIO,  1=MFSR-B,  2=XD18,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO61 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO61 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO61 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-62 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO62 = 0; // 0=GPIO,  1=SCIRX-C,  2=XD17,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO62 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO62 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO62 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-63 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPBMUX2.bit.GPIO63 = 0; // 0=GPIO,  1=SCITX-C,  2=XD16,  3=Resv
  GpioCtrlRegs.GPBDIR.bit.GPIO63 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPBCLEAR.bit.GPIO63 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPBSET.bit.GPIO63 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------

  //  GPIO-84 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPCMUX2.bit.GPIO84 = 0; // 0=GPIO,  1=GPIO,  2=XA12,  3=Resv
  GpioCtrlRegs.GPCDIR.bit.GPIO84 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPCCLEAR.bit.GPIO84 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPCSET.bit.GPIO84 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-85 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPCMUX2.bit.GPIO85 = 0; // 0=GPIO,  1=GPIO,  2=XA13,  3=Resv
  GpioCtrlRegs.GPCDIR.bit.GPIO85 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPCCLEAR.bit.GPIO85 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPCSET.bit.GPIO85 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-86 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPCMUX2.bit.GPIO86 = 0; // 0=GPIO,  1=GPIO,  2=XA14,  3=Resv
  GpioCtrlRegs.GPCDIR.bit.GPIO86 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPCCLEAR.bit.GPIO86 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPCSET.bit.GPIO86 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------
  //  GPIO-87 - PIN FUNCTION = --Spare--
  GpioCtrlRegs.GPCMUX2.bit.GPIO87 = 0; // 0=GPIO,  1=GPIO,  2=XA15,  3=Resv
  GpioCtrlRegs.GPCDIR.bit.GPIO87 = 0;  // 1=OUTput,  0=INput
  //	GpioDataRegs.GPCCLEAR.bit.GPIO87 = 1;	// uncomment if --> Set Low
  // initially 	GpioDataRegs.GPCSET.bit.GPIO87 = 1;		// uncomment if
  //--> Set High initially
  //--------------------------------------------------------------------------------------

  EDIS; // Disable register access
}

