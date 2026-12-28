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

void print_selectors(void) {
    printf("cs = 0x%x ds = 0x%x ss = 0x%x es = 0x%x fs = 0x%x gs = 0x%x\n",
           get_seg_sel(cs), get_ds(), get_ss(), get_es(), get_fs(), get_gs());
}

/*
    Certaines questions provoquent volontairement une faute fatale. Elles se
    lancent une par une avec "make clean qemu DEMO=n" :
      DEMO=8  : écriture via DS chargé avec un segment de code (#GP)
      DEMO=80 : segment de données chargé dans CS (#GP)
      DEMO=11 : copie de 64 octets dans un segment de 32 octets (#GP, KVM requis)
      DEMO=13 : SS chargé avec un segment ring 3 alors que CPL=0 (#GP)
    Sans DEMO, le TP va jusqu'au far jump de la Q13 (#GP attendue).
*/
#ifndef DEMO
#define DEMO 0
#endif

void tp() {
    gdt_reg_t gdtr;
    get_gdtr(gdtr);
    debug("GDT base   = 0x%x\n", (uint32_t)gdtr.addr);
    debug("GDT limite = 0x%x\n", (uint32_t)gdtr.limit);
    print_gdt_content(gdtr);

    // Q3 : lire les sélecteurs
    print_selectors();

    /*
        Q4 : cs pointe sur le descripteur 1 (code ring 0), tous les autres sur le
        descripteur 2 (data ring 0). Les deux couvrent [0 - 4Go] : segmentation
        "flat", donc aucune ségrégation mémoire.
    */

    // Q5 : construire la GDT
    gdt_reg_t gdtr_ptr;
    gdtr_ptr.addr  = 0x200000;   //  vérifie que cette adresse est libre
    gdtr_ptr.limit = 0x17;       // 3 descripteurs

    //  Initialisation PROPRE : memset à 0 d'abord
    memset((void *)gdtr_ptr.addr, 0, 6 * sizeof(seg_desc_t));

    // Descripteurs 1 (code ring 0) et 2 (data ring 0)
    for (int i = 1; i < 3; i++) {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + i;
        d->limit_1 = 0xFFFF;
        d->limit_2 = 0xF;
        d->base_1  = 0;
        d->base_2  = 0;
        d->base_3  = 0;
        d->type    = 0xA;   // code RX (sera écrasé à 0x2 pour data)
        d->s       = 1;
        d->p       = 1;
        d->dpl     = 0;  // dpl =  0 alors ring 0 code et data 
        d->d       = 1;
        d->g       = 1;
        d->l       = 0;     //  32-bit, PAS 64-bit !
        d->avl     = 0;
    }
    ((seg_desc_t *)gdtr_ptr.addr + 1)->type = 0xA;  // code
    ((seg_desc_t *)gdtr_ptr.addr + 2)->type = 0x2;  // data
    print_gdt_content(gdtr_ptr);

    // Q6 : charger la GDT
    set_gdtr(gdtr_ptr);

    // Q6 (suite) : recharger les sélecteurs ring 0
    set_cs(gdt_krn_seg_sel(1));
    set_ss(gdt_krn_seg_sel(2));
    set_ds(gdt_krn_seg_sel(2));
    set_es(gdt_krn_seg_sel(2));
    set_fs(gdt_krn_seg_sel(2));
    set_gs(gdt_krn_seg_sel(2));

    // Q7 : relire le GDTR pour vérifier que la nouvelle GDT est utilisée
    get_gdtr(gdtr);
    debug("GDT base   = 0x%x\n", (uint32_t)gdtr.addr);
    print_gdt_content(gdtr);
    print_selectors();

    /*
        Q8 : un segment de code RX (lisible) peut être chargé dans DS : pas de
        faute au chargement, mais toute écriture via DS lève une #GP.
        A l'inverse, un segment de données dans CS est refusé (#GP).
    */
    set_ds(gdt_krn_seg_sel(1));
    uint16_t seg = get_ds();
#if DEMO == 8
    asm volatile ("movl $0, %ds:0x600000");
#endif
    set_ds(gdt_krn_seg_sel(2));
    printf("Q8 : ds a accepte le segment de code 0x%x\n", seg);
#if DEMO == 80
    set_cs(gdt_krn_seg_sel(2));
#endif

    // Q9 : données ring 0, base 0x600000, limite 32 octets (dernier offset 0x1f)
    {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + 3;
        d->limit_1 = 32 - 1;
        d->base_1  = 0x600000 & 0xffff;
        d->base_2  = 0x600000 >> 16;
        d->type    = SEG_DESC_DATA_RW;
        d->s       = 1;
        d->p       = 1;
        d->d       = 1;
    }
    gdtr_ptr.limit = 4 * sizeof(seg_desc_t) - 1;
    set_gdtr(gdtr_ptr);
    print_gdt_content(gdtr_ptr);

    /*
        Q10 : REP MOVSB écrit dans es:edi, soit 0x600000 + 0. dst n'est donc pas
        l'adresse linéaire 0 et les 32 octets tiennent dans le segment.
    */
    char  src[64];
    char *dst = 0;
    memset(src, 0xff, 64);
    memset((void *)0x600000, 0, 64);
    set_es(gdt_krn_seg_sel(3));
    _memcpy8(dst, src, 32);
    set_es(gdt_krn_seg_sel(2));
    printf("Q10 : [0x60001c] = 0x%x, [0x600020] = 0x%x\n",
           *(uint32_t *)0x60001c, *(uint32_t *)0x600020);

    /*
        Q11 : avec 64 octets, le 33e dépasse la limite : #GP. QEMU sans KVM ne
        vérifie pas les limites, d'où l'utilisation de KVM pour ce TP.
    */
#if DEMO == 11
    set_es(gdt_krn_seg_sel(3));
    _memcpy8(dst, src, 64);
    set_es(gdt_krn_seg_sel(2));
    printf("Q11 : pas de faute, la limite n'est pas verifiee (KVM absent ?)\n");
#endif

    // Q12 : ajouter les descripteurs ring 3
    gdtr_ptr.limit = 0x2f;   // 6 descripteurs
    // descripteur 4 : code ring 3
    {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + 4;
        memset(d, 0, sizeof(seg_desc_t));
        d->type    = 0xA;
        d->limit_1 = 0xFFFF;
        d->limit_2 = 0xF;
        d->p       = 1;
        d->dpl     = 3;
        d->s       = 1;
        d->d       = 1;
        d->g       = 1;
        d->l       = 0;
    }
    // descripteur 5 : data ring 3
    {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + 5;
        memset(d, 0, sizeof(seg_desc_t));
        d->type    = 0x2;
        d->limit_1 = 0xFFFF;
        d->limit_2 = 0xF;
        d->p       = 1;
        d->dpl     = 3;
        d->s       = 1;
        d->d       = 1;
        d->g       = 1;
        d->l       = 0;
    }

    //recharger le GDTR avec la nouvelle limite !
    set_gdtr(gdtr_ptr);

    print_gdt_content(gdtr_ptr);

    // Q13 : DS/ES/FS/GS acceptent un sélecteur ring 3 (DPL=3 >= max(CPL=0, RPL=3))
    set_ds(gdt_usr_seg_sel(5));
    set_es(gdt_usr_seg_sel(5));
    set_fs(gdt_usr_seg_sel(5));
    set_gs(gdt_usr_seg_sel(5));
    print_selectors();

    // SS exige RPL = DPL = CPL : un segment ring 3 lève une #GP tant que CPL=0
#if DEMO == 13
    set_ss(gdt_usr_seg_sel(5));
#endif

    /*
        CS : un far jump ne peut pas changer le CPL, d'où une #GP (index 4) sur le
        ljmp lui-même : userland() n'est jamais exécutée. Pour démarrer une tâche
        ring 3, le noyau doit simuler un retour d'interruption avec IRET (cf. TP3).
    */
    printf("Q13 : far jump vers userland (0x%x), #GP attendue\n", (uint32_t)userland);
    fptr32_t ptr = {.offset = (uint32_t)userland, .segment = gdt_usr_seg_sel(4)};
    farjump(ptr);
}
