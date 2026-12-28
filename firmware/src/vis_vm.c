/* SPDX-License-Identifier: GPL-3.0-only */
/* Pink Sloop: a visualiser and a game put on the machine by the app, in the place of PANTHERE and of ROUTE (jeux/README.md). Each is a small
 * program (3,840 bytes at most, flash objects OBJ_VIS2, OBJ_VIS) for the machine below: a stack of 32 numbers, 2 KiB of memory, no
 * address outside them, no pointer, a limit of work a picture. It draws in a picture of 240 x 240 points, a byte a point: a hue
 * (0..15) and its light (0 black .. 11 the colour itself .. 15 nearly white), kept from a picture to the next.
 * Header: "PKV1", its version 1, 0, the entries of start and draw (u16), 14 characters of name, 16 colours (RGB565) */
#define VM_HEAD 56u
#define VM_WORK 400000u
#define VM_FB ((uint8_t *)cv_px)
static struct { int32_t v[512], s[32], z[3]; uint16_t r[16]; } vm __attribute__((section(".lowram")));
static const uint8_t *vm_mods[4];                   /* the programs, in the flash: the visualiser (0: none, PANTHERE), the game (ROUTE), -, the look (by an object's id ^ 13) */
#define vm_mod vm_mods[vis_style & 1u]              /* the one of the scene shown (SELECT) */
static uint8_t vm_state;                            /* 0 to be started, 1 it runs, 2 it was stopped (too long: ROUTE) */
static int16_t vm_knob[4];                          /* turned since the last picture */
static uint16_t vm_pal[16];
static uint32_t vm_used, vm_keys, vm_new, vm_ms, vm_dt, vm_seed = 77777u;
#define vm_lut ((uint32_t *)(void *)(main_scratch.st + sizeof main_scratch.vis))       /* (the snapshot is before it) */
_Static_assert(sizeof main_scratch.vis + 1024u <= sizeof main_scratch.st, "the colours fit in the scratch");
_Static_assert(240u * 240u + 1920u <= CV_MAX * 2u, "the picture and two strips of two rows fit the canvas");

UI_SMALL static int vm_ok(const uint8_t *p, uint32_t len)
{
    return len > VM_HEAD && len <= 4096u - 256u && p[0] == 'P' && p[1] == 'K' && p[2] == 'V' && p[3] == '1' && p[4] == 1u;
}
static int vm_on(void) { return vm_mod && vm_state < 2u; }

/* (x, y) .. a text of the program's or a number (s 0), dots of z points; x from -100 down: its middle at -x */
UI_SMALL __attribute__((noinline)) static void vm_text(int32_t x, int32_t y, const uint8_t *s, int32_t z, int32_t c)
{
    int32_t n = 0, gx, gy;
    while (n < 30 && s[n])
        n++;
    if (x <= -100)
        x = -x - n * z * 4;
    for (; n--; s++, x += 8 * z) {
        const uint8_t *g = look_font + glyph(*s) * 13u;
        for (gy = 0; gy < 13; gy++)
            for (gx = 0; gx < 8; gx++)
                if (g[gy] << gx & 128)
                    cv_rect(x + gx * z, y + gy * z, z, z, (uint16_t)c);
    }
}
/* the order in which 4 x 4 points take the next light, 0..15: a gradient's grain */
static int32_t vm_grain(uint32_t x, uint32_t y)
{
    x ^= y;
    return (int32_t)((x & 1u) << 3 | (y & 1u) << 2 | (x & 2u) | (y & 2u) >> 1);
}
UI_SMALL static int32_t vm_in(uint32_t i)
{
    if (i >= 64u)
        return vis_l[i & 511u] * 256 / (vs.scale | 1);
    if (i >= 32u)
        return clamp((vs.bar[i - 32u] - 340) / 6, 0, 100);
    if (i >= 8u && i < 12u)
        return vm_knob[i - 8u];
    if (i >= 12u && i < 17u)
        return clamp((vs.lvl[i - 12u] - 400) / 6, 0, 100);
    if (i >= 20u && i < 24u)
        return vs.flash[i - 20u];
    switch (i) {
    case 0: return (int32_t)vm_dt;
    case 1: return (int32_t)vis_beat_q8();
    case 2: return song.playing;
    case 3: return vs.kick;
    case 4: return vs.snare;
    case 5: return (int32_t)vm_new;
    case 6: return (int32_t)vm_keys;
    default: return song.g[G_BPM];
    }
}
/* what the program asks of the machine: how many numbers it gives (+ 16: one comes back) */
enum { VS_CLS, VS_RECT, VS_LINE, VS_DISC, VS_PGET, VS_QUAD, VS_TEXT, VS_NUM, VS_SPR, VS_FADE, VS_GROW, VS_GLOW, VS_GRAD, VS_SIN,
       VS_RND, VS_SQRT, VS_IN, VS_PAL, VS_SCR, VS_ZOOM, VS_N };
static const uint8_t VS_ARGS[VS_N] = {1, 96 + 5, 64 + 5, 32 + 4, 18, 128 + 9, 5, 5, 5, 1, 1, 32 + 5, 96 + 7, 17, 17, 17, 17, 2, 1, 3};
UI_SMALL __attribute__((noinline)) static uint32_t vm_sys(uint32_t k, uint32_t sp)
{
    int32_t a[9], i, x, y, r = 0, n;
    uint8_t *fb = VM_FB;
    char b[12];
    if (k >= VS_N)
        return sp;
    n = VS_ARGS[k] & 15;
    sp -= (uint32_t)n;
    for (i = 0; i < n; i++)
        a[i] = vm.s[(sp + (uint32_t)i) & 31u];
    if (k <= VS_DISC || k == VS_GRAD)               /* (no line nor box without end) */
        for (i = 0; i < 4 && i < n; i++)
            a[i] = clamp(a[i], -2000, 2000);
    y = VS_ARGS[k] >> 5;                            /* 1 a point and its reach, 2 two points, 3 a box, 4 four points */
    if (vm.z[2] && y) {
        /* drawn larger, vm.z[2] / 256, about the point z[0], z[1]: that many of the numbers are places, x y x y */
        r = y > 3 ? 8 : y > 1 ? 4 : 2, x = y == 3;           /* (a box by its two corners: no gap between two side by side) */
        if (x)
            a[2] += a[0], a[3] += a[1];
        for (i = 0; i < r; i++)
            y = vm.z[i & 1], a[i] = y + ((a[i] - y) * vm.z[2] >> 8);
        if (x)
            a[2] -= a[0], a[3] -= a[1];
        if (r == 2)
            a[2] = a[2] * vm.z[2] >> 8;
        r = 0;
    }
    switch (k) {
    case VS_CLS: memset(fb, a[0], 240u * 240u); break;
    case VS_RECT: cv_rect(a[0], a[1], a[2], a[3], (uint16_t)a[4]); break;
    case VS_LINE: cv_line(a[0], a[1], a[2], a[3], (uint16_t)a[4]); break;
    case VS_DISC:
        n = clamp(a[2], 0, 300);
        for (y = -n; y <= n; y++) {
            x = (int32_t)jg_isqrt((uint32_t)(n * n + n - y * y));
            cv_rect(a[0] - x, a[1] + y, 2 * x + 1, 1, (uint16_t)a[3]);
        }
        break;
    case VS_PGET: r = (uint32_t)a[0] < 240u && (uint32_t)a[1] < 240u ? fb[a[1] * 240 + a[0]] : 0; break;
    case VS_QUAD: {
        int32_t px[4], py[4];
        for (i = 0; i < 4; i++)
            px[i] = clamp(a[2 * i], -2000, 2000) * 16, py[i] = clamp(a[2 * i + 1], -2000, 2000) * 16;
        vis_poly(px, py, 4, (uint16_t)a[8]);
        break;
    }
    case VS_NUM: fmt_int(b, a[2]); vm_text(a[0], a[1], (const uint8_t *)b, a[3], a[4]); break;
    case VS_TEXT: vm_text(a[0], a[1], vm_mod + (a[2] & 4095), a[3], a[4]); break;
    case VS_SPR: {                                  /* w, h, then rows of 2 bits a point: 0 nothing, 1..3 darker .. the colour */
        const uint8_t *s = vm_mod + (a[0] & 4095);
        int32_t w = s[0], z = a[3] < 0 ? -a[3] : a[3];
        for (y = 0; y < s[1]; y++)
            for (x = 0; x < w; x++) {
                int32_t v = s[2 + y * ((w + 3) >> 2) + (x >> 2)] >> (2 * (x & 3)) & 3;
                if (v)
                    cv_rect(a[1] + (a[3] < 0 ? w - 1 - x : x) * z, a[2] + y * z, z, z, (uint16_t)(a[4] - (3 - v) * 4));
            }
        break;
    }
    case VS_FADE:
        n = (a[0] & 15) * 0x01010101;
        for (i = 0; i < 240 * 60; i++) {            /* (four points at a time: those lighter than that keep the rest) */
            uint32_t *p = (uint32_t *)(void *)fb + i, m = (((*p & 0x0F0F0F0Fu) + 0x0F0F0F0Fu - (uint32_t)n) >> 4 & 0x01010101u) * 255u;
            *p = (*p & m) - ((uint32_t)n & m);
        }
        break;
    case VS_GROW:                                   /* the picture grows from its middle, k / 256 of it filling all: from the outside in */
        n = clamp(a[0], 128, 255);
        for (i = 0; i < 120; i++) {
            int32_t d = ((119 - i) * n) >> 8, j, e, q;
            for (q = 0; q < 2; q++) {
                uint8_t *to = fb + (q ? 239 - i : i) * 240, *of = fb + (q ? 120 + d : 119 - d) * 240;
                for (j = 0; j < 120; j++)
                    e = ((119 - j) * n) >> 8, to[j] = of[119 - e], to[239 - j] = of[120 + e];
            }
        }
        break;
    case VS_GLOW:                                   /* a soft light: x, y, radius, hue, the light in its middle */
        n = clamp(a[2], 1, 120), x = (1 << 20) / (n * n) * a[4], r = 65536u / ((uint32_t)a[4] * 16u + 1u);     /* (no division for each point) */
        for (y = -n; y <= n; y++) {
            uint32_t X = (uint32_t)(a[0] - n), Y = (uint32_t)(a[1] + y);
            if (Y < 240u)
                for (i = -n; i <= n; i++, X++) {
                    int32_t l = n * n - i * i - y * y;
                    if (l <= 0 || X >= 240u)
                        continue;
                    l = l * x >> 16;                /* 1/16 of a light */
                    l = (int32_t)((uint32_t)(l * l) * r >> 16) + vm_grain(X, Y) >> 4;
                    if (l > 15)
                        l = 15;
                    if (l > (fb[Y * 240u + X] & 15))
                        fb[Y * 240u + X] = (uint8_t)(a[3] << 4 | l);
                }
        }
        r = 0;
        break;
    case VS_GRAD:                                   /* x, y, w, h, hue, light at the top, at the foot (1/16 of a light) */
        for (y = 0; y < a[3]; y++) {
            uint32_t X, Y = (uint32_t)(a[1] + y), e = (uint32_t)clamp(a[0] + a[2], 0, 240);
            n = a[5] + (a[6] - a[5]) * y / a[3];
            for (i = 0; i < 4; i++)                 /* (a row is four points over and over) */
                b[i] = (char)(a[4] << 4 | clamp((n + vm_grain((uint32_t)i, Y)) >> 4, 0, 15));
            for (X = (uint32_t)(a[0] < 0 ? 0 : a[0]); Y < 240u && X < e; X++)
                fb[Y * 240u + X] = (uint8_t)b[X & 3u];
        }
        break;
    case VS_SIN: r = isin((uint32_t)a[0]) >> 7; break;
    case VS_RND:
        vm_seed ^= vm_seed << 13, vm_seed ^= vm_seed >> 17, vm_seed ^= vm_seed << 5;
        r = a[0] > 0 ? (int32_t)((vm_seed >> 1) % (uint32_t)a[0]) : 0;
        break;
    case VS_SQRT: r = a[0] > 0 ? (int32_t)jg_isqrt((uint32_t)a[0]) : 0; break;
    case VS_IN: r = vm_in((uint32_t)a[0]); break;
    case VS_ZOOM: vm.z[0] = a[0], vm.z[1] = a[1], vm.z[2] = a[2]; break;
    case VS_PAL: vm_pal[a[0] & 15] = (uint16_t)a[1]; break;
    case VS_SCR:                                    /* the mix as a record under the hand, moved by a[0] / 1024 of a turn (33 a minute); not asked again: let go */
        if (punch.req < 0 || punch.scr) {
            punch.st += clamp(a[0], -999, 999) * (78 << 12);
            punch.scr = a[0] > 999 ? 1 : 100;       /* (73 ms; 1000: let go now) */
            punch.req = PX_RWD;
        }
        break;
    }
    if (VS_ARGS[k] & 16)
        vm.s[sp++ & 31u] = r;
    return sp;
}
/* the program from pc: 1 it came to its end, 0 too long */
UI_SMALL __attribute__((noinline)) static uint32_t vm_exec(uint32_t pc)
{
    const uint8_t *m = vm_mod;
    uint32_t sp = 0, rp = 0, left = VM_WORK;
    int32_t *S = vm.s;
#define VM_B(i) m[(pc + (i)) & 4095u]
#define VM_W (VM_B(0) | (uint32_t)VM_B(1) << 8)
    while (--left) {
        uint32_t op = VM_B(0);
        int32_t a, b;
        pc++;
        if (op < 0x40u) {                           /* a number of the memory */
            S[sp++ & 31u] = vm.v[op];
            continue;
        }
        if (op < 0x60u) {
            vm.v[op - 0x40u] = S[--sp & 31u];
            continue;
        }
        if (op < 0x80u) {
            S[sp++ & 31u] = (int32_t)op - 0x60;
            continue;
        }
        if (op >= 0xC0u) {
            sp = vm_sys(op - 0xC0u, sp);
            continue;
        }
        b = S[(sp - 1u) & 31u];
        if (op >= 0xA0u) {
            a = S[(sp -= 2u) & 31u];
            switch (op) {
            case 0xA0: a += b; break;
            case 0xA1: a -= b; break;
            case 0xA2: a *= b; break;
            case 0xA3: a = b == -1 ? -a : b ? a / b : 0; break;
            case 0xA4: a = b == -1 || !b ? 0 : a % b; break;
            case 0xA5: a &= b; break;
            case 0xA6: a |= b; break;
            case 0xA7: a ^= b; break;
            case 0xA8: a = (int32_t)((uint32_t)a << (b & 31)); break;
            case 0xA9: a >>= b & 31; break;
            case 0xAA: a = a == b; break;
            case 0xAB: a = a != b; break;
            case 0xAC: a = a < b; break;
            case 0xAD: a = a <= b; break;
            case 0xAE: a = a < b ? a : b; break;
            case 0xAF: a = a > b ? a : b; break;
            case 0xB0: a = a * b >> 8; break;
            case 0xB1: ((uint8_t *)vm.v)[a & 2047] = (uint8_t)b; continue;
            case 0xB2: vm.v[a & 511] = b; continue;
            }
            S[sp++ & 31u] = a;
            continue;
        }
        switch (op) {
        case 0x80: S[sp++ & 31u] = vm.v[VM_B(0)]; pc++; break;
        case 0x81: vm.v[VM_B(0)] = b; sp--, pc++; break;
        case 0x82: S[sp++ & 31u] = VM_B(0); pc++; break;
        case 0x83: S[sp++ & 31u] = (int16_t)VM_W; pc += 2; break;
        case 0x86: vm.r[rp++ & 15u] = (uint16_t)(pc + 2u); /* a call: then as a jump */
                   /* fallthrough */
        case 0x84: pc = VM_W; break;
        case 0x85: sp--; pc = b ? pc + 2u : VM_W; break;
        case 0x87:
            if (!rp) {
                vm_used = VM_WORK - left;
                return 1;
            }
            pc = vm.r[--rp & 15u];
            break;
        case 0x88: sp--; break;
        case 0x89: S[sp++ & 31u] = b; break;
        case 0x8A: S[(sp - 1u) & 31u] = ((uint8_t *)vm.v)[b & 2047]; break;
        case 0x8B: S[(sp - 1u) & 31u] = vm.v[b & 511]; break;
        case 0x8C: S[(sp - 1u) & 31u] = m[b & 16383]; break;           /* (.. 16 KiB from it on: a boot screen reads its picture in the sectors after its own) */
        case 0x8D: S[(sp - 1u) & 31u] = (int16_t)(m[b & 16383] | m[(b + 1) & 16383] << 8); break;
        case 0x8E: S[(sp - 1u) & 31u] = -b; break;
        case 0x8F: S[(sp - 1u) & 31u] = !b; break;
        case 0x90: vm.v[VM_B(0)] += (int8_t)VM_B(1); pc += 2; break;
        }
    }
    return 0;
}
UI_SMALL __attribute__((noinline)) static void vm_scene(void)
{
    const uint8_t *m = vm_mod;
    uint32_t i, l, y, now = fm1_ms, keys = fm1_in.notes, up = !vm_state, was = 256u;
    uint16_t flat = 0;
    vm_dt = now - vm_ms, vm_ms = now;
    if (vm_dt > 100u)
        vm_dt = 100u;
    vm_keys = keys | vm_new;
    lcd_sync();
    cv_w = cv_h = 240, cv_8 = 1;
    if (pan_ok != 4u)                               /* (another screen was drawn there) */
        memset(cv_px, 0, 240u * 240u), pan_ok = 4;
    if (up) {
        memset(&vm, 0, sizeof vm);
        for (i = 0; i < 16u; i++)
            vm_pal[i] = (uint16_t)(m[24u + 2u * i] | m[25u + 2u * i] << 8);
        vm_seed ^= now;
    }
    vm_state = (up ? vm_exec(m[6] | (uint32_t)m[7] << 8) : 1u) && vm_exec(m[8] | (uint32_t)m[9] << 8) ? 1u : 2u;
    memset(vm_knob, 0, sizeof vm_knob), vm_new = 0;
    if (vis_name_t || ui.msg_t) {
        const char *s = ui.msg_t ? ui.msg : (const char *)m + 10;
        for (i = 0; s[i]; i++)
            ;
        cv_rect(116 - (int32_t)i * 4, 220, (int32_t)i * 8 + 8, 17, 0);
        vm_text(-120, 222, (const uint8_t *)s, 1, 15);
    }
    cv_8 = 0;
    for (i = 0; i < 256u; i++)
        l = i & 15u, y = l < 12u ? jg_mix(0, vm_pal[i >> 4], (int32_t)(l * 256u / 11u)) : jg_mix(vm_pal[i >> 4], 0xFFFFu, (int32_t)(l - 11u) * 56),
        vm_lut[i] = (y | y << 16) & 0x07E0F81Fu;    /* (its three parts apart: four can be added) */
    cv_free = 1;
    for (y = 0; y < 240u; y += 2u) {
        uint16_t *to = cv_px + 240u * 120u + (y & 2u ? 480u : 0u);
        for (i = 0; i < 480u; i++) {                /* (the strip before is on its way: this one is the other) */
            const uint8_t *p = VM_FB + y * 240u + i;
            uint32_t c = p[0], u, d, e, v;
            if (p[-1] == c && p[1] == c && p[-240] == c && p[240] == c && p[241] == c) {   /* flat, most of a picture */
                if (was != c)
                    was = c, v = vm_lut[c], flat = swap16((uint16_t)(v | v >> 16));
                to[i] = flat;
                continue;
            }
            v = vm_lut[c] * 4u;
            if (y + i / 240u - 1u <= 237u) {        /* (nothing above the first row, nor under the last) */
                u = p[-240], d = p[240];
                /* a gradient: its grain, a light apart, makes the shades between (the mean of four points) */
                if ((uint32_t)p[1] - c + 1u < 3u && d - c + 1u < 3u && (uint32_t)p[241] - c + 1u < 3u)
                    v = vm_lut[c] + vm_lut[p[1]] + vm_lut[d] + vm_lut[p[241]];
                else {                              /* the steps of a slanted edge: a corner between two points alike takes half of them */
                    e = p[-1] == u && p[1] != d ? u : p[1] == d && p[-1] != u ? d : p[-1] == d && p[1] != u ? d : p[1] == u && p[-1] != d ? u : c;
                    v = (vm_lut[c] + vm_lut[e]) * 2u;
                }
            }
            v = v >> 2 & 0x07E0F81Fu;
            to[i] = swap16((uint16_t)(v | v >> 16));
        }
        lcd_sync();
        lcd_blit(0, y, 240, 2, to);
    }
    lcd_sync();
    cv_free = 0;
    if (vis_name_t)
        vis_name_t--;
}
