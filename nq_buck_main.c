#include "nq_buck.h"

DCL_PI buck_CV_pi = PI_DEFAULTS; // Outer Voltage Loop for charching
DCL_PI buck_CC_pi = PI_DEFAULTS; // Inner Current Loop for charging

//DCV Bus
volatile float32_t INV_DCV_sensed_pu;

//solar current 
volatile float32_t Solar_i_sensed_pu;
volatile float32_t Solar_v_sensed_pu;

//DCV bus
volatile float32_t guiVbus;
volatile float32_t guiVbus_ema;

volatile float32_t guiSolar_i;
volatile float32_t guiSolar_i_ema;
volatile float32_t guiSolar_v;


//
volatile int16_t grid_sync_status; 

//Charging
volatile float32_t solar_I_dynamic_ref;
volatile float32_t buck_pi_out;
volatile float32_t solar_I_limit_pu;

float32_t solar_dutyPU;

//counters
volatile uint32_t SolarChargeAttemptDelay;
//
// Main
//
void main(void)
{

    //
    // Initialize device clock and peripherals
    //
    Device_init();

    //
    // Disable pin locks and enable internal pull-ups.
    //
    Device_initGPIO();

    //
    // Initialize PIE and clear PIE registers. Disables CPU interrupts.
    //
    Interrupt_initModule();

    //
    // Initialize the PIE vector table with pointers to the shell Interrupt
    // Service Routines (ISR).
    //
    Interrupt_initVectorTable();

    //
    // PinMux and Peripheral Initialization
    //
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC); // disable PWM CLK Counting

    setupBuckPWM(BUCK_PWM1_BASE,BUCK_PWM2_BASE, BUCK_PWM_PERIOD, BUCK_DEADBAND_PWM_COUNT, BUCK_DEADBAND_PWM_COUNT);
    setupPWMgpio();// mattam
    setupProfilingGPIO();
    setupADC();


     // ==========================================================
    // Initialize Solar Charger Cascaded PI Controllers
    // ==========================================================
    
    // 1. Outer Voltage Loop (Generates Current Command)
    buck_CV_pi.Kp = 0.4f;   
    buck_CV_pi.Ki = 0.001f;
    buck_CV_pi.Umax = 0.0f;
    buck_CV_pi.Umin = 0.0f;   
    buck_CV_pi.i10 = 0.0f;

    // 2. Inner Current Loop (Generates PWM Duty Cycle)
    buck_CC_pi.Kp = 0.2f;  
    buck_CC_pi.Ki = 0.0015f;  
    buck_CC_pi.Umax = BUCK_DUTY_MAX;
    buck_CC_pi.Umin = 0.0f;
    buck_CC_pi.i10 = 0.0f;
    // Enable PWM Clocks

    initGlobalVariables();

    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);  // enable PWM CLK Counting

    setupADCtrigg();


    //PWM1 INT is used to trigger the ISR
    Interrupt_register(BUCK_ISR, &BuckISR);

    // INT on PRD event
    EPWM_setInterruptSource(BUCK_ISR_TRIG_PWM_BASE,EPWM_INT_TBCTR_PERIOD); // change here if you see see any distortion on the peak of the sine wave = piont no 1/5
    EPWM_setInterruptEventCount(BUCK_ISR_TRIG_PWM_BASE,CNTRL_ISR_FREQ_RATIO);
    EPWM_enableInterrupt(BUCK_ISR_TRIG_PWM_BASE);
    EPWM_clearEventTriggerInterruptFlag(BUCK_ISR_TRIG_PWM_BASE);
    Interrupt_clearACKGroup(BUCK_ISR_PIE_GROUP_NO);
    Interrupt_enable(BUCK_ISR);

    EINT;  // Enable Global interrupt INTM
    ERTM;  // Enable Global realtime interrupt DBGM

    grid_sync_status = 1 ;

    while(1)
    {
        
    }
}


__interrupt void BuckISR(void)
{
    GPIO_writePin(GPIO_PROFILING1,1);

    static uint16_t ema_initialized = 0;
    static uint16_t no_solar_counter = 0;

    Solar_Voltage();
    Solar_Current();
    INV_DCVoltage();
    
    guiSolar_i = Solar_i_sensed_pu * IDC_SOLAR_MAX_SENSE;
    guiVbus = INV_DCV_sensed_pu * VDCBUS_MAX_SENSE; 
    guiSolar_v = Solar_v_sensed_pu * VDC_SOLAR_MAX_SENSE;
    if (ema_initialized == 0U)
    {
        guiVbus_ema = guiVbus;
        ema_initialized = 1U;
    }
    else
    {
        EMAVG_MACRO(guiVbus, guiVbus_ema, (float32_t)0.05);
        EMAVG_MACRO(guiSolar_i, guiSolar_i_ema, (float32_t)0.05);
    }

    if (grid_sync_status == 1)
    {
        if (solar_I_limit_pu < MAX_SOLAR_IDC_PU)
        {
            solar_I_limit_pu += 0.00001f; // Takes ~1 seconds to reach 5A at 10kHz
            if (solar_I_limit_pu > MAX_SOLAR_IDC_PU)
            {
                solar_I_limit_pu = MAX_SOLAR_IDC_PU;  //thus section inverter code nte sideil added cheyyanam pinne
            }
            buck_CV_pi.Umax = solar_I_limit_pu; 
        }
            // 2. OUTER CV LOOP
        float32_t dc_bus_filtered_pu = guiVbus_ema / VDCBUS_MAX_SENSE;
        solar_I_dynamic_ref = DCL_runPI_C1(&buck_CV_pi, BATTERY_VLIMIT_PU, dc_bus_filtered_pu);
                
         // 3. BATTERY FULL CUT-OFF (200mA threshold to prevent reverse discharge)
        if (solar_I_dynamic_ref < MIN_SOLAR_IDC_PU && solar_I_limit_pu >= MAX_SOLAR_IDC_PU)
        {
            solar_dutyPU = 0.0f;
            buck_CC_pi.i10 = 0.0f; 
            grid_sync_status = 2;
        }
        else
        {    
            solar_dutyPU = DCL_runPI_C1(&buck_CC_pi, solar_I_dynamic_ref, Solar_i_sensed_pu);
        }
        if (solar_dutyPU > BUCK_DUTY_MAX) solar_dutyPU = BUCK_DUTY_MAX;
        if (solar_dutyPU < 0.0f) solar_dutyPU = 0.0f;

        //new section
        // 4. NO-SOLAR / REVERSE-CURRENT GUARD (prevents synchronous FETs discharging battery at night)
        if ((solar_dutyPU > 0.35f) && (guiSolar_i < 0.5f))
        {
            no_solar_counter++;
            if (no_solar_counter >= 500U) // 50 ms at 10 kHz
            {
                solar_dutyPU = 0.0f;
                no_solar_counter = 0;
                grid_sync_status = 2;
            }
        }
        else
        {
            no_solar_counter = 0;
        }
        ///////////////
        solar_dutyPU = 0.3f;
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, solar_dutyPU);
    }
    else if (grid_sync_status == 2) //for protection during the charging 
    {
        solar_dutyPU = 0.0f;
        buck_CC_pi.i10 = 0.0f;
        buck_CV_pi.i10 = 0.0f;
        solar_I_limit_pu = 0.0f;
        SolarChargeAttemptDelay ++;
        if (SolarChargeAttemptDelay == 6000000) // 10 ,minut wait and reattempt // if 10khz is the frequency
        {
            SolarChargeAttemptDelay = 0;
            grid_sync_status = 1;
        }
    }
    else if (grid_sync_status == 3) 
    {
        solar_dutyPU = 0.0f;
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, 0.0f);
        buck_CC_pi.i10 = 0.0f;
        buck_CV_pi.i10 = 0.0f;
        buck_CV_pi.Umax = 0.0f;
        solar_I_limit_pu = 0.0f;
    }

    EPWM_clearEventTriggerInterruptFlag(BUCK_ISR_TRIG_PWM_BASE);
    Interrupt_clearACKGroup(BUCK_ISR_PIE_GROUP_NO);
    GPIO_writePin(GPIO_PROFILING1,0);

}

void setupBuckPWM(uint32_t base1, uint32_t base2, uint16_t pwm_period_ticks,
                      uint16_t pwm_dbred_ticks, uint16_t pwm_dbfed_ticks)
{
    EPWM_setPeriodLoadMode(base1,EPWM_PERIOD_SHADOW_LOAD);
    EPWM_setTimeBasePeriod(base1,pwm_period_ticks >>1);
    EPWM_setTimeBaseCounter(base1,0);
    EPWM_setPhaseShift(base1,0);
    EPWM_setTimeBaseCounterMode(base1,EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(base1,EPWM_CLOCK_DIVIDER_1,EPWM_HSCLOCK_DIVIDER_1);

    EPWM_setPeriodLoadMode(base2,EPWM_PERIOD_SHADOW_LOAD);
    EPWM_setTimeBasePeriod(base2,pwm_period_ticks >>1);
    EPWM_setTimeBaseCounter(base2,0);
    EPWM_setPhaseShift(base2,0);
    EPWM_setTimeBaseCounterMode(base2,EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setClockPrescaler(base2,EPWM_CLOCK_DIVIDER_1,EPWM_HSCLOCK_DIVIDER_1);
    //
    // Counter Compare Submodule Registers
    //
    EPWM_setCounterCompareValue(base1,EPWM_COUNTER_COMPARE_A,0); // set duty 0% initially
    EPWM_setCounterCompareShadowLoadMode(base1,EPWM_COUNTER_COMPARE_A,EPWM_COMP_LOAD_ON_CNTR_ZERO);

    EPWM_setCounterCompareValue(base2,EPWM_COUNTER_COMPARE_A,0); // set duty 0% initially

    //
    // set shadow load for base2
    //
    EPWM_setCounterCompareShadowLoadMode(base2, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO);

    //
    // Action Qualifier SubModule Registers
    //

    //
    // to start don't configure the PWM to do anything
    //
    HWREGH(base1 + EPWM_O_AQCTLA) = 0 ;
    HWREGH(base2 + EPWM_O_AQCTLA) = 0 ;
    HWREGH(base1 + EPWM_O_AQCTLB) = 0 ;
    HWREGH(base2 + EPWM_O_AQCTLB) = 0 ;

    //
    // CTR = CMPA@Down , clear
    //

    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A, 
                    EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
    EPWM_setActionQualifierAction(base1, EPWM_AQ_OUTPUT_A, 
                    EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);

    // Leg 2 (Phase B) - Behaves exactly the same, but receives inverted math later
    EPWM_setActionQualifierAction(base2, EPWM_AQ_OUTPUT_A, 
                    EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
    EPWM_setActionQualifierAction(base2, EPWM_AQ_OUTPUT_A, 
                    EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA); 
    //
    // Active high complementary PWMs - Set up the deadband
    //
    EPWM_setDeadBandCounterClock(base1,EPWM_DB_COUNTER_CLOCK_FULL_CYCLE);
    EPWM_setRisingEdgeDelayCount(base1, pwm_dbred_ticks);
    EPWM_setFallingEdgeDelayCount(base1, pwm_dbfed_ticks); // Fixed: use dbfed
    EPWM_setDeadBandDelayMode(base1,EPWM_DB_RED,true);
    EPWM_setDeadBandDelayMode(base1,EPWM_DB_FED,true);
    EPWM_setRisingEdgeDeadBandDelayInput(base1,EPWM_DB_INPUT_EPWMA);
    EPWM_setFallingEdgeDeadBandDelayInput(base1,EPWM_DB_INPUT_EPWMA);
    EPWM_setDeadBandDelayPolarity(base1,EPWM_DB_FED,EPWM_DB_POLARITY_ACTIVE_LOW);
    EPWM_setDeadBandDelayPolarity(base1,EPWM_DB_RED,EPWM_DB_POLARITY_ACTIVE_HIGH);

    EPWM_setDeadBandCounterClock(base2,EPWM_DB_COUNTER_CLOCK_FULL_CYCLE);
    EPWM_setRisingEdgeDelayCount(base2, pwm_dbred_ticks);
    EPWM_setFallingEdgeDelayCount(base2, pwm_dbfed_ticks); // Fixed: use dbfed
    EPWM_setDeadBandDelayMode(base2,EPWM_DB_RED,true);
    EPWM_setDeadBandDelayMode(base2,EPWM_DB_FED,true);
    EPWM_setRisingEdgeDeadBandDelayInput(base2,EPWM_DB_INPUT_EPWMA);
    EPWM_setFallingEdgeDeadBandDelayInput(base2,EPWM_DB_INPUT_EPWMA);
    EPWM_setDeadBandDelayPolarity(base2,EPWM_DB_FED,EPWM_DB_POLARITY_ACTIVE_LOW);
    EPWM_setDeadBandDelayPolarity(base2,EPWM_DB_RED,EPWM_DB_POLARITY_ACTIVE_HIGH);

    //
    // configure PWM 1 as master and Phase 2 as slaves and let it
    // pass the sync in pulse from PWM1
    //
    EPWM_disablePhaseShiftLoad(base1);
    EPWM_enableSyncOutPulseSource(base1, EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);

    // (Note: On F28004x, use SysCtl_setSyncInputConfig(SYSCTL_SYNC_IN_EPWM7, SYSCTL_SYNC_IN_SRC_EPWM6SYNCOUT))
    EPWM_setSyncInPulseSource(base2, EPWM_SYNC_IN_PULSE_SRC_SYNCOUT_EPWM6);   // Route EPWM6 sync-out into EPWM7 sync-in
    // EPWM_SetSync
    EPWM_enablePhaseShiftLoad(base2);
    EPWM_enableSyncOutPulseSource(base2, EPWM_SYNC_OUT_PULSE_ON_SOFTWARE);
    EPWM_setPhaseShift(base2, (pwm_period_ticks >> 1)); // 180 deg = half of full period = TBPRD = (pwm_period_ticks >> 1),
    EPWM_setCountModeAfterSync(base2, EPWM_COUNT_MODE_DOWN_AFTER_SYNC);
}

void setupPWMgpio(void)
{
    GPIO_setDirectionMode(BUCK_PWM1_H_GPIO,GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(BUCK_PWM1_H_GPIO,GPIO_PIN_TYPE_STD); // disable pull up
    GPIO_setPinConfig(BUCK_PWM1_H_GPIO_PIN_CONFIG);

    GPIO_setDirectionMode(BUCK_PWM1_L_GPIO,GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(BUCK_PWM1_L_GPIO,GPIO_PIN_TYPE_STD); // disable pull up
    GPIO_setPinConfig(BUCK_PWM1_L_GPIO_PIN_CONFIG);

    GPIO_setDirectionMode(BUCK_PWM2_H_GPIO,GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(BUCK_PWM2_H_GPIO,GPIO_PIN_TYPE_STD); // disable pull up
    GPIO_setPinConfig(BUCK_PWM2_H_GPIO_PIN_CONFIG);

    GPIO_setDirectionMode(BUCK_PWM2_L_GPIO,GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(BUCK_PWM2_L_GPIO,GPIO_PIN_TYPE_STD); // disable pull up
    GPIO_setPinConfig(BUCK_PWM2_L_GPIO_PIN_CONFIG);
}

void setupProfilingGPIO(void)
{
    GPIO_setDirectionMode(GPIO_PROFILING1,GPIO_DIR_MODE_OUT);
    GPIO_setQualificationMode(GPIO_PROFILING1,GPIO_QUAL_ASYNC);
    GPIO_setPinConfig(GPIO_PROFILING1_PIN_CONFIG);
}


void setupADC(void)
{
    ADC_setOffsetTrimAll(ADC_REFERENCE_INTERNAL, ADC_REFERENCE_3_3V);
    ADC_setVREF(ADCA_BASE, ADC_REFERENCE_INTERNAL, ADC_REFERENCE_3_3V);
    //
    //Set ADCCLK divider to /2.
    //
    ADC_setPrescaler(ADCA_BASE, ADC_CLK_DIV_3_0);
    ADC_enableConverter(ADCA_BASE);
    DEVICE_DELAY_US(1000);


    //
    //4.DC voltage sense = A6
    //
    GPIO_setAnalogMode(228U, GPIO_ANALOG_ENABLED);
    ADC_setupSOC(INV_DCV_ADC_MODULE, INV_DCV_ADC_SOC_NO_1,
                 INV_DCV_ADC_TRIG_SOURCE,
                 INV_DCV_ADC_PIN, INV_DCV_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(INV_DCV_ADC_MODULE, INV_DCV_ADC_SOC_NO_2,
                 INV_DCV_ADC_TRIG_SOURCE,
                 INV_DCV_ADC_PIN, INV_DCV_ADC_ACQPS_SYS_CLKS);
    //
    //6.solar  current sense = A3
    //
    GPIO_setAnalogMode(242U, GPIO_ANALOG_ENABLED);
    ADC_setupSOC(SOLAR_I_ADC_MODULE, SOLAR_I_ADC_SOC_NO_1,
                 SOLAR_I_ADC_TRIG_SOURCE,
                 SOLAR_I_ADC_PIN, SOLAR_I_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(SOLAR_I_ADC_MODULE, SOLAR_I_ADC_SOC_NO_2,
                 SOLAR_I_ADC_TRIG_SOURCE,
                 SOLAR_I_ADC_PIN, SOLAR_I_ADC_ACQPS_SYS_CLKS);
    //
    //7.solar Volatge sense = A2
    //
    GPIO_setAnalogMode(224U, GPIO_ANALOG_ENABLED);
    ADC_setupSOC(SOLAR_V_ADC_MODULE, SOLAR_V_ADC_SOC_NO_1,
                 SOLAR_V_ADC_TRIG_SOURCE,
                 SOLAR_V_ADC_PIN, SOLAR_V_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(SOLAR_V_ADC_MODULE, SOLAR_V_ADC_SOC_NO_2,
                 SOLAR_V_ADC_TRIG_SOURCE,
                 SOLAR_V_ADC_PIN, SOLAR_V_ADC_ACQPS_SYS_CLKS);

}

void setupADCtrigg(void)
{
    EPWM_setADCTriggerSource(BUCK_ISR_TRIG_PWM_BASE, EPWM_SOC_A, EPWM_SOC_TBCTR_ZERO); 
    EPWM_setADCTriggerEventPrescale(BUCK_ISR_TRIG_PWM_BASE, EPWM_SOC_A, CNTRL_ISR_FREQ_RATIO); // adc is triggered at 10khz
    EPWM_enableADCTrigger(BUCK_ISR_TRIG_PWM_BASE, EPWM_SOC_A);
}

void initGlobalVariables(void)
{
    //DCV Bus
    INV_DCV_sensed_pu = 0.0f;

    //solar current 
    Solar_i_sensed_pu = 0.0f;
    Solar_v_sensed_pu = 0.0f;

    //
    grid_sync_status = 0; 

    //Charging
    solar_I_dynamic_ref = 0.0f;
    buck_pi_out = 0.0f;
    solar_I_limit_pu = 0.0f;

    //DCV bus
    guiVbus = 0.0f;
    guiVbus_ema = 0.0f;
    guiSolar_i_ema = 0.0f;
    guiSolar_i = 0.0f;
    guiSolar_v = 0.0f;
    solar_dutyPU = 0.0f;

    SolarChargeAttemptDelay = 0;
}

//
// End of File
//
