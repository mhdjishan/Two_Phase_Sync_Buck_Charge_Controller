#ifndef ALL_DEFINES_H
#define ALL_DEFINES_H


#include "driverlib.h"
#include "device.h"
#include "board.h"
#include "c2000ware_libraries.h"
#include <math.h>
#include "DCLF32.h"

#define PWMSYSCLOCK_FREQ (120*1000000)

#define BUCK_PWM_SWITCHING_FREQUENCY (70000) // 70 khz
#define BUCK_DEADBAND_US 0.5 // what is the value
#define BUCK_PWM_PERIOD (PWMSYSCLOCK_FREQ)/(BUCK_PWM_SWITCHING_FREQUENCY)
#define BUCK_DEADBAND_PWM_COUNT (int)((float)BUCK_DEADBAND_US*(float)PWMSYSCLOCK_FREQ*(float)0.000001)

#define	CNTRL_ISR_FREQ_RATIO	7
#define ISR_CONTROL_FREQUENCY (BUCK_PWM_SWITCHING_FREQUENCY)/(CNTRL_ISR_FREQ_RATIO)

#define ADC_PU_SCALE_FACTOR  (float32_t)(0.000244140625)

//every things in amps solar current
#define IDC_SOLAR_MAX_SENSE 64.5f
#define IDC_SOLAR_TRIP_LIMIT 50.0f
#define IDC_AVG_SOLAR_TRIP_LIMIT 50.0f
#define MAX_SOLAR_IDC 24.0f
#define MIN_SOLAR_IDC 0.5f
#define MAX_SOLAR_IDC_PU (MAX_SOLAR_IDC / IDC_SOLAR_MAX_SENSE)
#define MIN_SOLAR_IDC_PU (MIN_SOLAR_IDC / IDC_SOLAR_MAX_SENSE)

//
//for battery + load support system
// #define BATT_CHG_MAX_A   25.0f    // max current into the battery
// #define MAX_SOLAR_IDC    35.0f    // max charger output current (was 23/25)
//

//DC voltage related
#define VDCBUS_MAX_SENSE 91.0f
#define VDCBUS_ABS_MIN 10.5f 
#define VDCBUS_MIN_WARNING 10.8f
#define VDCBUS_NORMAL 12.5f
#define VDCBUS_ABS_MAX 14.5f
#define VDCBUS_MAX_BATTERY_CHARGE 13.8f
#define BATTERY_VLIMIT_PU (VDCBUS_MAX_BATTERY_CHARGE/VDCBUS_MAX_SENSE)

//solar voltage
#define VDC_SOLAR_MAX_SENSE 380.0f   //378.3f
#define SOLAR_ABS_MIN 15.0f
#define SOLAR_RESET_V 25.0f
#define SOLAR_ABS_MAX 150.0f


//DC current related
#define IDC_INV_TRIP_LIMIT 350.0f // starting spike und so ith mattendi varum may 2 limit needed  
#define IDC_INV_MAX_SENSE 400.0f

#define BUCK_DUTY_MAX 0.80f

// Retuned for 10 kHz ISR (89.2V voltage base, 64A current base):
// #define SOLAR_CV_KP 1.0f
// #define SOLAR_CV_KI 0.2f
#define SOLAR_CV_KP 0.2f
#define SOLAR_CV_KI 0.02f

#define SOLAR_CC_KP 0.3f  //below 0.1 and above 0.01
#define SOLAR_CC_KI 0.023f 

#define BUCK_ISR_TRIG_PWM_BASE  	 		EPWM6_BASE
#define BUCK_ISR		                	INT_EPWM6

#define BUCK_ISR_PIE_GROUP_NO   			INTERRUPT_ACK_GROUP3 // this may be need to be changed 

#define BUCK_PWM1_BASE 		         EPWM6_BASE
#define BUCK_PWM1_H_GPIO             10
#define BUCK_PWM1_H_GPIO_PIN_CONFIG  GPIO_10_EPWM6_A
#define BUCK_PWM1_L_GPIO             11
#define BUCK_PWM1_L_GPIO_PIN_CONFIG  GPIO_11_EPWM6_B

#define BUCK_PWM2_BASE 		        EPWM7_BASE
#define BUCK_PWM2_H_GPIO             12
#define BUCK_PWM2_H_GPIO_PIN_CONFIG  GPIO_12_EPWM7_A
#define BUCK_PWM2_L_GPIO             13
#define BUCK_PWM2_L_GPIO_PIN_CONFIG  GPIO_13_EPWM7_B

//
//5.DC voltage sense 
//
#define INV_DCV_ADC_MODULE         ADCA_BASE
#define INV_DCV_ADC_SOC_NO_1       ADC_SOC_NUMBER6
#define INV_DCV_ADC_SOC_NO_2       ADC_SOC_NUMBER7
#define INV_DCV_ADC_SOC_NO_3       ADC_SOC_NUMBER8
#define INV_DCV_ADC_SOC_NO_4       ADC_SOC_NUMBER9
#define INV_DCV_ADC_PIN            ADC_CH_ADCIN6
#define INV_DCV_ADC_TRIG_SOURCE    ADC_TRIGGER_EPWM6_SOCA
#define INV_DCV_ADC_ACQPS_SYS_CLKS  50
#define INV_DCV_ADCRESULTREGBASE   ADCARESULT_BASE

//
//6.Solar current sense
//
#define SOLAR_I_ADC_MODULE         ADCA_BASE
#define SOLAR_I_ADC_SOC_NO_1       ADC_SOC_NUMBER0
#define SOLAR_I_ADC_SOC_NO_2       ADC_SOC_NUMBER1
#define SOLAR_I_ADC_SOC_NO_3       ADC_SOC_NUMBER2
#define SOLAR_I_ADC_SOC_NO_4       ADC_SOC_NUMBER3
#define SOLAR_I_ADC_PIN            ADC_CH_ADCIN3
#define SOLAR_I_ADC_TRIG_SOURCE    ADC_TRIGGER_EPWM6_SOCA
#define SOLAR_I_ADC_ACQPS_SYS_CLKS  50
#define SOLAR_I_ADCRESULTREGBASE   ADCARESULT_BASE

//
//7.solar voltage
//
#define SOLAR_V_ADC_MODULE         ADCA_BASE
#define SOLAR_V_ADC_SOC_NO_1       ADC_SOC_NUMBER4
#define SOLAR_V_ADC_SOC_NO_2       ADC_SOC_NUMBER5
#define SOLAR_V_ADC_PIN            ADC_CH_ADCIN2
#define SOLAR_V_ADC_TRIG_SOURCE    ADC_TRIGGER_EPWM6_SOCA
#define SOLAR_V_ADC_ACQPS_SYS_CLKS  50
#define SOLAR_V_ADCRESULTREGBASE   ADCARESULT_BASE

//
//4.DC current sense 
//
#define INV_DCI_ADC_MODULE         ADCC_BASE
#define INV_DCI_ADC_SOC_NO_1       ADC_SOC_NUMBER0
#define INV_DCI_ADC_SOC_NO_2       ADC_SOC_NUMBER1
#define INV_DCI_ADC_PIN            ADC_CH_ADCIN2
#define INV_DCI_ADC_TRIG_SOURCE    ADC_TRIGGER_EPWM1_SOCA
#define INV_DCI_ADC_ACQPS_SYS_CLKS  50
#define INV_DCI_ADCRESULTREGBASE   ADCCRESULT_BASE

#define GPIO_PROFILING1             24
#define GPIO_PROFILING1_SET         GPIO_GPASET_GPIO24
#define GPIO_PROFILING1_CLEAR       GPIO_GPACLEAR_GPIO24
#define GPIO_PROFILING1_PIN_CONFIG  GPIO_24_GPIO24

#define GPIO_INV_SWITCH             40
#define GPIO_INV_SWITCH_PIN_CONFIG  GPIO_40_GPIO40

#define GPIO_RESET_SWITCH           41
#define GPIO_RESET_SWITCH_PIN_CONFIG    GPIO_41_GPIO41

#define GET_TASK_A_TIMER_OVERFLOW_STATUS    CPUTimer_getTimerOverflowStatus(CPUTIMER0_BASE)
#define CLEAR_TASK_A_TIMER_OVERFLOW_FLAG    CPUTimer_clearOverflowFlag(CPUTIMER0_BASE)

#define GET_TASK_B_TIMER_OVERFLOW_STATUS    CPUTimer_getTimerOverflowStatus(CPUTIMER1_BASE)
#define CLEAR_TASK_B_TIMER_OVERFLOW_FLAG    CPUTimer_clearOverflowFlag(CPUTIMER1_BASE)

#define EMAVG_MACRO(in, out, multiplier) out = ((in - out) * multiplier) + out;
#define SORT_SWAP(a, b, temp) if (a > b) { temp = a; a = b; b = temp; }

//DCV Bus
extern volatile float32_t INV_DCV_sensed_pu;
extern volatile float32_t INV_DCI_sensed_pu;

//solar current 
extern volatile float32_t Solar_i_sensed_pu;
extern volatile float32_t Solar_v_sensed_pu;

//
extern volatile int16_t grid_sync_status; 

//DCV bus
extern volatile float32_t guiVbus;
extern volatile float32_t guiVbus_ema;

extern volatile float32_t guiSolar_i;
extern volatile float32_t guiSolar_i_ema;

extern volatile float32_t guiSolar_v;

//Charging
extern volatile float32_t solar_I_dynamic_ref;
extern volatile float32_t buck_pi_out;
extern volatile float32_t solar_I_limit_pu;
//

extern float32_t solar_dutyPU;

//counters
extern volatile uint32_t SolarChargeAttemptDelay;
extern uint16_t ema_initialized ;
extern uint16_t no_solar_counter ;

extern volatile float32_t save_over_voltage_value;
extern uint16_t save;
extern volatile float32_t save_over_voltage_value_2;
extern uint16_t save_2;

enum enum_boardStatus {
    boardStatus_Idle = 0,
    boardStatus_NoFault = 1,
    boardStatus_OverCurrentTrip = 2,
    boardStatus_EmulatorStopTrip = 3,
    boardStatus_DCoverVoltageTrip = 4,
    boardStatus_DCunderVoltageTrip = 5,
    boardStatus_ACoverCurrentTrip = 6,
    boardStatus_DCoverChargingCurrentTrip = 7,
    boardStatus_OverTemperatureTrip = 8,
    boardStatus_LOWbatteryStandbyMode = 9,
    boardStatus_OverLoadTrip = 10,
    boardStatus_DCoverSolarVoltageTrip = 11,
    boardStatus_DCoverSolarCurrentTrip = 12,
};
extern enum enum_boardStatus boardStatus;

enum enum_boardState {
    boardState_UPS_OFF = 0,
    boardState_CheckDCBus = 1,
    boardState_SenseCheck = 2,
    boardState_UPS_ON = 3,
    boardState_TripCondition = 4,
};
extern enum enum_boardState boardState;

void setupBuckPWM(uint32_t base1, uint32_t base2, uint16_t pwm_period_ticks,
                      uint16_t pwm_dbred_ticks, uint16_t pwm_dbfed_ticks);
void setupPWMgpio(void);
void setupProfilingGPIO(void);
void setupADCtrigg(void);
void setupADC(void);
void initGlobalVariables(void);
void updateBoardStatus(void);
void CpuTimers(void);
void setupResetSwitchGPIO(void);
void setupSwitchGPIO(void);

void A0(void);  //state A0
void B0(void);  //state B0
void A1(void);  //state A1
void B1(void);  //state B1
void B2(void);  // state B2

#ifdef _FLASH
#pragma CODE_SECTION(BuckISR, ".TI.ramfunc");
#endif
#pragma INTERRUPT (BuckISR, HPI)
interrupt void BuckISR(void);

static inline void INV_DCVoltage()
{
    // uint16_t raw_DCV_soc1 = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_1);
    // uint16_t raw_DCV_soc2 = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_2); 
    // float32_t avg_DCV_raw = (float32_t)(raw_DCV_soc1 + raw_DCV_soc2) * 0.5f;
    // INV_DCV_sensed_pu = avg_DCV_raw * ADC_PU_SCALE_FACTOR;

    uint16_t s[4];
    s[0] = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_1);  
    s[1] = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_2);
    s[2] = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_3); 
    s[3] = ADC_readResult(INV_DCV_ADCRESULTREGBASE, INV_DCV_ADC_SOC_NO_4);

        // Fast inline sorting network for 4 elements to find the median
    uint16_t temp;
    SORT_SWAP(s[0], s[1], temp);
    SORT_SWAP(s[2], s[3], temp);
    SORT_SWAP(s[0], s[2], temp);
    SORT_SWAP(s[1], s[3], temp);
    SORT_SWAP(s[1], s[2], temp);

    float32_t avg_DCV_raw = (float32_t)(s[1] + s[2]) * 0.5f;    
    INV_DCV_sensed_pu = avg_DCV_raw * ADC_PU_SCALE_FACTOR;
}

static inline void Solar_Current()
{
    // uint16_t raw_Solar_i_soc1 = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_1);
    // uint16_t raw_Solar_i_soc2 = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_2);
    // float32_t avg_Solar_i_raw = (float32_t)(raw_Solar_i_soc1 + raw_Solar_i_soc2) * 0.5f;
    // Solar_i_sensed_pu = avg_Solar_i_raw * ADC_PU_SCALE_FACTOR;

    uint16_t s[4];
    s[0] = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_1);  
    s[1] = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_2); 
    s[2] = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_3); 
    s[3] = ADC_readResult(SOLAR_I_ADCRESULTREGBASE, SOLAR_I_ADC_SOC_NO_4); 

    // Fast inline sorting network for 4 elements to find the median
    uint16_t temp;
    SORT_SWAP(s[0], s[1], temp);
    SORT_SWAP(s[2], s[3], temp);
    SORT_SWAP(s[0], s[2], temp);
    SORT_SWAP(s[1], s[3], temp);
    SORT_SWAP(s[1], s[2], temp);

    // Average ONLY the middle two samples (s[1] and s[2]). 
    float32_t avg_Solar_i_raw = (float32_t)(s[1] + s[2]) * 0.5f;
    Solar_i_sensed_pu = avg_Solar_i_raw * ADC_PU_SCALE_FACTOR;
}

static inline void Solar_Voltage()
{
    uint16_t raw_Solar_v_soc1 = ADC_readResult(SOLAR_V_ADCRESULTREGBASE, SOLAR_V_ADC_SOC_NO_1);
    // Solar_v_sensed_pu = (float32_t)(raw_Solar_v_soc1) * (ADC_PU_SCALE_FACTOR);
    uint16_t raw_Solar_v_soc2 = ADC_readResult(SOLAR_V_ADCRESULTREGBASE, SOLAR_V_ADC_SOC_NO_2); 
    float32_t avg_Solar_v_raw = (float32_t)(raw_Solar_v_soc1 + raw_Solar_v_soc2) * 0.5f;
    Solar_v_sensed_pu = avg_Solar_v_raw * ADC_PU_SCALE_FACTOR;
}

static inline void INV_DCCurrent()
{
    uint16_t raw_DCI_soc1 = ADC_readResult(INV_DCI_ADCRESULTREGBASE, INV_DCI_ADC_SOC_NO_1);
    uint16_t raw_DCI_soc2 = ADC_readResult(INV_DCI_ADCRESULTREGBASE, INV_DCI_ADC_SOC_NO_2); 
    float32_t avg_DCI_raw = (float32_t)(raw_DCI_soc1 + raw_DCI_soc2) * 0.5f;
    INV_DCI_sensed_pu = avg_DCI_raw * ADC_PU_SCALE_FACTOR;
}

static inline void updateBuckPWM(uint32_t base1, uint32_t base2, float32_t duty)
{
    // Convert float duty to hardware timer ticks
    float32_t tbprd = (float32_t)EPWM_getTimeBasePeriod(base1);
    //sice up-down counter
    uint16_t cmpa_val = (uint16_t)(tbprd * duty);

    // Write to CMPA. Because of your Deadband setup, this automatically pulses 
    // the bottom FETs to charge the inductor, and flips the top FETs ON to 
    // synchronously pass the boosted voltage to the battery!
    EPWM_setCounterCompareValue(base1, EPWM_COUNTER_COMPARE_A, cmpa_val);
    EPWM_setCounterCompareValue(base2, EPWM_COUNTER_COMPARE_A, cmpa_val);
}

static inline void DC_UnderVoltageProtection()
{
    if (boardState == boardState_UPS_ON) 
    {
        if(guiVbus_ema <= VDCBUS_ABS_MIN)
        {
            EPWM_forceTripZoneEvent(BUCK_PWM1_BASE,EPWM_TZ_FORCE_EVENT_OST);
            EPWM_forceTripZoneEvent(BUCK_PWM2_BASE,EPWM_TZ_FORCE_EVENT_OST);
            boardStatus = boardStatus_DCunderVoltageTrip;
            boardState = boardState_TripCondition;
                solar_I_limit_pu = 0.0f;
                solar_dutyPU = 0.0f;
                no_solar_counter = 0;
                grid_sync_status = 0;

        }
    }
}

static inline void DC_OverVoltageProtection() // REQUIRED 2 LIAR OF PROTECTION ONE FOR WIND BACK ONE FOR ABSOLUTE TRIP
{
    if(guiVbus_ema >= VDCBUS_ABS_MAX)
    {
        EPWM_forceTripZoneEvent(BUCK_PWM1_BASE,EPWM_TZ_FORCE_EVENT_OST);
        EPWM_forceTripZoneEvent(BUCK_PWM2_BASE,EPWM_TZ_FORCE_EVENT_OST);
        boardStatus = boardStatus_DCoverVoltageTrip;
        boardState = boardState_TripCondition;
        save_over_voltage_value_2 = guiVbus_ema;
        if (save == 0)
        {
            save_over_voltage_value = guiVbus_ema;
            save = 1;
            save_2 = 1;
        }
            solar_I_limit_pu = 0.0f;
            solar_dutyPU = 0.0f;
            no_solar_counter = 0;
            grid_sync_status = 0;
    }
}

static inline void Solar_UnderVoltageReset()
{
    if ((boardState != boardState_TripCondition) && (guiSolar_v <= SOLAR_ABS_MIN))
    {
            grid_sync_status = 3;
            solar_I_limit_pu = 0.0f;
            no_solar_counter = 0;
    }
}

static inline void Solar_OverVoltageProtection()
{
    if(guiSolar_v >= SOLAR_ABS_MAX)
    {
        EPWM_forceTripZoneEvent(BUCK_PWM1_BASE,EPWM_TZ_FORCE_EVENT_OST);
        EPWM_forceTripZoneEvent(BUCK_PWM2_BASE,EPWM_TZ_FORCE_EVENT_OST);
        boardStatus = boardStatus_DCoverSolarVoltageTrip;
        boardState = boardState_TripCondition;
            solar_I_limit_pu = 0.0f;
            solar_dutyPU = 0.0f;
            no_solar_counter = 0;
            grid_sync_status = 0;
    }
}

static inline void solarOverCurrentProtection()
{
    if (guiSolar_i >= IDC_SOLAR_TRIP_LIMIT)
    {
        EPWM_forceTripZoneEvent(BUCK_PWM1_BASE,EPWM_TZ_FORCE_EVENT_OST);
        EPWM_forceTripZoneEvent(BUCK_PWM2_BASE,EPWM_TZ_FORCE_EVENT_OST);
        boardStatus = boardStatus_DCoverSolarCurrentTrip;
        boardState = boardState_TripCondition;
            solar_I_limit_pu = 0.0f;
            solar_dutyPU = 0.0f;
            no_solar_counter = 0;
            grid_sync_status = 0;
    }
}
//    // also we need low solar current sudden stop // cmpss lite use that
#endif

// #define BATT_CHG_TRIP_A         30.0f   // into the battery, sustained (limit is 25 A)
// #define BATT_CHG_TRIP_SAMPLES   2000U   // 200 ms
// #define RUNAWAY_VL_V            3.0f    // average volts across the inductors
// #define RUNAWAY_SAMPLES         5U      // 0.5 ms
// #define DEADTIME_DUTY_LOSS      0.035f  // time_deadband × fsw = 0.5 µs × 70 kHz

// extern volatile float32_t runawayVlMax;   // define in your .c file; watch it in CCS

// static inline void tripBuck(enum enum_boardStatus why)
// {
//     EPWM_forceTripZoneEvent(BUCK_PWM1_BASE, EPWM_TZ_FORCE_EVENT_OST);
//     EPWM_forceTripZoneEvent(BUCK_PWM2_BASE, EPWM_TZ_FORCE_EVENT_OST);
//     if (boardState != boardState_TripCondition)
//     {
//         boardStatus = why;
//         boardState  = boardState_TripCondition;
//     }
//     solar_I_limit_pu = 0.0f;
//     solar_dutyPU     = 0.0f;
//     no_solar_counter = 0;
//     grid_sync_status = 0;
// }

// // // Sustained converter overcurrent: the 35 A limit should never be exceeded for long.
// // static inline void solarAvgOverCurrentProtection(void)
// // {
// //     // static uint16_t cnt = 0;
// //     if (guiSolar_i_ema >= IDC_AVG_TRIP_A)
// //     {
// //         if (cnt < no_of_samples) 
// //         {
// //           cnt ++ ;
// //         }
// //         else
// //         {
// //             tripBuck(boardStatus_DCoverSolarCurrentTrip);
// //             cnt = 0 ;
// //         }
// //     }
// // }

// // Battery charge overcurrent: charger current minus load current.
// // Catches a wrong load reading or a bad limit calculation.
// // static inline void batteryChargeOverCurrentProtection(void)
// // {
// //     // give a samples counter for conformation
// //     static uint16_t cnt = 0;
// //     float32_t ibatt = guiSolar_i_ema - guiInv_i_avg;   // into the battery
// //     if (ibatt >= BATT_CHG_TRIP_A)
// //     {
// //         tripBuck(boardStatus_DCoverChargingCurrentTrip);
// //     }
// // }

// //
// // Current-runaway check (independent of the current sensor).
// // In steady state (duty - deadtime loss) * Vin ~= Vbat. If the average voltage
// // across the inductors stays high, the current is ramping up fast: either the
// // current sensor is wrong, or the input recovered while the duty was high.
// // Watch runawayVlMax during normal charging first, then set RUNAWAY_VL_V
// // a couple of volts above the highest value you see.
// //
// static inline void currentRunawayCheck(void)
// {
//     static uint16_t cnt = 0;
//     float32_t vl = (solar_dutyPU - DEADTIME_DUTY_LOSS) * guiSolar_v - guiVbus;
//     uint16_t active = (grid_sync_status == 1) ? 1U : 0U;
//     if (active && (vl > runawayVlMax))
//     {
//         runawayVlMax = vl; // Watch runawayVlMax during normal charging first, then set RUNAWAY_VL_V
//     }
//     if (active && (vl > RUNAWAY_VL_V))
//     {
//         if (cnt < no_of_samples) 
//         {
//           cnt ++ ;
//         }
//         else
//         {
//             tripBuck(boardStatus_OverCurrentTrip);
//             cnt = 0 ;
//         }  
//     }
// }

