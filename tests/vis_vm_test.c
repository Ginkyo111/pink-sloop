/* SPDX-License-Identifier: GPL-3.0-only */
/* vis_vm.c: each game and visualiser given (tools/pkv.py makes them) runs 40 s under a turned knob and struck keys without
 * being stopped; then the same with bytes broken at random (built with AddressSanitizer: no access outside its memory) */
#define UI_PAGES_HARNESS_ONLY
#include "ui_pages_test.c"
static uint32_t rs = 1;
static uint32_t rn(uint32_t n) { rs ^= rs << 13, rs ^= rs >> 17, rs ^= rs << 5; return rs % n; }
static uint32_t shots(uint32_t n)
{
    uint32_t most = 0;
    while (n--) {
        if (rn(3) == 0) vm_knob[0] = (int16_t)(rn(5) - 2);
        vm_keys = 0, fm1_in.notes = rn(9) ? 0 : 1u << rn(27);
        vs.kick = (uint8_t)rn(256), vs.snare = (uint8_t)rn(256), vs.flash[rn(4)] = 8, vs.bar[rn(32)] = (int16_t)rn(1001), vs.lvl[rn(5)] = (int16_t)rn(1001);
        vs.free_q8 += 14, fm1_ms += 33;
        vm_scene();
        if (vm_used > most) most = vm_used;
        if (vm_state != 1u) return 0;
    }
    return most;
}
int main(int argc, char **argv)
{
    int i, j, k;
    vs.scale = 9000, vis_style |= 1u;
    for (i = 1; i < argc; i++) {
        uint8_t *b = calloc(1, 4096 + 17000), *c = calloc(1, 4096 + 17000);        /* (the flash goes on after the sector) */
        char what[96];
        uint32_t n, most;
        FILE *f = fopen(argv[i], "rb");
        n = (uint32_t)fread(b, 1, 4096, f), fclose(f);
        vm_mod = b, vm_state = 0;
        most = vm_ok(b, n) ? shots(1200) : 0;
        snprintf(what, sizeof what, "%s: %u bytes, %u of work at most", (char *)b + 10, n, most);
        check(most && most < 150000u, what);
        for (j = 0; j < 12; j++) {
            memcpy(c, b, n);
            for (k = 0; k < 1 + j; k++)
                c[VM_HEAD + rn(n - VM_HEAD)] = (uint8_t)rn(256);
            vm_mod = c, vm_state = 0, shots(20);
        }
        free(b), free(c);
    }
    return fails != 0;
}
