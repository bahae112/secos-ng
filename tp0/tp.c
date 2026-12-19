/* GPLv2 (c) Airbus */
#include <debug.h>
#include <info.h>

extern info_t   *info;
extern uint32_t __kernel_start__;
extern uint32_t __kernel_end__;

void tp() {
   debug("kernel mem [0x%p - 0x%p]\n", &__kernel_start__, &__kernel_end__);
   debug("MBI flags 0x%x\n", info->mbi->flags);

   multiboot_memory_map_t* entry = (multiboot_memory_map_t*)info->mbi->mmap_addr;
   while((uint32_t)entry < (info->mbi->mmap_addr + info->mbi->mmap_length)) {
      // TODO print "[start - end] type" for each entry
      uint32_t start = (uint32_t) entry->addr;
      uint32_t end = (uint32_t) ( entry->addr + entry->len - 1 );
      // cartographie mémoire
      if( entry->type == MULTIBOOT_MEMORY_AVAILABLE){
            printf("[0x%x - 0x%x] MULTIBOOT_MEMORY_AVAILABLE---\n",start,end);
      }else{
            printf("[0x%x - 0x%x] MULTIBOOT_MEMORY_RESERVED  \n",start,end);
      }

      entry++;
   }
   printf("----------------------------------Q1-----------------------------------\n");
   //--> taille .mbh = 0xc
   //--> taille .stack = 0x02000
   //--> l'origine de 0x302010 cest : 0x300000 + 0xc + 0x02000 = 0x302010  et c'est la ou y'a le codeet les instructions
   //python -c "print(hex(0x00300010 + 0x02000 ))" alignement 
   // python -c "print( (0x00300010 + 0x02000) / 16 )" aligne 
   // adresse 0x302010
   
   printf("----------------------------------Q2-----------------------------------\n");
   //cartographie mémoire 
   // writing and reading from and into available and reserved memory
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

   // before = 0x1f385 after = 0x1f385!= 0xaaaaaaa  --> comportement normale car aucune protection
   //memoire nest configure ( pas de segementation , pas de pagination )
   // du coup le cpu na pas proteste et n'as enleve aucune exception ou un truc de segementation fault 
   printf("----------------------------------Q4-----------------------------------\n");
   int *ptr_out_of_range;
   ptr_out_of_range = (int*)0x8000000;   /* première adresse après les 128 Mo */
   debug("Out of range (0x8000000): before: 0x%x ", *ptr_out_of_range); //read
   *ptr_out_of_range = 0xaaaaaaaa;  //write
   debug("after: 0x%x\n", *ptr_out_of_range); //check

   // Out of range (0x8000000): before: 0x0 after: 0x0 
   //Les 128 Mo de RAM sont émulés par QEMU, et au-delà il n’y a ni RAM ni périphérique. Le CPU envoie sa requête sur le bus, personne ne répond.
   //QUestion pourquoi y'a aucun effet que se passe au niveau de la memoire ?
}
