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
    printf("-------------------------Q5----------------------------------------------\n");
    gdt_reg_t gdtr_ptr;
    gdtr_ptr.addr = 0x200000;
    gdtr_ptr.limit = 0x17;  // 24 octets avec 1 er segement = NULL , deuxieme = code , 3 eme = data
    //set_gdtr(gdtr_ptr);
    //print_gdt_content(gdtr_ptr);

    for(int i = 1 ; i < 3 ; i++ ){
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
    printf("---------------Q6------------------------------------\n");
    set_gdtr(gdtr_ptr);
    printf("---------------Q7------------------------------------\n");
    set_cs(8); // liee le descripteur de code a selecteur d indice 8
    set_ds(16); // liee le descripteur de donne a selecteur dindice 16
    seg = get_ds();
    printf("ds = 0x%x\n",seg);
    seg =  get_seg_sel(cs);
    printf("cs = 0x%x\n",seg);
    printf("---------------Q8------------------------------------\n");
    set_ds(8); // harger un descripteur de segment de code dans le sélecteur DS 
    seg = get_ds();
    printf("ds = 0x%x\n",seg);
    // set_cs(16); // charger un descripteur de donnes dans selecteur de code CS --> General protection
    seg =  get_seg_sel(cs);
    printf("cs = 0x%x\n",seg);
    printf("---------------Q9-----------------------------------\n");
    gdtr_ptr.limit = 0x1F;  // limite 32 octets
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->type = 0x2; // Data RW
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->limit_1 = 31; // 32 octets : offsets 0 à 31
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->limit_2 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->p = 1;   // Segment présent
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->dpl = 0; // Ring 0
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->s = 1;   // Segment code/data
    // Base = 0x600000
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->base_1 = 0x0000;
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->base_2 = 0x60;
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->base_3 = 0x00;
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->d = 1; // 32 bits
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->g = 0; // Granularité en octets
    ((seg_desc_t *)(gdtr_ptr.addr) + 3)->l = 0; // Pas de mode 64 bits
    print_gdt_content(gdtr_ptr);
    printf("---------------Q10-----------------------------------\n");
    // Charger le sélecteur de segment "es" de manière à adresser ce nouveau descripteur de données
    //set_es(24);  ----> General protection 
    //char  src[64];
    //char *dst = 0;
    //memset(src, 0xff, 64);
    //_memcpy8(dst, src, 32);
    //La fonction _memcpy8 copie 32 octets depuis src vers la destination. et ya pas de faute car dst vaut zéro, mais il est interprété comme un offset dans le segment ES, et non comme une adresse linéaire absolue.
    printf("---------------Q11-----------------------------------\n");
    // La copie de 64 octets tente d'accéder aux offsets 0 à 63. Elle dépasse donc la limite du segment.
    // Lorsqu'un accès dépasse la limite autorisée, il déclenche une exception #GP (General Protection Fault).
    char  src[64];
    char *dst = 0;
    memset(src, 0xff, 64);
    _memcpy8(dst, src, 80);
    printf("---------------Q12-----------------------------------\n");
    // code RING 3 index 4
    gdtr_ptr.limit = 0x30;  // limite 48 octets
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->type = 0xA; // Code RX
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->limit_1 = 0xFFFF;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->limit_2 = 0xF;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->p = 1;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->dpl = 3; // Ring 3
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->s = 1;
    // Base = 0
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->base_1 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->base_2 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->base_3 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->d = 1;
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->g = 1; // Granularité 4 Kio
    ((seg_desc_t *)(gdtr_ptr.addr) + 4)->l = 0;
    // ---------------------DATA RING 3 index 5-------------------------------
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->type = 0x2; // Data RW
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->limit_1 = 0xFFFF;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->limit_2 = 0xF;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->p = 1;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->dpl = 3; // Ring 3
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->s = 1;
    // Base = 0
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->base_1 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->base_2 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->base_3 = 0;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->d = 1;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->g = 1;
    ((seg_desc_t *)(gdtr_ptr.addr) + 5)->l = 0;
    print_gdt_content(gdtr_ptr);
    printf("---------------Q13-----------------------------------\n");
    // on a CPL = 0 et RPL = 3 et DPL = 3 donc max(cpl,rpl) = 3 <= 3le chargement est autorise 
    //set_ds(43);

    
}