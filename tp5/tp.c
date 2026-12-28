/* GPLv2 (c) Airbus */
#include <debug.h>
#include <intr.h>
#include <segmem.h>
#include <string.h>

#define KERNEL_CS 0x08   // GDT[1]
#define KERNEL_DS 0x10   //GDT[2]
#define USER_CS   0x1B   // GDT[3]|RPL 3
#define USER_DS   0x23   // GDT[4]|RPL 3
#define TSS_SEL   0x28   //GDT[5]
#define SYSCALL_NR 48

/*
 * Tout ce qui appartient au ring 3 est place dans la section .user (0x400000,
 * cf. linker.lds) : le noyau peut ainsi distinguer les adresses utilisateur.
 */
#define __user_code__ __attribute__((section(".user.text")))
#define __user_data__ __attribute__((section(".user.data")))

extern uint8_t __user_start[];
extern uint8_t __user_end[];

static uint32_t user_stack[1024]   __user_data__ __attribute__((aligned(16)));
static uint32_t kernel_stack[1024] __attribute__((aligned(16)));

/* TSS : seuls ss0 et esp0 nous intéressent */
static struct {
   uint32_t link, esp0, ss0, unused[22];
   uint16_t trap, iomap;
} __attribute__((packed)) TSS;


void syscall_isr() {
   asm volatile (
      "leave ; pusha        \n"
      "mov %esp, %eax      \n"
      "call syscall_handler \n"
      "popa ; iret"
   );
}

/*
 * Q5 : sans controle, le ring 3 peut faire afficher n'importe quelle adresse du
 * noyau. La chaine doit etre entierement dans la zone utilisateur, '\0' compris.
 */
static int is_user_string(uint32_t addr) {
   for (; addr >= (uint32_t)__user_start && addr < (uint32_t)__user_end; addr++)
      if (*(char *)addr == 0)
         return 1;
   return 0;
}

/* Q4 : affiche la chaine dont l'adresse est dans ESI */
void __regparm__(1) syscall_handler(int_ctx_t *ctx) {
   uint32_t str = ctx->gpr.esi.raw;

   if (is_user_string(str))
      debug("SYSCALL: %s\n", (char *)str);
   else
      debug("SYSCALL: adresse refusee 0x%x\n", str);
}

/* ---------- GDT ---------- */
static void set_seg(seg_desc_t *d, uint8_t type, uint8_t dpl) {
   d->limit_1 = 0xffff;  d->limit_2 = 0xf;
   d->base_1 = 0;  d->base_2 = 0;  d->base_3 = 0;
   d->type = type; d->dpl = dpl;
   d->s = 1; d->p = 1; d->d = 1; d->g = 1; d->l = 0; d->avl = 0;
}

static void setup_gdt(void) {
   static gdt_reg_t gdtr;
   seg_desc_t *gdt = (seg_desc_t *)0x200000;

   memset(gdt, 0, 6 * sizeof(seg_desc_t));    // GDT[0] = nul
   set_seg(&gdt[1], 0xA, 0);                  // code Ring 0
   set_seg(&gdt[2], 0x2, 0);                  // data Ring 0
   set_seg(&gdt[3], 0xA, 3);                  // code Ring 3
   set_seg(&gdt[4], 0x2, 3);                  // data Ring 3

   /* TSS */
   uint32_t base = (uint32_t)&TSS;
   gdt[5].limit_1 = sizeof(TSS) - 1;  gdt[5].limit_2 = 0;
   gdt[5].base_1 = base & 0xffff;
   gdt[5].base_2 = (base >> 16) & 0xff;
   gdt[5].base_3 = (base >> 24) & 0xff;
   gdt[5].type = 0x9;  gdt[5].s = 0;  gdt[5].p = 1;  gdt[5].dpl = 0;
   gdt[5].d = 0; gdt[5].g = 0; gdt[5].l = 0; gdt[5].avl = 0;

   gdtr.addr  = (uint32_t)gdt;
   gdtr.limit = 6 * sizeof(seg_desc_t) - 1;
   asm volatile ("lgdt %0" :: "m"(gdtr));

   /* Recharger CS puis les segments de données */
   asm volatile (
      "ljmp $0x08, $1f   \n"
      "1:                \n"
      "mov $0x10, %%ax   \n"
      "mov %%ax, %%ds    \n"
      "mov %%ax, %%es    \n"
      "mov %%ax, %%fs    \n"
      "mov %%ax, %%gs    \n"
      "mov %%ax, %%ss    \n"
      ::: "eax", "memory"
   );

   /* TSS : pile noyau utilisée au retour Ring 3 -> Ring 0 */
   TSS.ss0   = KERNEL_DS;
   TSS.esp0  = (uint32_t)(kernel_stack + 1024);
   TSS.iomap = sizeof(TSS);
   asm volatile ("ltr %%ax" :: "a"(TSS_SEL));
}

/* ---------- IDT : int 48 accessible depuis le Ring 3 ---------- */
static void setup_idt(void) {
   idt_reg_t idtr;
   get_idtr(idtr);

   int_desc_t *d = &idtr.desc[SYSCALL_NR];
   uint32_t isr = (uint32_t)syscall_isr;
   d->offset_1 = isr & 0xffff;
   d->offset_2 = isr >> 16;
   d->selector = KERNEL_CS;
   d->type     = SEG_DESC_SYS_INTR_GATE_32;
   d->dpl      = 3;      // Q3 : avec DPL=0, INT depuis le ring 3 leve une #GP
   d->p        = 1;
}

static char user_msg[] __user_data__ = "bonjour depuis le ring 3";

/* Chaine du noyau, cible de la tentative de lecture depuis le ring 3 */
static char kernel_secret[] = "secret du noyau";

void __user_code__ userland() {
   asm volatile ("int $48" :: "S"(user_msg));
   asm volatile ("int $48" :: "S"(kernel_secret));   // Q5 : doit etre refuse
   while (1);
}

void tp() {
   setup_gdt();
   setup_idt();

   asm volatile (
      "mov %0, %%ax   \n"
      "mov %%ax, %%ds \n"
      "mov %%ax, %%es \n"
      "mov %%ax, %%fs \n"
      "mov %%ax, %%gs \n"
      "push %0        \n"   // SS
      "push %1        \n"   // ESP
      "pushf          \n"   // EFLAGS
      "push %2        \n"   // CS
      "push %3        \n"   // EIP
      "iret           \n"
      :: "i"(USER_DS), "r"((uint32_t)(user_stack + 1024)),
         "i"(USER_CS), "r"((uint32_t)userland)
      : "eax"
   );
}