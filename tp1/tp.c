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



void tp() {
	// TODO
    printf("-----------------------------Q1----------------------------------------\n");
    printf(" linstruction sgdt = Store Global Descriptor Table register copie le contenu du registre GDTR en mémoire. C’est l’inverse de lgdt, qui charge le GDTR depuis la mémoire.\n");
    printf("Elle ne lit pas la GDT elle-même : elle lit seulement le registre qui dit où est la GDT\n");
    printf("il faut executer linstruction sgdt a laide de get_gdtr\n");
    // on affiche ladresse de base de la gdt ainsi sa limite 
    gdt_reg_t gdtr;
    get_gdtr(gdtr);
    debug("GDT base   = 0x%x\n", (uint32_t)gdtr.addr);
    debug("GDT limite = 0x%x\n", (uint32_t)gdtr.limit);
    // found GDT base   = 0x8f8c
    // found GDT limite = 0x27
    printf("-----------------------------Q2----------------------------------------\n");
    // afficher le contenu de la GDT 
    print_gdt_content(gdtr);
    printf("-----------------------------Q3------------------------------------------\n");
    // lire les valeurs des selecteurs de segements cs , ds ss
    uint16_t seg = get_ds();
    printf("ds = 0x%x\n",seg);
    seg = get_ss();
    printf("ss = 0x%x\n",seg);
    seg = get_es();
    printf("es = 0x%x\n",seg);
    seg = get_fs();
    printf("fs = 0x%x\n",seg);
    seg = get_gs();
    printf("gs = 0x%x\n",seg);
    seg = get_seg_sel(cs);
    printf("cs = 0x%x\n",seg);
    printf("--------------------------Q4-------------------------------------------\n");
    // un seul registre de code utilise et un seul registre de donne utilise les autres pointe versle meme 
    printf("-------------------------Q5----------------------------------------------");
    gdt_reg_t gdtr_ptr;
    gdtr_ptr.addr = 0x200000;
    gdtr_ptr.limit = 31;
    set_gdtr(gdtr_ptr);
    print_gdt_content(gdtr_ptr);

    for(int i = 1 ; i < 4 ; i++ ){
        ((seg_desc_t *)(gdtr_ptr.addr) + i)->type = 0xa;
        ((seg_desc_t *)(gdtr_ptr.addr) + i)->limit_1 = 0xffff;
        ((seg_desc_t *)(gdtr_ptr.addr) + i)->limit_2 = 0xf;
        ((seg_desc_t *)(gdtr_ptr.addr) + i)->p = 1;
        ((seg_desc_t *)(gdtr_ptr.addr) + i)->dpl = 0;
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
    print_gdt_content(gdtr_ptr);
    printf("---------------Q6-7-8-----------------------------------");
    set_cs(8); // liee le descripteur de code a selecteur d indice 8
    set_ds(16); // liee le descripteur de donne a selecteur dindice 16
    seg = get_ds();
    printf("ds = 0x%x\n",seg);
    seg =  get_seg_sel(cs);
    printf("cs = 0x%x\n",seg);
    printf("---------------Q9-----------------------------------");

}