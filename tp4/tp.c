/* GPLv2 (c) Airbus */
#include <debug.h>
#include <cr.h>
#include <pagemem.h>
void tp() {
	// Q1
	uint32_t cr3_value ;
	cr3_value = get_cr3();
	printf("Ancien CR3  : 0x%x\n", cr3_value);

	// Q2
	pde32_t* pgd_ptr = (pde32_t *)0x600000;
	memset(pgd_ptr, 0, 4096);
	set_cr3((uint32_t)pgd_ptr);
	printf("Nouveau CR3 = 0x%08x\n", get_cr3());

	// Q3
	uint32_t cr0_value;
	cr0_value = get_cr0();
	printf("Ancien CR0 : 0x%x\n", cr0_value);

	// activer paggination a l'aide de CR0
	//cr0_value |= (1u << 31);
	//set_cr0(cr0_value);
	//printf("Nouveau CR0 : 0x%08x\n", get_cr0());

	// Q4 
	// allocation de la PTB (pte32_t*)
	pte32_t* ptb_ptr = (pte32_t*)0x601000;
	memset(ptb_ptr, 0, 4096);

	// Q5
	/*
			Type           Décalage Adr. vir.  Adr.phys.  T.Fich. T.Mém.  Fan Alignement
			LOAD           0x000094 0x00300000 0x00300000 0x0000c 0x0000c RWE 0x4
			LOAD           0x000001 0x00300010 0x00300010 0x00000 0x02000 RW  0x10
			LOAD           0x0000b0 0x00302010 0x00302010 0x02940 0x03570 RWE 0x20
		plage  0x00300000 - 0x00302010 + 0x03570  =  Plage : 0x00300000 → 0x0030557F
		ET DONC ON AURA Pou adresse 0x00300000 --> PGD[0] --> PTB[768] --> 0x00300000 " qui donne identity mapping
	*/
	pgd_ptr[0].p = 1;
	pgd_ptr[0].rw = 1;
	pgd_ptr[0].lvl = 0;
	pgd_ptr[0].addr = 0x601000 >> 12;  // adresse de PTB 

	// Identity mapping des pages du noyau
	for (int i = 768; i <= 773; i++) {
		uint32_t physical_address =
			0x00300000 + (i - 768) * 0x1000;

		ptb_ptr[i].p = 1;
		ptb_ptr[i].rw = 1;
	ptb_ptr[i].addr = physical_address >> 12;	
	}
	set_cr3(0x600000);
	


}
