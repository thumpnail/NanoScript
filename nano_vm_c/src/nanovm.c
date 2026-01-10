// filename: /nano_vm_c/src/nanovm.c

#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define printl(str) printf("%s\n", str)

/* Opcode layout */
#define OP_INIT      0x00
#define OP_DB        0x01
#define OP_DB_STR    0x02
#define OP_DB_FNC    0x03
#define OP_MAIN      0x04

#define OP_ADD       0x20
#define OP_SUB       0x21

#define OP_SET       0x30
#define OP_CALL_PAR  0x40
#define OP_CALL      0x41

/* Program image */
static uint32_t prgm[] = {
    OP_INIT,
        64, // Mem Size for storing variables
        64, // Parameter Stack Size
    OP_DB,
        OP_DB_STR,
            0x0000, 7,  'S','c','h','n','e','e','\0',          // DB_STR_0000
            0x0001, 12, 'H','e','l','l','o',' ','W','o','r','l','d','\0', // DB_STR_0001
        OP_DB_FNC,
            0x0001, // DB_FNC_func
            0x0002, // DB_FNC_func2
    OP_MAIN,               // :main
        OP_ADD, 12, 23,           // tmp = 12 + 23
        OP_SET, 0x0000,           // var0 = tmp
        OP_ADD, 0x0000, 12, 23,   // var0 = 12 + 23
            OP_CALL_PAR, 12,          // par0 = 12
            OP_CALL_PAR, 0x80000000,  // par1 = DB_STR_0000
            OP_CALL_PAR, 0x80000001,  // par2 = DB_STR_0001
        OP_CALL, 0x0001,          // func1()
        OP_SET, 0x0001,           // var1 = ret0
            OP_CALL_PAR, 12,          // par0 = 12
            OP_CALL_PAR, 0x80000000,  // par1 = DB_STR_0000
            OP_CALL_PAR, 0x80000001,  // par2 = DB_STR_0001
        OP_CALL, 0x0002,          // func2()
        OP_SET, 0x0002,           // var2 = ret0
};

/* Simple VM state */
typedef struct {
    uint32_t *ip;          /* instruction pointer */
    uint32_t *code;        /* code base */
    uint32_t mem[64];      /* variable memory */
    uint32_t params[64];   /* parameter stack */
    uint32_t param_top;
    uint32_t tmp;
    uint32_t ret[4];
} nvm_t;

static void nvm_reset(nvm_t *vm, uint32_t *code) {
    vm->code = code;
    vm->ip   = code;
    vm->param_top = 0;
    vm->tmp = 0;
    for (size_t i = 0; i < 64; ++i) {
        vm->mem[i] = 0;
        vm->params[i] = 0;
    }
    for (size_t i = 0; i < 4; ++i) {
        vm->ret[i] = 0;
    }
}

static const char *nvm_resolve_str(uint32_t *code, uint32_t id) {
    /* Very simple linear scan over DB_STR entries */
    uint32_t *p = code;
    if (*p != OP_INIT) return NULL;
    p += 3; /* skip OP_INIT + 2 config words */

    if (*p++ != OP_DB) return NULL;
    if (*p++ != OP_DB_STR) return NULL;

    while (1) {
        uint32_t sid = *p++;
        uint32_t len = *p++;
        if (sid == id) {
            return (const char *)p;
        }
        p += len; /* skip char payload (len bytes/words) */
        if (*p == OP_DB_FNC || *p == OP_MAIN) break;
    }
    return NULL;
}

static void nvm_call_builtin(nvm_t *vm, uint32_t fn_id) {
    /* Example built-ins bound to DB_FNC indices */
    switch (fn_id) {
        case 0x0001: { /* func1: print two strings and an int */
            uint32_t p0 = vm->params[0];
            uint32_t p1 = vm->params[1];
            uint32_t p2 = vm->params[2];

            const char *s1 = nvm_resolve_str(vm->code, p1 & 0xFFFF);
            const char *s2 = nvm_resolve_str(vm->code, p2 & 0xFFFF);
            printf("func1: p0=%u, s1=%s, s2=%s\n", p0, s1 ? s1 : "?", s2 ? s2 : "?");
            vm->ret[0] = p0 + 1;
        } break;
        case 0x0002: { /* func2: simple variant */
            uint32_t p0 = vm->params[0];
            printf("func2: p0=%u\n", p0);
            vm->ret[0] = p0 * 2;
        } break;
        default:
            printf("Unknown function id: 0x%08X\n", fn_id);
            vm->ret[0] = 0;
            break;
    }
    vm->param_top = 0;
}

int nvm_execute(uint32_t *code) {
    nvm_t vm;
    nvm_reset(&vm, code);

    uint32_t op = *vm.ip++;
    if (op != OP_INIT) {
        fprintf(stderr, "Program must start with OP_INIT\n");
        return -1;
    }

    uint32_t mem_size   = *vm.ip++;
    uint32_t param_size = *vm.ip++;

    (void)mem_size;
    (void)param_size;

    while (1) {
        op = *vm.ip++;

        switch (op) {
            case OP_DB: {
                /* Skip DB section (parsed lazily for strings) */
                while (*vm.ip != OP_MAIN) {
                    vm.ip++;
                }
            } break;

            case OP_MAIN: {
                /* Fall-through: next ops are main bytecode */
            } break;

            case OP_ADD: {
                uint32_t a = *vm.ip++;
                uint32_t b = *vm.ip++;
                vm.tmp = a + b;
            } break;

            case OP_SUB: {
                uint32_t a = *vm.ip++;
                uint32_t b = *vm.ip++;
                vm.tmp = a - b;
            } break;

            case OP_SET: {
                uint32_t addr = *vm.ip++;
                if (addr < 64) {
                    vm.mem[addr] = vm.tmp;
                } else {
                    fprintf(stderr, "OP_SET: invalid addr %u\n", addr);
                }
            } break;

            case OP_CALL_PAR: {
                uint32_t val = *vm.ip++;
                if (vm.param_top < 64) {
                    vm.params[vm.param_top++] = val;
                } else {
                    fprintf(stderr, "Parameter stack overflow\n");
                }
            } break;

            case OP_CALL: {
                uint32_t fn_id = *vm.ip++;
                nvm_call_builtin(&vm, fn_id);
                vm.tmp = vm.ret[0];
            } break;

            case 0: /* safety: STOP if unexpected 0 after end */
                return 0;

            default:
                fprintf(stderr, "Unknown opcode 0x%02X\n", op);
                return -1;
        }
    }

    return 0;
}

int main(void) {
    printl("Hello NVM");
    nvm_execute(prgm);
    return 0;
}
