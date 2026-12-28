/* GPLv2 (c) Airbus */
#include <intr.h>
#include <debug.h>
#include <info.h>
#include <cr.h>
#include <pagemem.h>

extern info_t *info;
extern void idt_trampoline();
static int_desc_t IDT[IDT_NR_DESC]; // 256 entré dans IDT
// 13 : General Protection Fault, 14 : Fault page, 32 Horloge, 128(0x80) Syscall
// remplissage est dans le fichier idt.s

/*
** Ordonnanceur par defaut : ne change pas de tache.
** Symbole faible, remplace par le schedule() de tp_exam/tp.c.
*/
int_ctx_t *__attribute__((weak)) schedule(int_ctx_t *ctx)
{
   return ctx;
}

/*
** Verifie que [addr, addr+size[ est accessible au ring 3 dans l'espace
** d'adressage courant (bits P et U/S du PDE et du PTE). Les PGD/PTB sont
** identity mappes, on peut donc les parcourir directement.
*/
static int user_readable(uint32_t addr, uint32_t size)
{
   uint32_t last = addr + size - 1;
   uint32_t page;

   if (!(get_cr0() & CR0_PG) || last < addr)
      return 0;

   for (page = pg_4K_get_nr(addr); page <= pg_4K_get_nr(last); page++)
   {
      pde32_t *pde = (pde32_t *)(get_cr3() & ~0xfffUL) + (page >> 10);
      pte32_t *pte;

      if (!pde->p || !pde->lvl)
         return 0;

      pte = (pte32_t *)page_get_addr(pde->addr) + (page & 0x3ff);
      if (!pte->p || !pte->lvl)
         return 0;
   }
   return 1;
}

void intr_init()
{
   idt_reg_t idtr;
   offset_t isr;
   size_t i;

   isr = (offset_t)idt_trampoline;

   /* re-use default grub GDT code descriptor */
   // remplis 256 entré dans IDT depuis idt.s
   //  chaque routine est esapcé de 16 oct
   for (i = 0; i < IDT_NR_DESC; i++, isr += IDT_ISR_ALGN)
      build_int_desc(&IDT[i], gdt_krn_seg_sel(1), isr);
   
   /* Autoriser les appels depuis Ring 3 */
   IDT[0x80].dpl = 3;
   idtr.desc = IDT;
   idtr.limit = sizeof(IDT) - 1;
   set_idtr(idtr);
}

// il affiche le contexte du processeur, puis identifie l'interruption reçue
int_ctx_t *__regparm__(1) intr_hdlr(int_ctx_t *ctx)
{
   uint8_t vector = ctx->nr.blow;

   /* IRQ0 : horloge */
   if (vector == 32)
      return schedule(ctx);

   /* 0x80 : appel système sys_counter */
   if (vector == 0x80)
   {
      static uint32_t last_counter = 0;
   
      uint32_t *user_counter =(uint32_t *)ctx->gpr.eax.raw;
   
      /* Le pointeur vient du ring 3 : ne jamais le dereferencer sans controle */
      if (!user_readable((uint32_t)user_counter, sizeof(*user_counter)))
      {
           debug("sys_counter: pointeur refuse 0x%x\n", (uint32_t)user_counter);
           return ctx;
      }

      uint32_t current_counter = *user_counter;
   
      if (current_counter != last_counter)
      {
           debug("Counter = %u\n", current_counter);
           last_counter = current_counter;
      }
   
      return ctx;
   }

   debug("\nIDT event\n"
         " . int    #%d\n"
         " . error  0x%x\n"
         " . cs:eip 0x%x:0x%x\n"
         " . ss:esp 0x%x:0x%x\n"
         " . eflags 0x%x\n"
         "\n- GPR\n"
         "eax     : 0x%x\n"
         "ecx     : 0x%x\n"
         "edx     : 0x%x\n"
         "ebx     : 0x%x\n"
         "esp     : 0x%x\n"
         "ebp     : 0x%x\n"
         "esi     : 0x%x\n"
         "edi     : 0x%x\n",
         ctx->nr.raw, ctx->err.raw, ctx->cs.raw, ctx->eip.raw, ctx->ss.raw, ctx->esp.raw, ctx->eflags.raw, ctx->gpr.eax.raw, ctx->gpr.ecx.raw, ctx->gpr.edx.raw, ctx->gpr.ebx.raw, ctx->gpr.esp.raw, ctx->gpr.ebp.raw, ctx->gpr.esi.raw, ctx->gpr.edi.raw);

   if (vector < NR_EXCP) // < 32
      excp_hdlr(ctx);
   else
   {
      debug("ignore IRQ %d\n", vector);
   }

   return ctx;
}
