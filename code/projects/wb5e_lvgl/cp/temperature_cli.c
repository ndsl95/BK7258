#include "temperature_cli.h"

#include <bk_private/bk_cli.h>
#include <components/sensor.h>
#include <math.h>
#include <os/str.h>

#ifdef DASHBOARD_PCB1_2
#include <driver/adc.h>
#include <driver/mailbox_channel.h>
#include <os/os.h>

enum {
    NTC_ADC_SAMPLES = 16,
    NTC_ADC_SETTLING_SAMPLES = 4,
    NTC_ADC_TIMEOUT_MS = 100,
};

/* PCB1_2: 3.3 V -> R38 (39 kOhm) -> P25/ADC1 -> RT1 -> GND. */
static const float ntc_supply_v = 3.3f;
static const float ntc_pullup_ohms = 39000.0f;
static const float ntc_r25_ohms = 10000.0f;
static const float ntc_beta_k = 3380.0f;

static bk_err_t read_ntc_voltage(float *voltage, uint16_t *code)
{
    adc_config_t config = {
        .chan = ADC_1,
        .adc_mode = ADC_CONTINUOUS_MODE,
        .src_clk = ADC_SCLK_XTAL_26M,
        .clk = 203125,
        .saturate_mode = ADC_SATURATE_MODE_3,
        .steady_ctrl = 7,
        .vol_div = ADC_VOL_DIV_4,
    };
    uint16_t samples[NTC_ADC_SAMPLES];
    bk_err_t status = bk_adc_acquire();
    if (status != BK_OK) {
        return status;
    }

    /* The AP startup table maps P25 to RGB LCD_G6. This QSPI1 board uses P25 for ADC1. */
    bk_adc_chan_deinit_gpio(config.chan);
    bk_adc_chan_init_gpio(config.chan);
    status = bk_adc_init(config.chan);
    if (status != BK_OK) {
        goto release;
    }

    status = bk_adc_set_config(&config);
    if (status == BK_OK) {
        status = bk_adc_enable_bypass_clalibration();
    }
    if (status == BK_OK) {
        status = bk_adc_start();
    }
    if (status == BK_OK) {
        status = bk_adc_read_raw(samples, NTC_ADC_SAMPLES, NTC_ADC_TIMEOUT_MS);
        bk_adc_stop();
    }
    if (status == BK_OK) {
        uint32_t sum = 0;
        for (unsigned i = NTC_ADC_SETTLING_SAMPLES; i < NTC_ADC_SAMPLES; ++i) {
            sum += samples[i];
        }
        const unsigned count = NTC_ADC_SAMPLES - NTC_ADC_SETTLING_SAMPLES;
        *code = (sum + count / 2) / count;
        *voltage = bk_adc_data_calculate(*code, config.chan);
    }
    bk_adc_deinit(config.chan);

release:
    bk_adc_chan_deinit_gpio(config.chan);
    bk_adc_release();
    return status;
}

static int format_ntc(char *out, unsigned len)
{
    float voltage = 0.0f;
    uint16_t code = 0;
    bk_err_t status = read_ntc_voltage(&voltage, &code);
    if (status != BK_OK) {
        os_snprintf(out, len, "P25 NTC: unavailable (ADC error %d)", (int)status);
        return 255;
    }
    if (!isfinite(voltage)) {
        os_snprintf(out, len, "P25 NTC: invalid ADC conversion (raw %u)", (unsigned)code);
        return 255;
    }

    const int millivolts = (int)lroundf(voltage * 1000.0f);
    if (voltage > 0.0f && voltage < ntc_supply_v) {
        const float resistance = ntc_pullup_ohms * voltage / (ntc_supply_v - voltage);
        const float kelvin = 1.0f / (1.0f / 298.15f + logf(resistance / ntc_r25_ohms) / ntc_beta_k);
        const float celsius = kelvin - 273.15f;
        if (celsius >= -40.0f && celsius <= 125.0f) {
            os_snprintf(out, len, "P25 NTC: %d C (%d mV, raw %u)",
                        (int)lroundf(celsius), millivolts, (unsigned)code);
            return (int)lroundf(celsius);
        }
    }
    os_snprintf(out, len, "P25 NTC: out of range (%d mV, raw %u)", millivolts, (unsigned)code);
    return 255;
}

#if defined(DASHBOARD_DUAL_PLAYER) && defined(THEME_BENCH)
#if !defined(SELF_CPU)
#error Missing CP mailbox identity
#endif
#include "ride_sim.h"
static unsigned ride_request;
static void ride_cmd(char *out,int len,int argc,char **argv){
 if(argc==2&&argv[1][0]>='0'&&argv[1][0]<='2'&&!argv[1][1])
  __atomic_store_n(&ride_request,1u+(unsigned)(argv[1][0]-'0'),__ATOMIC_RELEASE);
 else os_snprintf(out,len,"ride 0|1|2\r\n");
}
static void ride_loop(void){
 unsigned next_temp=0,next=0,mode=0,start=0,errors=0;
 ride_state r={0};
 char line[80];
 for(;;){
  unsigned now=rtos_get_time();
  unsigned q=__atomic_exchange_n(&ride_request,0,__ATOMIC_ACQUIRE);
  if(q||(mode&&now-start>=45000)){
   if(mode)BK_LOGI("ride","RIDE_TX n=%u failed=%u\r\n",r.seq,errors);
   mode=q?q-1:0;
   start=next=now;errors=0;
   r=ride_init(mode);
   BK_LOGI("ride","RIDE_CPU core=%d mode=%u hz=50\r\n",(int)SELF_CPU,mode);
  }
  if(mode&&(int32_t)(now-next)>=0){
   mb_chnl_cmd_t m={0};
   m.hdr.cmd=0x55;
   ride_step(&r,mode);
   m.param1=(r.seq<<16)|0x5253;
   m.param2=(unsigned)r.speed|((unsigned)r.dv<<16);
   // Five free bits carry the 120 ms velocity prediction in 0.5 km/h units.
   // This is a prefetch hint only. Never modify the measured speed.
   int projected=(r.v100+6*r.accel+250)/500;
   if(projected<0)projected=0;
   if(projected>511)projected=511;
   // Send the signed difference from the current quantised speed.
   int delta=projected-(r.speed+2)/5;
   if(delta< -16)delta=-16;
   if(delta>15)delta=15;
   m.param3=(uint16_t)r.da|(r.turn<<16)|(r.soc<<18)|(mode<<25)|((unsigned)(delta+16)<<27);
   if(mb_chnl_write(MB_CHNL_USB,&m)!=BK_OK)errors++;
   next+=20;
   if((int32_t)(now-next)>=0)next=now+20;
  }
  if((int32_t)(now-next_temp)>=0){
   mb_chnl_cmd_t m={0};
   m.hdr.cmd=0x54;m.param1=0x4e544331;
   m.param2=(uint32_t)format_ntc(line,sizeof(line));
   mb_chnl_write(MB_CHNL_USB,&m);
   next_temp=now+3000;
  }
  int wait=(int32_t)(next-(unsigned)rtos_get_time());
  rtos_delay_milliseconds(mode?(wait>0?wait:1):100);
 }
}
#endif

/* PCB1_2 does not use the SDK USB mailbox. Pass values, never pointers. */
static void publish_ntc(beken_thread_arg_t arg)
{
    char line[80];
    rtos_delay_milliseconds(2000);
#if defined(DASHBOARD_DUAL_PLAYER) && defined(THEME_BENCH)
    ride_loop();
#endif
    for (;;) {
        mb_chnl_cmd_t msg = {0};
        msg.hdr.cmd = 0x54;
        msg.param1 = 0x4e544331;
        msg.param2 = (uint32_t)format_ntc(line, sizeof(line));
        mb_chnl_write(MB_CHNL_USB, &msg);
        rtos_delay_milliseconds(3000);
    }
}
#endif

static void temperature_cmd(char *out, int len, int argc, char **argv)
{
    (void)argv;
    if (argc != 1) {
        os_snprintf(out, len, "Usage: temp\r\n");
        return;
    }

    char chip[48];
    float celsius;
    bk_err_t status = bk_sensor_get_current_temperature(&celsius);
    if (status == BK_OK && isfinite(celsius)) {
        os_snprintf(chip, sizeof(chip), "BK7258 chip: %d C", (int)lroundf(celsius));
    } else {
        os_snprintf(chip, sizeof(chip), "BK7258 chip: temperature unavailable");
    }

#ifdef DASHBOARD_PCB1_2
    char ntc[72];
    format_ntc(ntc, sizeof(ntc));
    os_snprintf(out, len, "%s\r\n%s\r\n", chip, ntc);
#else
    os_snprintf(out, len, "%s\r\n", chip);
#endif
}

int temperature_cli_register(void)
{
    static const struct cli_command command = {
        "temp", "temp - read temperature in C", temperature_cmd,
    };
#ifdef DASHBOARD_PCB1_2
#if defined(DASHBOARD_DUAL_PLAYER) && defined(THEME_BENCH)
    static const struct cli_command drive={"ride","ride 0(stop)|1(city)|2(fast)",ride_cmd};
    cli_register_command(&drive);
#endif
    static beken_thread_t worker;
    if (mb_chnl_open(MB_CHNL_USB, NULL) == BK_OK)
        rtos_create_thread(&worker, BEKEN_DEFAULT_WORKER_PRIORITY, "dash_ntc",
                           (beken_thread_function_t)publish_ntc, 3072, NULL);
#endif
    return cli_register_command(&command);
}
