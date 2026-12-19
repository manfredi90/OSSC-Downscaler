# mkgen.py <repo> <out.c>: register generator using the firmware's own code
import sys,re
R,O=sys.argv[1],sys.argv[2]
av=open(R+'/software/sys_controller/av_controller.c').read()
a=av.index('    // Set input params'); b=av.index('    sc->hv_in_config = hv_in_config;')
body=av[a:b]
pm=av[av.index('void program_mode()'):]
src=r'''
#include "video_modes.c"
#include "sc_config_regs.h"
static struct {uint32_t iv_x, iv_y;} shm0 = {0,0}, *shmask_data_arr_ptr = &shm0;
static struct {uint32_t offset; uint32_t size; uint8_t mode;} lc_cfg_arr[16];
static uint8_t sl_def_iv_x, sl_def_iv_y, hdmitx_rgb_limited;
static vm_proc_config_t vm_conf;
static void pack(avconfig_t *avconfig, mode_data_t *vm_in, mode_data_t *vm_out, uint32_t *o) {
    int i;
    hv_config_reg hv_in_config = {.data=0}; hv_config2_reg hv_in_config2 = {.data=0}; hv_config3_reg hv_in_config3 = {.data=0};
    hv_config_reg hv_out_config = {.data=0}; hv_config2_reg hv_out_config2 = {.data=0}; hv_config3_reg hv_out_config3 = {.data=0};
    xy_config_reg xy_out_config = {.data=0}; xy_config2_reg xy_out_config2 = {.data=0}; misc_config_reg misc_config = {.data=0};
    sl_config_reg sl_config = {.data=0}; sl_config2_reg sl_config2 = {.data=0}; sl_config3_reg sl_config3 = {.data=0};
''' + body + r'''
    o[0]=hv_in_config.data; o[1]=hv_in_config2.data; o[2]=hv_in_config3.data; o[3]=hv_out_config.data; o[4]=hv_out_config2.data; o[5]=hv_out_config3.data;
    o[6]=xy_out_config.data; o[7]=xy_out_config2.data; o[8]=misc_config.data; o[9]=sl_config.data; o[10]=sl_config2.data; o[11]=sl_config3.data;
}
int main(int argc, char **argv) {
    int i, out, ar, smp, n=0;
    memcpy(video_modes_plm, video_modes_plm_default, sizeof(video_modes_plm));
    for (i=0; i<num_video_modes_plm; i++)
     for (out=0; out<2; out++) for (ar=0; ar<3; ar++) for (smp=0; smp<2; smp++) {
        avconfig_t cc; mode_data_t vin, vout; uint32_t o[12]; int r; static char last[256]; char key[256];
        memset(&cc,0,sizeof(cc)); cc.ds_native=1; cc.ds_hpos=cc.ds_vpos=cc.ds_width=SIGNED_NUMVAL_ZERO; cc.ds_csync=3; cc.mask_br=8; cc.sl_altern=1;
        cc.ds_480i=out; cc.ds_720p_ar=ar; cc.ds_i2p=smp;
        if (getenv("FLK")) cc.ds_flicker=atoi(getenv("FLK"));
        if (getenv("VPH")) cc.ds_vphase=atoi(getenv("VPH"));
        if (getenv("VBOFF")) cc.ds_vblend_off=atoi(getenv("VBOFF"));
        memset(&vin,0,sizeof(vin)); memset(&vout,0,sizeof(vout)); memset(&vm_conf,0,sizeof(vm_conf));
        vin.timings.v_hz_x100 = video_modes_plm_default[i].timings.v_hz_x100;
        vin.timings.v_total = video_modes_plm_default[i].timings.v_total;
        vin.timings.h_synclen = video_modes_plm_default[i].timings.h_synclen;
        vin.timings.interlaced = video_modes_plm_default[i].timings.interlaced;
        r = get_pure_lm_mode(&cc, &vin, &vout, &vm_conf);
        if (r != i) continue;
        if (!vm_conf.ds_lb_layout && !vm_conf.ds_vdec) continue;
        snprintf(key,256,"%d %s %d %d %d %d %d %d %d %d %d",i,vout.name,vm_conf.x_size,vm_conf.x_rpt,vm_conf.ds_lb_stride,vm_conf.ds_pll_m,vm_conf.ds_pll_n,vm_conf.ds_pll_c,vout.timings.h_total,vout.timings.v_total,vm_conf.ds_lb_rgb);
        if (!strcmp(key,last)) continue; strcpy(last,key);
        pack(&cc, &vin, &vout, o);
        {
            const mode_data_t *src = &video_modes_plm_default[i];
            uint32_t h_hz = ((uint32_t)vin.timings.v_hz_x100*src->timings.v_total/100)/(src->timings.interlaced?2:1);
            uint32_t pll_h_total = (vm_conf.h_skip+1) * vin.timings.h_total + (((vm_conf.h_skip+1) * vin.timings.h_total_adj * 5 + 50) / 100);
            uint32_t srcht = src->timings.h_total;
            fprintf(stdout, "%d|%s|%s|%s|out=%d ar=%d smp=%d|", n++, src->name, vout.name, vout.timings.interlaced?"I":"P", out, ar, smp);
            fprintf(stdout, "%u %u %u %u %u %u %u %u|", pll_h_total, src->timings.v_total, src->timings.interlaced,
                    (src->timings.h_synclen*pll_h_total + srcht/2)/srcht, src->timings.v_synclen, h_hz, vm_conf.h_skip, vm_conf.ds_pll_n ? 1 : 0);
            fprintf(stdout, "%u %u %u|", vm_conf.ds_pll_n, vm_conf.ds_pll_m, vm_conf.ds_pll_c);
            for (int k=0;k<12;k++) fprintf(stdout, "%08x ", o[k]);
            int lpn = vm_conf.ds_vdec+1, lpd = 1;
#ifdef DS_HD
            { avconfig_t c2 = cc; mode_data_t v2 = video_modes_plm[i]; const ds_mode_t *mm = find_ds_mode(&c2, &video_modes_plm[i], &v2);
              if (mm && mm->up16) { lpn = 15; lpd = 16; } else if (mm && mm->w43 && (mm->vdec == 3)) { lpn = 4; lpd = 3; } else if (mm && mm->bob) { lpn = 1; lpd = 1; } }
#endif
            fprintf(stdout, "|%d %d|", lpn, lpd);
            fprintf(stdout, "%u %u %u %u %u %u %u %u %u\n", vm_conf.y_start_lb, vm_conf.ds_vdec, vm_conf.x_start_lb, vm_conf.x_size, vm_conf.x_rpt, vm_conf.ds_lb_rgb, vm_conf.ds_lb_slots, vm_conf.ds_lb_stride, vm_conf.y_size);
        }
     }
    return 0;
}
'''
open(O,'w').write(src)
