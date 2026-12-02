#include "nq_buck.h"

DCL_PI buck_CV_pi = PI_DEFAULTS; // Outer Voltage Loop for charching
DCL_PI buck_CC_pi = PI_DEFAULTS; // Inner Current Loop for charging

//DCV Bus
volatile float32_t INV_DCV_sensed_pu;
volatile float32_t INV_DCI_sensed_pu;

//solar current 
volatile float32_t Solar_i_sensed_pu;
volatile float32_t Solar_v_sensed_pu;

//DCV bus
volatile float32_t guiVbus;
volatile float32_t guiVbus_ema;

volatile float32_t guiSolar_i;
volatile float32_t guiSolar_i_ema;
volatile float32_t guiSolar_v;
volatile float32_t guiInv_i;


//
volatile int16_t grid_sync_status; 

//Charging
volatile float32_t solar_I_dynamic_ref;
volatile float32_t buck_pi_out;
volatile float32_t solar_I_limit_pu;

float32_t solar_dutyPU;

//counters
volatile uint32_t SolarChargeAttemptDelay;
uint16_t ema_initialized ;
uint16_t no_solar_counter ;

volatile float32_t save_over_voltage_value;
uint16_t save;

volatile float32_t save_over_voltage_value_2;
uint16_t save_2;

//flags
enum enum_boardStatus boardStatus = boardStatus_Idle;
enum enum_boardState boardState = boardState_UPS_OFF;

void (*Alpha_State_Ptr)(void);  // Base States pointer
void (*A_Task_Ptr)(void);       // State pointer A branch
void (*B_Task_Ptr)(void);       // State pointer B branch
void (*C_Task_Ptr)(void);       // State pointer C branch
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

    // initialize CPU timers
    CpuTimers();

    // Tasks State-machine init
    Alpha_State_Ptr = &A0;
    A_Task_Ptr = &A1;
    B_Task_Ptr = &B1;

    //
    // PinMux and Peripheral Initialization
    //
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC); // disable PWM CLK Counting

    setupBuckPWM(BUCK_PWM1_BASE,BUCK_PWM2_BASE, BUCK_PWM_PERIOD, BUCK_DEADBAND_PWM_COUNT, BUCK_DEADBAND_PWM_COUNT);
    setupPWMgpio();// mattam
    setupProfilingGPIO();
    setupADC();
    setupResetSwitchGPIO();
    setupSwitchGPIO();


     // ==========================================================
    // Initialize Solar Charger Cascaded PI Controllers
    // ==========================================================
    
    // 1. Outer Voltage Loop (Generates Current Command)
    float32_t solar_cv_kp = SOLAR_CV_KP;
    float32_t solar_cv_ki = SOLAR_CV_KI;
    buck_CV_pi.Kp = solar_cv_kp;   
    buck_CV_pi.Ki = solar_cv_ki;
    buck_CV_pi.Umax = 0.0f;
    buck_CV_pi.Umin = 0.0f;   
    buck_CV_pi.i10 = 0.0f;

    // 2. Inner Current Loop (Generates PWM Duty Cycle)
    float32_t solar_cc_kp = SOLAR_CC_KP;
    float32_t solar_cc_ki = SOLAR_CC_KI;
    buck_CC_pi.Kp = solar_cc_kp;  
    buck_CC_pi.Ki = solar_cc_ki;  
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

    while(1)
    {
        (*Alpha_State_Ptr)();   // jump to an Alpha state (A0,B0,...)
    }
}


__interrupt void BuckISR(void)
{
    GPIO_writePin(GPIO_PROFILING1,1);

    Solar_Voltage();
    Solar_Current();
    INV_DCVoltage();
    INV_DCCurrent();
    
    guiSolar_i = Solar_i_sensed_pu * IDC_SOLAR_MAX_SENSE;
    guiVbus = INV_DCV_sensed_pu * VDCBUS_MAX_SENSE; 
    guiSolar_v = Solar_v_sensed_pu * VDC_SOLAR_MAX_SENSE;
    guiInv_i = INV_DCI_sensed_pu * IDC_INV_MAX_SENSE;

    EMAVG_MACRO(guiVbus, guiVbus_ema, (float32_t)0.1); // need to increase this required
    EMAVG_MACRO(guiSolar_i, guiSolar_i_ema, (float32_t)0.08);

    if (grid_sync_status == 1)
    {
        // load supporting code for testing.
        // float32_t load_a = 0.0f;
        // if (guiInv_i_avg > 0.0f)
        // {
        //     load_a = guiInv_i_avg;
        // }
        // float32_t target_pu = (BATT_CHG_MAX_A + load_a) / IDC_SOLAR_MAX_SENSE;
        // if (target_pu > MAX_SOLAR_IDC_PU) target_pu = MAX_SOLAR_IDC_PU;

        // if (solar_I_limit_pu < target_pu) {                 // ramp up slowly (~6.5 A/s)
        //     solar_I_limit_pu += 0.00001f;
        //     if (solar_I_limit_pu > target_pu) solar_I_limit_pu = target_pu;
        // } else {
        //     solar_I_limit_pu = target_pu;                   // come down immediately
        // }
        // buck_CV_pi.Umax = solar_I_limit_pu;

        if (solar_I_limit_pu < MAX_SOLAR_IDC_PU)
        {
            solar_I_limit_pu += 0.00001f; // Takes ~1 seconds to reach 5A at 10kHz
            if (solar_I_limit_pu > MAX_SOLAR_IDC_PU)
            {
                solar_I_limit_pu = MAX_SOLAR_IDC_PU;  //thus section inverter code nte sideil added cheyyanam pinne
            }
            buck_CV_pi.Umax = solar_I_limit_pu;
            if (buck_CV_pi.i10 > buck_CV_pi.Umax) buck_CV_pi.i10 = buck_CV_pi.Umax;   // essential, see below
        }
            // 2. OUTER CV LOOP
        float32_t dc_bus_filtered_pu = guiVbus_ema / VDCBUS_MAX_SENSE;

        solar_I_dynamic_ref = DCL_runPI_C3(&buck_CV_pi, BATTERY_VLIMIT_PU, dc_bus_filtered_pu);

        // // 3. BATTERY FULL CUT-OFF (200mA threshold to prevent reverse discharge)
        // if (solar_I_dynamic_ref < MIN_SOLAR_IDC_PU && solar_I_limit_pu >= target_pu)
        if (solar_I_dynamic_ref < MIN_SOLAR_IDC_PU && solar_I_limit_pu >= MAX_SOLAR_IDC_PU)
        {
            solar_dutyPU = 0.0f;
            buck_CC_pi.i10 = 0.0f;
            grid_sync_status = 2;
        }
        else
        {    
            solar_dutyPU = (DCL_runPI_C3(&buck_CC_pi, solar_I_dynamic_ref, Solar_i_sensed_pu));
        }
        if (solar_dutyPU > BUCK_DUTY_MAX) solar_dutyPU = BUCK_DUTY_MAX;
        if (solar_dutyPU < 0.0f) solar_dutyPU = 0.0f;

        //new section
        // 4. NO-SOLAR / REVERSE-CURRENT GUARD (prevents synchronous FETs discharging battery at night)
        if ((solar_dutyPU > 0.3f) && (guiSolar_i_ema < 0.5f))
        {
            no_solar_counter++;
            if (no_solar_counter >= 500U) // 50 ms at 10 kHz
            {
                no_solar_counter = 0;
                grid_sync_status = 2;
            }
        }
        else
        {
            no_solar_counter = 0;
        }
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, solar_dutyPU);
    }
    else if (grid_sync_status == 2) //for protection during the charging 
    {
        solar_dutyPU = 0.0f;
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, solar_dutyPU);
        buck_CC_pi.i10 = 0.0f;
        buck_CC_pi.i6  = 1.0f;
        buck_CV_pi.i10 = 0.0f;
        buck_CV_pi.i6  = 1.0f;
        solar_I_limit_pu = 0.0f;
        SolarChargeAttemptDelay ++;
        if (SolarChargeAttemptDelay == 6000000) // 10 ,minut wait and reattempt // if 10khz is the frequency // to get 10min make it 6000000
        {
            SolarChargeAttemptDelay = 0;
            grid_sync_status = 1;
        }
    }
    else if (grid_sync_status == 3) 
    {
        solar_dutyPU = 0.0f;
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, solar_dutyPU);
        buck_CC_pi.i10 = 0.0f;
        buck_CV_pi.i10 = 0.0f;
        buck_CV_pi.Umax = 0.0f;
        buck_CC_pi.i6  = 1.0f;
        buck_CV_pi.i6  = 1.0f;
        solar_I_limit_pu = 0.0f;
        if (guiSolar_v >= SOLAR_RESET_V) 
        {
            grid_sync_status = 1;
        }
    }
    else 
    {
        solar_dutyPU = 0.0f;
        updateBuckPWM(BUCK_PWM1_BASE, BUCK_PWM2_BASE, solar_dutyPU);
    }

    DC_UnderVoltageProtection();
    DC_OverVoltageProtection();
    Solar_UnderVoltageReset();
    Solar_OverVoltageProtection();
    solarOverCurrentProtection();

    EPWM_clearEventTriggerInterruptFlag(BUCK_ISR_TRIG_PWM_BASE);
    Interrupt_clearACKGroup(BUCK_ISR_PIE_GROUP_NO);
    GPIO_writePin(GPIO_PROFILING1,0);

}


//=============================================================================
//  STATE-MACHINE SEQUENCING AND SYNCRONIZATION FOR SLOW BACKGROUND TASKS
//=============================================================================

//--------------------------------- SFRAMEWORK --------------------------------
void A0(void)
{
    //
    // loop rate synchronizer for A-tasks
    if(GET_TASK_A_TIMER_OVERFLOW_STATUS == 1)   //controllling factor of this task , check the time and comment it
    {
        CLEAR_TASK_A_TIMER_OVERFLOW_FLAG;   // clear flag
        (*A_Task_Ptr)();        // jump to an A Task (A1,A2,A3,...)
    }

    Alpha_State_Ptr = &B0;      // Comment out to allow only A tasks
}

void B0(void)
{
    // loop rate synchronizer for B-tasks
    if(GET_TASK_B_TIMER_OVERFLOW_STATUS == 1)
    {
        CLEAR_TASK_B_TIMER_OVERFLOW_FLAG;               // clear flag
        (*B_Task_Ptr)();        // jump to a B Task (B1,B2,B3,...)
    }

    Alpha_State_Ptr = &A0;      // back to task A
}

//=============================================================================
//  A - TASKS (executed in every 1 msec)
//=============================================================================

void A1(void)
{

    //-------------------
    //the next time CpuTimer0 'counter' reaches Period value go to A2
    A_Task_Ptr = &A1; // if i have the task A2 then point the pointer to that task since there is no such task we just point to the same task instead so that task will repeat based on the timer0
    //-------------------
}
//=============================================================================
//  B - TASKS (executed in every 5 msec)
//=============================================================================

//----------------------------------------
void B1(void)
//----------------------------------------
{
    updateBoardStatus();
    //
    // the next time CpuTimer1 'counter' reaches Period value go to B2
    B_Task_Ptr = &B2;
}

//----------------------------------------
void B2(void)
//----------------------------------------
{
    switch(boardState)
    {
        case boardState_UPS_OFF:
            grid_sync_status = 0;
            solar_I_limit_pu = 0.0f;
            solar_dutyPU = 0.0f;
            no_solar_counter = 0;
            if (GPIO_readPin(GPIO_INV_SWITCH) == 0) // switch need to be off before dc check 
                {
                    boardState = boardState_CheckDCBus;
                }
            break;
        case boardState_CheckDCBus:
            if(guiVbus_ema > VDCBUS_ABS_MIN && guiVbus < VDCBUS_ABS_MAX) // maximum and minimum voltage should be set here.
            {
                solar_I_limit_pu = 0.0f;
                solar_dutyPU = 0.0f;
                no_solar_counter = 0;
                grid_sync_status = 1;
                EPWM_clearTripZoneFlag(BUCK_PWM1_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST | EPWM_TZ_FLAG_CBC));
                EPWM_clearTripZoneFlag(BUCK_PWM2_BASE, (EPWM_TZ_INTERRUPT | EPWM_TZ_FLAG_OST | EPWM_TZ_FLAG_CBC));
                boardState = boardState_UPS_ON;
            }
            break;
        case boardState_UPS_ON:
            if (GPIO_readPin(GPIO_INV_SWITCH) == 1) // Switch is OFF
            {
                EPWM_forceTripZoneEvent(BUCK_PWM1_BASE, EPWM_TZ_FORCE_EVENT_OST);
                EPWM_forceTripZoneEvent(BUCK_PWM2_BASE, EPWM_TZ_FORCE_EVENT_OST);

                grid_sync_status = 1;
                solar_I_limit_pu = 0.0f;
                solar_dutyPU = 0.0f;
                no_solar_counter = 0;
                boardState = boardState_UPS_OFF;
            }
            else // Switch is ON
            {

            }    
            break;
        case boardState_TripCondition: // if this condition occur then you have to turn off the inverter switch and manually reset every thing and over again like how how start the inverter when it installed
                solar_I_limit_pu = 0.0f;
                solar_dutyPU = 0.0f;
                no_solar_counter = 0;
                grid_sync_status = 0;
                buck_CC_pi.i10 = 0.0f;  buck_CC_pi.i6 = 1.0f;
                buck_CV_pi.i10 = 0.0f;  buck_CV_pi.i6 = 1.0f;
                buck_CV_pi.Umax = 0.0f;
            if (GPIO_readPin(GPIO_RESET_SWITCH) == 0 && GPIO_readPin(GPIO_INV_SWITCH) == 1) // clear the fault and press the reset button after turn of the inverter switch
            {
                boardState = boardState_UPS_OFF;
                boardStatus = boardStatus_Idle;
            }
            // solar section reset
            break;
    }
    B_Task_Ptr = &B1;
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

    //set up trip zone action 
    EPWM_setTripZoneAction(base1, EPWM_TZ_ACTION_EVENT_TZA, EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(base1, EPWM_TZ_ACTION_EVENT_TZB, EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(base2, EPWM_TZ_ACTION_EVENT_TZA, EPWM_TZ_ACTION_LOW);
    EPWM_setTripZoneAction(base2, EPWM_TZ_ACTION_EVENT_TZB, EPWM_TZ_ACTION_LOW);

    EPWM_enableTripZoneSignals(base1, EPWM_TZ_SIGNAL_CBC6);   // CPU halted -> outputs low
    EPWM_enableTripZoneSignals(base2, EPWM_TZ_SIGNAL_CBC6);

    // Clear any spurious trip
    EPWM_clearTripZoneFlag(base1,(EPWM_TZ_FLAG_OST |
                                  EPWM_TZ_FLAG_CBC |
                                  EPWM_TZ_FLAG_DCAEVT1|
                                  EPWM_TZ_FLAG_DCBEVT1));
    EPWM_clearTripZoneFlag(base2,(EPWM_TZ_FLAG_OST |
                                  EPWM_TZ_FLAG_CBC |
                                  EPWM_TZ_FLAG_DCAEVT1|
                                  EPWM_TZ_FLAG_DCBEVT1));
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
    	ASysCtl_disableTemperatureSensor();
		//
		// Set the analog voltage reference selection to internal.
		//
		ASysCtl_setAnalogReferenceInternal( ASYSCTL_VREFHI );
		//
		// Set the internal analog voltage reference selection to 1.65V.
		//
		ASysCtl_setAnalogReference1P65( ASYSCTL_VREFHI );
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
    ADC_setupSOC(INV_DCV_ADC_MODULE, INV_DCV_ADC_SOC_NO_3,
                 INV_DCV_ADC_TRIG_SOURCE,
                 INV_DCV_ADC_PIN, INV_DCV_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(INV_DCV_ADC_MODULE, INV_DCV_ADC_SOC_NO_4,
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
    ADC_setupSOC(SOLAR_I_ADC_MODULE, SOLAR_I_ADC_SOC_NO_3,
                 SOLAR_I_ADC_TRIG_SOURCE,
                 SOLAR_I_ADC_PIN, SOLAR_I_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(SOLAR_I_ADC_MODULE, SOLAR_I_ADC_SOC_NO_4,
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

    //
    //5.DC current sense = C2
    //
    ADC_setupSOC(INV_DCI_ADC_MODULE, INV_DCI_ADC_SOC_NO_1,
                 INV_DCI_ADC_TRIG_SOURCE,
                 INV_DCI_ADC_PIN, INV_DCI_ADC_ACQPS_SYS_CLKS);
    ADC_setupSOC(INV_DCI_ADC_MODULE, INV_DCI_ADC_SOC_NO_2,
                 INV_DCI_ADC_TRIG_SOURCE,
                 INV_DCI_ADC_PIN, INV_DCI_ADC_ACQPS_SYS_CLKS);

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
    INV_DCI_sensed_pu = 0.0f;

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
    guiInv_i = 0.0f;
    guiSolar_v = 0.0f;
    solar_dutyPU = 0.0f;

    SolarChargeAttemptDelay = 0;
    ema_initialized = 0;
    no_solar_counter = 0;

    save_over_voltage_value = 0.0f;
    save = 0;
    save_over_voltage_value_2 = 0.0f;
    save_2 = 0;

    buck_CC_pi.i10 = 0.0f;  buck_CC_pi.i6 = 1.0f;
    buck_CV_pi.i10 = 0.0f;  buck_CV_pi.i6 = 1.0f;
    buck_CV_pi.Umax = 0.0f;
}

void updateBoardStatus(void)
{
    if(EPWM_getTripZoneFlagStatus(BUCK_PWM1_BASE)==0 &&
       EPWM_getTripZoneFlagStatus(BUCK_PWM2_BASE)==0)
    {
        boardStatus = boardStatus_NoFault;
    }
}

void CpuTimers(void)
{
    // Initialize timer period to maximum
    CPUTimer_setPeriod(CPUTIMER0_BASE, DEVICE_SYSCLK_FREQ/1000 ); // 1Khz
    // Initialize timer period to maximum
    CPUTimer_setPeriod(CPUTIMER1_BASE, DEVICE_SYSCLK_FREQ/100 ); // 100Hz

    // Initialize pre-scale counter to divide by 1 (SYSCLKOUT)
    CPUTimer_setPreScaler(CPUTIMER0_BASE, 0);
    // Initialize pre-scale counter to divide by 1 (SYSCLKOUT)
    CPUTimer_setPreScaler(CPUTIMER1_BASE, 0);

    // Make sure timer is stopped
    CPUTimer_stopTimer(CPUTIMER0_BASE);
    CPUTimer_stopTimer(CPUTIMER1_BASE);

    CPUTimer_setEmulationMode(CPUTIMER0_BASE,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    CPUTimer_setEmulationMode(CPUTIMER1_BASE,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);

    // Reload all counter register with period value
    CPUTimer_reloadTimerCounter(CPUTIMER0_BASE);
    CPUTimer_reloadTimerCounter(CPUTIMER1_BASE);

    CPUTimer_resumeTimer(CPUTIMER0_BASE);
    CPUTimer_resumeTimer(CPUTIMER1_BASE);
}

void setupSwitchGPIO(void)
{
    GPIO_setDirectionMode(GPIO_INV_SWITCH, GPIO_DIR_MODE_IN);
    GPIO_setPadConfig(GPIO_INV_SWITCH, GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(GPIO_INV_SWITCH, GPIO_QUAL_6SAMPLE);
    GPIO_setQualificationPeriod(GPIO_INV_SWITCH, 510); 
    GPIO_setPinConfig(GPIO_INV_SWITCH_PIN_CONFIG);
}

void setupResetSwitchGPIO(void)
{
    GPIO_setDirectionMode(GPIO_RESET_SWITCH , GPIO_DIR_MODE_IN);
    GPIO_setPadConfig(GPIO_RESET_SWITCH , GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(GPIO_RESET_SWITCH , GPIO_QUAL_6SAMPLE);
    GPIO_setQualificationPeriod(GPIO_RESET_SWITCH , 510); 
    GPIO_setPinConfig(GPIO_RESET_SWITCH_PIN_CONFIG);
}

//
// End of File
//
