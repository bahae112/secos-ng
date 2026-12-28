/* GPLv2 (c) Airbus */
#include <debug.h>
#include <cr.h>
#include <pagemem.h>
#include <segmem.h>

/*
	Experiences provoquant volontairement une faute, "make clean qemu DEMO=n" :
	  DEMO=3 : pagination activee avec un PGD vide (la VM redemarre en boucle)
	  DEMO=6 : lecture de la PTB alors qu'elle n'est pas mappee (#PF)
	  DEMO=9 : premiere entree du PGD effacee (la VM redemarre en boucle)
*/
#ifndef DEMO
#define DEMO 0
#endif

extern uint32_t __kernel_end__;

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

#if DEMO == 3
	/* Aucune page mappee : #PF, puis #DF, puis triple faute */
	set_cr0(cr0_value | CR0_PG);
#endif

	/*
		activer paggination a l'aide de CR0
		cr0_value |= (1u << 31);
		set_cr0(cr0_value);
		printf("Nouveau CR0 : 0x%08x\n", get_cr0());
	*/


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
	for (uint32_t i = 768; i <= pt32_get_idx(&__kernel_end__); i++) {
		uint32_t physical_address =
			0x00300000 + (i - 768) * 0x1000;

		ptb_ptr[i].p = 1;
		ptb_ptr[i].rw = 1;
		ptb_ptr[i].addr = physical_address >> 12;
	}

	/*
		La GDT de GRUB est en memoire basse : le CPU la relit a chaque exception,
		il faut la mapper pour que l'affichage des #PF fonctionne.
	*/
	gdt_reg_t gdtr;
	get_gdtr(gdtr);
	for (uint32_t i = pt32_get_idx(gdtr.addr); i <= pt32_get_idx(gdtr.addr + gdtr.limit); i++)
		pg_set_entry(&ptb_ptr[i], PG_KRN | PG_RW, i);

	set_cr3(0x600000);

	/*
		Q6  activer la pagination avec bit PG = 1 
		cr0_value |= (1u << 31);
		set_cr0(cr0_value);
		printf("Nouveau CR0 : 0x%08x\n", get_cr0());
	*/

	/*
		printf("ptb_ptr[i].addr = 0x%x \n ",ptb_ptr[768].addr); // probleme car on a active la pagination et le processeur interprete 
		0x601000 comme adresse lineaire alors  Il cherche la correspondance dans les tables de pages.
		Si cette adresse linéaire n'est pas mappée, tu obtiens une exception #PF (Page Fault).
		solution ajouter une entree PTB pour mapper 0x601000 qui correspond a PTB[513]
		Q7 : PGD[1] -> PTB située à 0x602000
	*/

	
	pte32_t* ptb2_ptr = (pte32_t*)0x602000;
	memset(ptb2_ptr, 0, 4096);

	pgd_ptr[1].p = 1;
	pgd_ptr[1].rw = 1;
	pgd_ptr[1].lvl = 0;
	pgd_ptr[1].addr = 0x602000 >> 12;


	// Identity mapping des structures de pagination
	ptb2_ptr[512].p = 1;
	ptb2_ptr[512].rw = 1;
	ptb2_ptr[512].addr = 0x600000 >> 12;  // pour mapper PGD 

	ptb2_ptr[513].p = 1;
	ptb2_ptr[513].rw = 1;
	ptb2_ptr[513].addr = 0x601000 >> 12;  // pour mapper la premiere PTB 

	ptb2_ptr[514].p = 1;
	ptb2_ptr[514].rw = 1;
	ptb2_ptr[514].addr = 0x602000 >> 12;  // pour mapper la deuxieme PTB 

	/*
		on a resolu le probleme de pagination il faut aussi mapper les adresses virtuels de PTB et PGD pour acceger a leurs contenu 
		activer la pagination 
		cr0_value |= (1u << 31);
		set_cr0(cr0_value);
		printf("Nouveau CR0 : 0x%08x\n", get_cr0());

		printf("ptb_ptr[768].addr  = 0x%x\n", ptb_ptr[768].addr);  
		printf("ptb2_ptr[512].addr = 0x%x\n", ptb2_ptr[512].addr);
		Q7  MAPPER 0xc0000000 a ladresse de PGD pour permettre de la modifier 
	*/


	/*
		PTB dediee : en reutilisant ptb2, 0x400000 (PGD[1]) pointerait aussi sur le PGD.
		0xc0000000 -> PGD[768] -> ptb3[0] -> 0x600000
	*/
	pte32_t* ptb3_ptr = (pte32_t*)0x603000;
	memset(ptb3_ptr, 0, 4096);
	pg_set_entry(&pgd_ptr[768], PG_KRN | PG_RW, page_get_nr(ptb3_ptr));
	pg_set_entry(&ptb3_ptr[0], PG_KRN | PG_RW, page_get_nr(pgd_ptr));

	/*
		cr0_value |= (1u << 31);
		set_cr0(cr0_value);
		printf("Nouveau CR0 : 0x%08x\n", get_cr0());

		printf("ptb_ptr[768].addr  = 0x%x\n", ptb_ptr[768].addr);  
		printf("ptb2_ptr[512].addr = 0x%x\n", ptb2_ptr[512].addr);
		printf("ptb2_ptr[512].addr = 0x%x\n", ptb2_ptr[0].addr);

		Q8  mapper les adresses virtuels 0x700000 , 0x7ff000 avec 0x2000
		0x700000 -> 0x2000
	*/

	ptb2_ptr[768].p = 1;
	ptb2_ptr[768].rw = 1;
	ptb2_ptr[768].lvl = 0;
	ptb2_ptr[768].addr = 0x2000 >> 12;

	// 0x7FF000 -> 0x2000
	ptb2_ptr[1023].p = 1;
	ptb2_ptr[1023].rw = 1;
	ptb2_ptr[1023].lvl = 0;
	ptb2_ptr[1023].addr = 0x2000 >> 12;

#if DEMO == 6
	/* On retire le mapping de la PTB pour observer la #PF */
	ptb2_ptr[513].raw = 0;
#endif

	set_cr0(cr0_value | CR0_PG);
	printf("Nouveau CR0 : 0x%08x\n", get_cr0());

	// Q6
	printf("ptb_ptr[768].addr  = 0x%x\n", ptb_ptr[768].addr);
	printf("ptb2_ptr[512].addr = 0x%x\n", ptb2_ptr[512].addr);

	// Q7 : modifier le PGD via 0xc0000000, la modification est visible a 0x600000
	pde32_t *pgd_virt = (pde32_t *)0xc0000000;
	pgd_virt[2].avl = 5;
	printf("PGD via 0xc0000000 : pgd[2] = 0x%x, via 0x600000 : 0x%x\n",
	       pgd_virt[2].raw, pgd_ptr[2].raw);
	pgd_virt[2].raw = 0;

	// Q8
	printf("Adresse 0x700000 : %s\n", (char*)0x700000);
	printf("Adresse 0x7ff000 : %s\n", (char*)0x7ff000);

	/*
		Q9 : juste apres l'effacement, rien ne se passe : les traductions du noyau
		sont encore dans la TLB. Des qu'elle est videe (rechargement de CR3), le code
		du noyau, sa pile et l'IDT ne sont plus mappes : #PF, #DF, triple faute, et
		la VM redemarre.
	*/
#if DEMO == 9
	pgd_virt[0].raw = 0;
	printf("PGD[0] efface, le noyau tourne encore grace a la TLB\n");
	set_cr3((uint32_t)pgd_ptr);
	printf("jamais affiche\n");
#endif
}
