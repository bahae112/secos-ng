/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <string.h>


void userland() {
   asm volatile ("mov %eax, %cr0");
}

void print_gdt_content(gdt_reg_t gdtr_ptr) {
   seg_desc_t* gdt_ptr; // ca contient gdtr debut de la table gdt 
   gdt_ptr = (seg_desc_t*)(gdtr_ptr.addr); // valeur de gdtr register qui correspond a premiere entree dans la GDT
   int i=0;
   while ((uint32_t)gdt_ptr < ((gdtr_ptr.addr) + gdtr_ptr.limit)) {
       uint32_t start = gdt_ptr->base_3<<24 | gdt_ptr->base_2<<16 | gdt_ptr->base_1;
       uint32_t end;
       if (gdt_ptr->g) {
           end = start + ( (gdt_ptr->limit_2<<16 | gdt_ptr->limit_1) <<12) + 4095;
       } else {
           end = start + (gdt_ptr->limit_2<<16 | gdt_ptr->limit_1);
       }
       debug("%d ", i);
       debug("[0x%x ", start);
       debug("- 0x%x] ", end);
       debug("type: 0x%x ", gdt_ptr->type);
       debug("s: %d ", gdt_ptr->s);
       debug("dpl: %d ", gdt_ptr->dpl);
       debug("p: %d ", gdt_ptr->p);
       debug("avl: %d ", gdt_ptr->avl);
       debug("longmode: %d ", gdt_ptr->l);
       debug("default: %d ", gdt_ptr->d);
       debug("g: %d ", gdt_ptr->g);
       debug("\n");
       gdt_ptr++;
       i++;
   }
}

void create_gdt(gdt_reg_t gdtr_ptr){
   for(int i = 1 ; i < 4 ; i++ ){
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->type = 0xa;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->limit_1 = 0xffff;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->limit_2 = 0xf;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->p = 1;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->dpl = 3;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->s = 1;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->base_1 = 0;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->base_2 = 0;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->base_3 = 0;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->d = 1;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->g = 1;
      ((seg_desc_t *)(gdtr_ptr.addr) + i)->l = 1;
  }
  ((seg_desc_t *)(gdtr_ptr.addr) + 1)->type = 0xa; //code
  ((seg_desc_t *)(gdtr_ptr.addr) + 2)->type =  0x2; //donnes

}

void tp() {
   // TODO
   printf("-------------------------Q1------------------------------------------");
   gdt_reg_t gdtr_ptr;
   gdtr_ptr.addr = 0x200000;
   gdtr_ptr.limit = 31;
   set_gdtr(gdtr_ptr);
   create_gdt(gdtr_ptr);
   print_gdt_content(gdtr_ptr);  // chaque entry dans la GDT est de ring 3
   set_cs(8);
   set_ds(16);
   set_fs(16);
   set_es(16);
   set_ss(16);
   set_gs(16);
   printf("-------------------------Q2------------------------------------------");
   //asm volatile("");


}
