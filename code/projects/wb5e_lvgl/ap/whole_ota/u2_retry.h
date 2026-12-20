#pragma once
// Single maintenance worker, reset on every authenticated install.
typedef struct {
    unsigned hz,written,skipped,retries,checks,unstable,read_errors;
    bool failed;
} u2_stats;
static u2_stats u2;
enum { U2_SECTORS=(BASE_BYTES+4095)/4096+(ANIM_BYTES+4095)/4096 };

static unsigned u2_total=U2_SECTORS;
static void u2_progress(void){
    char note[88];
    unsigned pct=(u2.written+u2.skipped)*100/u2_total;
    snprintf(note,sizeof note,"Animation  %u%%\nRetries  %u\nKeep power on",pct,u2.retries);
    ota_progress(note);
}

// Driver errors identify the 2 KiB transaction. A conflicting pair identifies
// the exact first differing byte. Do not reuse either sample after a conflict.
static int u2_sample(unsigned addr,uint8_t *dst,unsigned *at){
    for(unsigned i=0;i<4096;i+=2048){
        *at=addr+i;
        int rc=bms_spi_nor_read(*at,dst+i,2048);
        if(rc){
            u2.read_errors++;
            return rc;
        }
    }
    return 0;
}

static bool u2_sector(unsigned addr,const uint8_t *data,unsigned n){
    // Keep the intended image (including any untouched tail) across failed writes.
    bool prepared=false;
    for(unsigned attempt=1;attempt<=3;attempt++){
        const char *op="clock";
        unsigned at=addr;
        int rc=0;
        if(attempt>1){
            unsigned target=attempt==2?3250000:1000000;
            u2.retries++;
            u2_progress();
            if(target<u2.hz){
                rc=bms_spi_nor_set_clock(target);
                if(rc)goto error;
                u2.hz=target;
            }
        }
        op="ready";
        if(attempt>1||!(u2.written+u2.skipped))rc=bms_spi_nor_wait_ready();
        if(rc)goto error;
        if(!prepared){
            op="read";
            rc=u2_sample(addr,original,&at);
            if(rc)goto error;
            unsigned diff=0;
            while(diff<n&&original[diff]==data[diff])diff++;
            if(diff<n||attempt>1){
                op="confirm";
                u2.checks++;
                rc=u2_sample(addr,updated,&at);
                if(rc)goto error;
                for(unsigned i=0;i<4096;i++){
                    if(original[i]!=updated[i]){
                        u2.unstable++;
                        op="unstable";at=addr+i;rc=-1;
                        goto error;
                    }
                }
            }
            if(diff==n){
                u2.skipped++;
                goto confirmed;
            }
            LOGI("OTA_U2 confirmed sector=%x diff=%x hz=%u\r\n",addr,addr+diff,u2.hz);
            memcpy(updated,data,n);
            memcpy(updated+n,original+n,4096-n);
            prepared=true;
        }
        op="erase";at=addr;
        rc=bms_spi_nor_erase_image_sector(addr);
        if(rc)goto error;
        op="program";
        for(unsigned i=0;i<4096;i+=256){
            at=addr+i;
            rc=bms_spi_nor_program_page(at,updated+i,256);
            if(rc)goto error;
        }
        op="readback";
        rc=u2_sample(addr,original,&at);
        if(rc)goto error;
        for(unsigned i=0;i<4096;i++){
            if(original[i]!=updated[i]){
                op="mismatch";at=addr+i;rc=-1;
                goto error;
            }
        }
        u2.written++;
confirmed:
        if(attempt>1)LOGI("OTA_U2 recovered addr=%x attempt=%u hz=%u\r\n",addr,attempt,u2.hz);
        unsigned count=u2.skipped+u2.written;
        if(count==u2_total||count*20/u2_total!=(count-1)*20/u2_total)u2_progress();
        return true;
error:
        LOGI("OTA_U2 error op=%s addr=%x rc=%d attempt=%u hz=%u unstable=%u read_errors=%u\r\n",
             op,at,rc,attempt,u2.hz,u2.unstable,u2.read_errors);
    }
    u2.failed=true;
    return false;
}
