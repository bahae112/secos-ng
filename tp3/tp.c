
/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <string.h>

#define USER_CS ((3 << 3) | 3)  // 0x1B : code Ring 3
#define USER_DS ((4 << 3) | 3)  // 0x23 : données Ring 3

/* Pile réservée à l'utilisateur */
static uint32_t user_stack[1024] __attribute__((aligned(16)));

void userland(void)
{
    /* Lecture de CR0 : instruction privilégiée */
    asm volatile ("mov %%cr0, %%eax" ::: "eax");
}

void print_gdt_content(gdt_reg_t gdtr_ptr)
{
    seg_desc_t *gdt_ptr;
    gdt_ptr = (seg_desc_t *)gdtr_ptr.addr;

    int i = 0;

    while ((uint32_t)gdt_ptr < gdtr_ptr.addr + gdtr_ptr.limit) {
        uint32_t start = (gdt_ptr->base_3 << 24) |
                         (gdt_ptr->base_2 << 16) |
                         gdt_ptr->base_1;

        uint32_t end;

        if (gdt_ptr->g) {
            end = start +
                  ((gdt_ptr->limit_2 << 16 |
                    gdt_ptr->limit_1) << 12) + 4095;
        } else {
            end = start +
                  (gdt_ptr->limit_2 << 16 |
                   gdt_ptr->limit_1);
        }

        debug("%d ", i);
        debug("[0x%x - 0x%x] ", start, end);
        debug("type: 0x%x ", gdt_ptr->type);
        debug("s: %d ", gdt_ptr->s);
        debug("dpl: %d ", gdt_ptr->dpl);
        debug("p: %d ", gdt_ptr->p);
        debug("default: %d ", gdt_ptr->d);
        debug("g: %d ", gdt_ptr->g);
        debug("\n");

        gdt_ptr++;
        i++;
    }
}

void create_gdt(gdt_reg_t gdtr_ptr)
{
    for (int i = 1; i < 5; i++) {
        seg_desc_t *desc =
            (seg_desc_t *)gdtr_ptr.addr + i;

        desc->limit_1 = 0xffff;
        desc->limit_2 = 0xf;

        desc->p = 1;
        desc->s = 1;

        desc->base_1 = 0;
        desc->base_2 = 0;
        desc->base_3 = 0;

        desc->d = 1;
        desc->g = 1;
        desc->l = 0;
        desc->avl = 0;
    }

    /* Index 1 : code Ring 0 */
    ((seg_desc_t *)gdtr_ptr.addr)[1].type = 0xA;
    ((seg_desc_t *)gdtr_ptr.addr)[1].dpl = 0;

    /* Index 2 : données Ring 0 */
    ((seg_desc_t *)gdtr_ptr.addr)[2].type = 0x2;
    ((seg_desc_t *)gdtr_ptr.addr)[2].dpl = 0;

    /* Index 3 : code Ring 3 */
    ((seg_desc_t *)gdtr_ptr.addr)[3].type = 0xA;
    ((seg_desc_t *)gdtr_ptr.addr)[3].dpl = 3;

    /* Index 4 : données Ring 3 */
    ((seg_desc_t *)gdtr_ptr.addr)[4].type = 0x2;
    ((seg_desc_t *)gdtr_ptr.addr)[4].dpl = 3;
}

void tp(void)
{
    printf("---------------- Q1 ----------------\n");
    gdt_reg_t gdtr_ptr;
    gdtr_ptr.addr = 0x200000;
    gdtr_ptr.limit = 39;
    create_gdt(gdtr_ptr);
    set_gdtr(gdtr_ptr);
    print_gdt_content(gdtr_ptr);
    printf("---------------- Q2 / Q3 ----------------\n");
    uint32_t user_esp =(uint32_t)(user_stack + 1024);

    uint32_t user_eip =(uint32_t)userland;  

    uint32_t user_cs = USER_CS;
    uint32_t user_ss = USER_DS;

    printf("USER_CS  : 0x%x\n", user_cs);
    printf("USER_DS  : 0x%x\n", user_ss);
    printf("USER_ESP : 0x%x\n", user_esp);
    printf("USER_EIP : 0x%x\n", user_eip);

    /*
     * La transition IRET nécessite un contexte
     * utilisateur valide et une pile utilisateur.
     */

    // Préparation et transition à valider
   asm volatile (
      "push %0            \n"   // SS
      "push %1            \n"   // ESP
      "pushf              \n"   // EFLAGS courant
      "push %2            \n"   // CS
      "push %3            \n"   // EIP
      "iret               \n"
      :: "r"(user_ss), "r"(user_esp), "r"(user_cs), "r"(user_eip)
  );
}
