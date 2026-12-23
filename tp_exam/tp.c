/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <pagemem.h>
#include <cr.h>
#define NB_PTB 2  // pour mapper kernel qui fait 3 MO et le code .user qui fait 4 MO 

static tss_t tss;
extern uint8_t __user_start[];
extern uint8_t __user_end[];

/* definition des adresses virtuelles pour user1 et user2 qui point vers la meme shared page*/
#define SHARED_VA_T1 0x007FE000
#define SHARED_VA_T2 0x007FF000

/* definition des adresses virtuelles pour user1 et user2 pour les piles utilisateurs */
#define USER_STACK_VA 0x007FC000

/* Shared Page */
static uint8_t shared_page[4096] __attribute__((aligned(4096)));

/* definition des tasks user1 et user2 */
void user1(void) __attribute__((section(".user")));
void user2(void) __attribute__((section(".user")));

/* PGD/PTB POUR user1 et user2 */
static pde32_t pgd_t1[1024] __attribute__((aligned(4096)));
static pde32_t pgd_t2[1024] __attribute__((aligned(4096)));
static pte32_t ptb_t1[NB_PTB][1024] __attribute__((aligned(4096)));
static pte32_t ptb_t2[NB_PTB][1024] __attribute__((aligned(4096)));

/* Piles noyau */
static uint8_t kernel_stack_t1[4096] __attribute__((aligned(4096)));
static uint8_t kernel_stack_t2[4096] __attribute__((aligned(4096)));

/* Piles utilisateur */
static uint8_t user_stack_t1[4096] __attribute__((aligned(4096)));
static uint8_t user_stack_t2[4096] __attribute__((aligned(4096)));

/* Pointeurs des piles utilisateur */
uint32_t user_esp_t1;
uint32_t user_esp_t2;


/*
	TASKS 
*/

void user1(void){
	while(1){
		/* T1 ecris dans dans la page partage */
	}
}
void user2(void){
	while(1){
		/* T2 lit depuis le compteur et appel sys_counter() */
	}
}

/*
	setup pagination pour T1 et T2 
*/
void setup_pagination_v1(){
	debug(" setup PGD user1 et user2 And mapping");

	// user_start - user_end
	uint32_t start = (uint32_t) __user_start;
	uint32_t end   = (uint32_t) __user_end; 
	
	// pour user1
	pg_set_entry(&pgd_t1[0], PG_KRN | PG_RW, page_get_nr(ptb_t1[0])); 
	pg_set_entry(&pgd_t1[1], PG_USR | PG_RW, page_get_nr(ptb_t1[1])); 

	// pour user2
	pg_set_entry(&pgd_t2[0], PG_KRN | PG_RW, page_get_nr(ptb_t2[0])); 
	pg_set_entry(&pgd_t2[1], PG_USR | PG_RW, page_get_nr(ptb_t2[1])); 

	// mapper kernel dans tache user1 et user2
	for( uint32_t i = 0 ; i < 1024 ; i++ ){   
		uint32_t addr = i * PAGE_SIZE;
		pg_set_entry(&ptb_t1[0][i], PG_KRN | PG_RW, page_get_nr(addr));
		pg_set_entry(&ptb_t2[0][i], PG_KRN | PG_RW, page_get_nr(addr));
	}

	// mapper user1 et user2 
	for( uint32_t addr = start ; addr < end ; addr += PAGE_SIZE ){
		uint32_t index = ( addr >> 12 ) & 0x3FF;
		pg_set_entry(&ptb_t1[1][index], PG_USR , page_get_nr(addr));
		pg_set_entry(&ptb_t2[1][index], PG_USR , page_get_nr(addr));
	}
}


/*
	setup user stacks 
*/
void setup_user_stacks(void)
{
	debug("Initialisation des piles utilisateur\n");

	uint32_t phys_t1 = (uint32_t) user_stack_t1;
	uint32_t phys_t2 = (uint32_t) user_stack_t2;

	// mapping de la pile user1 et user2 ( 4 KB )
	pg_set_entry(&ptb_t1[1][1020],PG_USR | PG_RW,page_get_nr(phys_t1));
	pg_set_entry(&ptb_t2[1][1020],PG_USR | PG_RW,page_get_nr(phys_t2));
	
	// Meme sommet virtuel pour les deux taches
	user_esp_t1 = USER_STACK_VA + PAGE_SIZE;
    user_esp_t2 = USER_STACK_VA + PAGE_SIZE;
}

/*
	setup TSS 
*/
void setup_tss_v1()
{
	debug("Initialisation des piles noyau a la pile noyau de T1 \n");

	tss.s0.ss = gdt_krn_seg_sel(2);

	// Pile noyau initiale de T1
    tss.s0.esp = (uint32_t)(kernel_stack_t1 + 4096);

	tss.maps.addr = sizeof(tss);

}

/* 
	Setup shared page 
*/
void setup_shared_page(void)
{
	uint32_t phys = (uint32_t) shared_page;

	// T1 : VA 0x007FE000 -> page physique shared_page 
    pg_set_entry(&ptb_t1[1][1022],PG_USR | PG_RW,page_get_nr(phys));

	// T2 : VA 0x007FF000 -> page physique shared_page 
    pg_set_entry(&ptb_t2[1][1023],PG_USR | PG_RW,page_get_nr(phys));
}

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
	// setup_gdt();
	// setup_pagination_v1();
	// setup_user_stacks();
	// setup_shared_page();
	// set_cr3(pgd_t1);
    // set_cr0(get_cr0() | CR0_PG);
}
