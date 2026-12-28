/* GPLv2 (c) Airbus */
#include <debug.h>
#include <info.h>

extern info_t   *info;
extern uint32_t __kernel_start__;
extern uint32_t __kernel_end__;

void tp() {
   debug("kernel mem [%p - %p]\n", &__kernel_start__, &__kernel_end__);
   debug("MBI flags 0x%x\n", info->mbi->flags);

   multiboot_memory_map_t* entry = (multiboot_memory_map_t*)info->mbi->mmap_addr;
   while((uint32_t)entry < (info->mbi->mmap_addr + info->mbi->mmap_length)) {
      uint32_t start = (uint32_t) entry->addr;
      uint32_t end = (uint32_t) ( entry->addr + entry->len - 1 );
      // cartographie mémoire
      if( entry->type == MULTIBOOT_MEMORY_AVAILABLE){
            printf("[0x%x - 0x%x] MULTIBOOT_MEMORY_AVAILABLE\n",start,end);
      }else{
            printf("[0x%x - 0x%x] MULTIBOOT_MEMORY_RESERVED\n",start,end);
      }

      entry++;
   }
   printf("----------------------------------Q1-----------------------------------\n");
   /*
      --> taille .mbh = 0xc
      --> taille .stack = 0x02000
      --> l'origine de 0x302010 cest : 0x300000 + 0xc = 0x30000c, aligne sur 16 (.align 16) = 0x300010, + 0x02000 = 0x302010
      --> dans cette version du noyau .idt_jmp (256 * 16 = 0x1000 octets) est placee avant .text,
          le point d'entree affiche par readelf est donc 0x303010
      python -c "print(hex(0x00300010 + 0x02000 ))" alignement 
      python -c "print( (0x00300010 + 0x02000) / 16 )" aligne 
      adresse 0x302010
   */
   
   printf("----------------------------------Q3-----------------------------------\n");
  /*
      Cartographie mémoire : comprendre l'organisation de l'espace mémoire, ainsi que
      les opérations de lecture et d'écriture dans les zones mémoire disponibles,
      réservées et non mappées.
  */

   int *ptr_in_available_mem;
   ptr_in_available_mem = (int*)0x0;
   debug("Available mem (0x0): before: 0x%x \n", *ptr_in_available_mem); // read
   *ptr_in_available_mem = 0xaaaaaaaa;                           // write
   debug("after: 0x%x\n", *ptr_in_available_mem);                // check
   // before = 0xf000ff53 , after = 0xaaaaaaaa  --> comportement normale

   int *ptr_in_reserved_mem;
   ptr_in_reserved_mem = (int*)0xf0000;
   debug("Reserved mem (at: 0xf0000):  before: 0x%x \n", *ptr_in_reserved_mem); // read
   *ptr_in_reserved_mem = 0xaaaaaaaa;                           // write
   debug("after: 0x%x\n", *ptr_in_reserved_mem);                // check

   /*
      before = 0x1f385 after = 0x1f385!= 0xaaaaaaa  --> comportement normale car aucune protection
      memoire nest configure ( pas de segementation , pas de pagination )
      du coup le cpu na pas proteste et n'as enleve aucune exception ou un truc de segementation fault  
   */
   printf("----------------------------------Q4-----------------------------------\n");
   int *ptr_out_of_range;
   ptr_out_of_range = (int*)0x8000000;   /* première adresse après les 128 Mo */
   debug("Out of range (0x8000000): before: 0x%x ", *ptr_out_of_range); //read
   *ptr_out_of_range = 0xaaaaaaaa;  //write
   debug("after: 0x%x\n", *ptr_out_of_range); //check

/*
      Accès mémoire hors limites (0x08000000) : lecture avant = 0x0, lecture après = 0x0.
      QEMU émule 128 Mo de RAM ; au-delà, aucune RAM ni aucun périphérique n'est associé à cette adresse. Le CPU émet une requête sur le bus, mais aucune mémoire ne répond. Pourquoi cet accès ne produit-il aucun effet visible et que se passe-t-il réellement au niveau matériel ?
 */
}
