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
    gdt_reg_t gdtr;
    get_gdtr(gdtr);
    debug("GDT base   = 0x%x\n", (uint32_t)gdtr.addr);
    debug("GDT limite = 0x%x\n", (uint32_t)gdtr.limit);
    print_gdt_content(gdtr);

    // Q3 : lire les sélecteurs
    uint16_t seg = get_ds();
    printf("ds = 0x%x\n", seg);
    // ... (idem)

    // Q5 : construire la GDT
    gdt_reg_t gdtr_ptr;
    gdtr_ptr.addr  = 0x200000;   //  vérifie que cette adresse est libre
    gdtr_ptr.limit = 0x17;       // 3 descripteurs

    //  Initialisation PROPRE : memset à 0 d'abord
    memset((void *)gdtr_ptr.addr, 0, 5 * sizeof(seg_desc_t));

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

    // Q7 : recharger CS et DS avec les sélecteurs ring 0
    set_cs(gdt_krn_seg_sel(1));
    set_ds(gdt_krn_seg_sel(2));
    set_es(gdt_krn_seg_sel(2));  
    set_fs(gdt_krn_seg_sel(2));
    set_gs(gdt_krn_seg_sel(2));
    seg = get_ds();  
    printf("ds = 0x%x\n", seg);
    seg = get_seg_sel(cs);  
    printf("cs = 0x%x\n", seg);

    /*
            Q8 : charger un descripteur de CODE dans DS
            Ceci est autorisé au chargement MAIS tout accès data via DS lèvera #GP.
            NE PAS faire d'accès mémoire via DS ensuite !
            set_ds(gdt_krn_seg_sel(1));  // ← à ne faire que si tu ne touches plus à DS
    */

    seg = get_ds();  
    printf("ds = 0x%x\n", seg);
    /*
        Q9 : descripteur de données à 0x600000, limite 32 octets
        ...

        Q10 : charger ES avec ce descripteur
        set_es(gdt_krn_seg_sel(3));
        ...

        Q11 : _memcpy8 → dst=0 écrase la mémoire à l'adresse 0 !
            À NE PAS EXÉCUTER tel quel, ou vérifier _memcpy8.
        _memcpy8(dst, src, 80);   // ← commente pour tester
    */


    // Q12 : ajouter les descripteurs ring 3
    gdtr_ptr.limit = 0x27;   // 5 descripteurs
    // descripteur 3 : code ring 3
    {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + 3;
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
    // descripteur 4 : data ring 3
    {
        seg_desc_t *d = (seg_desc_t *)gdtr_ptr.addr + 4;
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

    // Q13 : charger un sélecteur ring 3 dans DS (CPL=0, RPL=3, DPL=3 → OK)
    set_ds(gdt_krn_seg_sel(4));  // avec gdt_krn_seg_sel(n) on a (n << 3) | 0 donc RPL = 0
    set_es(gdt_krn_seg_sel(4));   // avec gdt_krn_seg_sel(n) on a (n << 3) | 3 donc RPL = 3
    set_fs(gdt_krn_seg_sel(4));
    set_gs(gdt_krn_seg_sel(4));
    // CS reste ring 0 → CPL reste 0 → pas de vrai passage ring 3

    /*
        farjump
        fptr32_t ptr = {.segment = c3_sel, .offset = (uint32_t)userland};
        farjump(ptr);
    */

}