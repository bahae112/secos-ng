/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <pagemem.h>
#include <cr.h>

static tss_t tss;

/*
Initier la PGD
*/
void setup_pagination()
{
	// reserver de l'espace pour une PDE de 1024 entrées
	static pde32_t table_pdg[1024] __attribute__((aligned(4096)));
	static pte32_t table_ptb[1024] __attribute__((aligned(4096)));
	debug("linking PDG with PTB \n");
	pg_set_entry(&table_pdg[0], PG_KRN | PG_RW, page_get_nr(table_ptb));

	for (uint32_t i = 0; i < 1024; i++)
	{
		uint32_t addr = i * PAGE_SIZE;
		pg_set_entry(&table_ptb[i], PG_KRN | PG_RW, page_get_nr(addr));
	}
	debug("activation de la pagination...\n");
	set_cr3(table_pdg);
	set_cr0(get_cr0() | CR0_PG);
}

void setup_tss()
{
	// reserver espace d'une page kernel
	static uint8_t kernel_stack[4096] __attribute__((aligned(4096)));
	tss.s0.ss = gdt_krn_seg_sel(2);
	tss.s0.esp = (uint32_t)(kernel_stack + 4096); // pile augmente vers address plus faible donc esp est dans la fin de la page.
	tss.maps.addr = sizeof(tss);				  // pour interdire aux tâches ring 3 les accès directs aux ports d'E/S.
}

/*
Initie la GDT en mode FLAT avec 4 entrées + TSS
remplis les segements kernels
*/
void setup_gdt()
{

	// reserver les descripteurs (GDT est aligné sur une page 4096)
	static seg_desc_t table[6] __attribute__((aligned(4096)));
	gdt_reg_t reg;
	gdt_reg_t *gdtr = &reg;

	gdtr->limit = 6 * 8 - 1;	  // chaque ligne a 8 octets
	gdtr->addr = (offset_t)table; // addr de base de la GDT

	// 1 segments SEG_DESC_CODE_XR
	gdtr->desc[1].limit_1 = 0xffff; // 16 bits bas de la limites
	gdtr->desc[1].limit_2 = 0xf;	// 4 bits hauts de la limite
	gdtr->desc[1].base_1 = 0;
	gdtr->desc[1].base_2 = 0;
	gdtr->desc[1].base_3 = 0;
	gdtr->desc[1].g = 1;
	gdtr->desc[1].d = 1;
	gdtr->desc[1].s = 1;
	gdtr->desc[1].p = 1;
	gdtr->desc[1].dpl = 0;	  // ring 0
	gdtr->desc[1].type = 0xa; // Code RX

	// 2 segement SEG_DESC_DATA_RW
	gdtr->desc[2].limit_1 = 0xffff; // 16 bits bas de la limites
	gdtr->desc[2].limit_2 = 0xf;	// 4 bits hauts de la limite
	gdtr->desc[2].base_1 = 0;
	gdtr->desc[2].base_2 = 0;
	gdtr->desc[2].base_3 = 0;
	gdtr->desc[2].g = 1;
	gdtr->desc[2].d = 1;
	gdtr->desc[2].s = 1;
	gdtr->desc[2].p = 1;
	gdtr->desc[2].dpl = 0;	  // ring 0
	gdtr->desc[2].type = 0x2; // donnes RW

	// 3 segment SEG_DESC_CODE_XR
	gdtr->desc[3].limit_1 = 0xffff; // 16 bits bas de la limites
	gdtr->desc[3].limit_2 = 0xf;	// 4 bits hauts de la limite
	gdtr->desc[3].base_1 = 0;
	gdtr->desc[3].base_2 = 0;
	gdtr->desc[3].base_3 = 0;
	gdtr->desc[3].g = 1;
	gdtr->desc[3].d = 1;
	gdtr->desc[3].s = 1;
	gdtr->desc[3].p = 1;
	gdtr->desc[3].dpl = 3;	  // ring 3
	gdtr->desc[3].type = 0xa; // code RX

	// 4 segment SEG_DESC_DATA_RW
	gdtr->desc[4].limit_1 = 0xffff; // 16 bits bas de la limites
	gdtr->desc[4].limit_2 = 0xf;	// 4 bits hauts de la limite
	gdtr->desc[4].base_1 = 0;
	gdtr->desc[4].base_2 = 0;
	gdtr->desc[4].base_3 = 0;
	gdtr->desc[4].g = 1;
	gdtr->desc[4].d = 1;
	gdtr->desc[4].s = 1;
	gdtr->desc[4].p = 1;
	gdtr->desc[4].dpl = 3;	  // ring 3
	gdtr->desc[4].type = 0x2; // donner RW

	debug("Setting up TSS \n");
	// 5 segment TSS
	offset_t tss_addr = (offset_t)&tss;
	uint32_t tss_limit = sizeof(tss) - 1;
	gdtr->desc[5].limit_1 = tss_limit & 0xffff;
	gdtr->desc[5].limit_2 = (tss_limit >> 16) & 0xf;
	gdtr->desc[5].base_1 = tss_addr & 0xffff;
	gdtr->desc[5].base_2 = (tss_addr >> 16) & 0xff;
	gdtr->desc[5].base_3 = (tss_addr >> 24) & 0xff;
	gdtr->desc[5].g = 0;
	gdtr->desc[5].d = 0;
	gdtr->desc[5].s = 0;
	gdtr->desc[5].p = 1;
	gdtr->desc[5].l = 0;
	gdtr->desc[5].avl = 0;
	gdtr->desc[5].dpl = 0;
	gdtr->desc[5].type = SEG_DESC_SYS_TSS_AVL_32;

	set_gdtr(reg);

	// remplir les segments necessaire :
	set_cs(gdt_krn_seg_sel(1));
	set_ds(gdt_krn_seg_sel(2));
	setup_tss();
	set_tr(gdt_krn_seg_sel(5));
	uint16_t tr;
	get_tr(tr);
	debug("TSS set successfully at 0x%x \n", tr);
}

void tp()
{
	debug("chargement de la GDT...\n");
	setup_gdt();
	debug("Chargement de la GDT success\n");
	debug("Setting up pagination ...\n");
	setup_pagination();
	debug("pagination activé\n");
}
