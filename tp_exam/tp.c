/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>

/*
Initie la GDT en mode FLAT avec 4 entrées
remplis les segements kernels
*/
void setup_gdt()
{

	// reserver les descripteurs (GDT est aligné sur une page 4096)
	static seg_desc_t table[5] __attribute__((aligned(4096)));
	gdt_reg_t reg;
	gdt_reg_t *gdtr = &reg;

	gdtr->limit = 5 * 8 - 1;	  // chaque ligne a 8 octets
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

	set_gdtr(reg);

	// remplir les segments necessaire :
	set_cs(gdt_krn_seg_sel(1));
	set_ds(gdt_krn_seg_sel(2));
}

void tp()
{
	debug("chargement de la GDT...\n");
	setup_gdt();
	debug("Chargement de la GDT success\n");
}