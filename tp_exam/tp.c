/* GPLv2 (c) Airbus */
#include <debug.h>
#include <segmem.h>
#include <pagemem.h>
#include <cr.h>
#include <intr.h>
#include <asm.h>
#define NB_PTB 2 // pour mapper kernel qui fait 3 MO et le code .user qui fait 4 MO (une ptb ne mappe que 4Mo)

static tss_t tss;
extern uint8_t __user_start[];
extern uint8_t __user_end[];

/* definition des adresses virtuelles pour user1 et user2 qui point vers la meme shared page*/
#define SHARED_VA_T1 0x007FE000
#define SHARED_VA_T2 0x007FF000

/* Shared Page */
static uint8_t shared_page[4096] __attribute__((aligned(4096)));

/* definition des tasks user1 et user2 */
void user1(void) __attribute__((section(".user")));
void user2(void) __attribute__((section(".user")));

/* definition de sys_counter */
void sys_counter(uint32_t *counter) __attribute__((section(".user")));

/* PGD/PTB POUR user1 et user2 */
static pde32_t pgd_t1[1024] __attribute__((aligned(4096)));
static pde32_t pgd_t2[1024] __attribute__((aligned(4096)));
static pte32_t ptb_t1[NB_PTB][1024] __attribute__((aligned(4096)));
static pte32_t ptb_t2[NB_PTB][1024] __attribute__((aligned(4096)));

/* Piles noyau */
static uint8_t kernel_stack_t1[4096] __attribute__((aligned(4096)));
static uint8_t kernel_stack_t2[4096] __attribute__((aligned(4096)));

/* Piles utilisateur : dans .user (au dessus de 4 Mo) pour etre identity mappees */
static uint8_t user_stack_t1[4096] __attribute__((aligned(4096), section(".user.stack")));
static uint8_t user_stack_t2[4096] __attribute__((aligned(4096), section(".user.stack")));

static int_ctx_t *context1;
static int_ctx_t *context2;
static int current_task; // 0 : Noyeau, 1 : T1, 2 : T2
/* Pointeurs des piles utilisateur */
uint32_t user_esp_t1;
uint32_t user_esp_t2;

/*
	TASKS
*/

void user1(void)
{
	volatile uint32_t *counter = ( volatile uint32_t *)SHARED_VA_T1;

	while (1)
	{
		/* T1 ecris dans dans la page partage */
		(*counter)++; 
		
	}
}
void user2(void)
{
	volatile uint32_t *counter = ( volatile uint32_t *)SHARED_VA_T2;
	while (1)
	{
		/* T2 lit depuis le compteur et appel sys_counter() */
		sys_counter((uint32_t *)counter);
	}
}

/* Setup de l'interface utilisateur */
void sys_counter(uint32_t *counter)
{
	asm volatile(
        "int $0x80"
        :
        : "a"(counter)
        : "memory"
    );
};

/*
	Setup pagination pour T1 et T2
	ptb[0] => kernel
	ptb[1] => user space
*/
void setup_pagination_v1()
{
	debug(" setup PGD user1 et user2 And mapping\n");

	// user_start - user_end
	uint32_t start = (uint32_t)__user_start;
	uint32_t end = (uint32_t)__user_end;

	// pour user1 liking pgd <-> ptb
	pg_set_entry(&pgd_t1[0], PG_KRN | PG_RW, page_get_nr(ptb_t1[0]));
	pg_set_entry(&pgd_t1[1], PG_USR | PG_RW, page_get_nr(ptb_t1[1]));

	// pour user2 liking pgd <-> ptb
	pg_set_entry(&pgd_t2[0], PG_KRN | PG_RW, page_get_nr(ptb_t2[0]));
	pg_set_entry(&pgd_t2[1], PG_USR | PG_RW, page_get_nr(ptb_t2[1]));

	// mapper kernel dans tache user1 et user2
	for (uint32_t i = 0; i < 1024; i++)
	{
		uint32_t addr = i * PAGE_SIZE;
		pg_set_entry(&ptb_t1[0][i], PG_KRN | PG_RW, page_get_nr(addr));
		pg_set_entry(&ptb_t2[0][i], PG_KRN | PG_RW, page_get_nr(addr));
	}

	// mapper user1 et user2
	for (uint32_t addr = start; addr < end; addr += PAGE_SIZE)
	{
		// les piles sont propres a chaque tache, cf. setup_user_stacks()
		if (addr == (uint32_t)user_stack_t1 || addr == (uint32_t)user_stack_t2)
			continue;
		uint32_t index = (addr >> 12) & 0x3FF;
		pg_set_entry(&ptb_t1[1][index], PG_USR, page_get_nr(addr));
		pg_set_entry(&ptb_t2[1][index], PG_USR, page_get_nr(addr));
	}
	debug("T1 PGD = %p, T2 PGD = %p\n", (void *)pgd_t1, (void *)pgd_t2);
	debug("Kernel identity mapped: 0x00000000 - 0x003fffff\n");
	debug("User section: 0x%x - 0x%x\n", start, end - 1);
}

/*
	setup user stacks
*/
void setup_user_stacks(void)
{
	debug("Initialisation des piles utilisateur\n");

	uint32_t phys_t1 = (uint32_t)user_stack_t1;
	uint32_t phys_t2 = (uint32_t)user_stack_t2;

	// identity mapping : chaque pile n'est mappee que dans le PGD de sa tache
	pg_set_entry(&ptb_t1[1][pt32_get_idx(phys_t1)], PG_USR | PG_RW, page_get_nr(phys_t1));
	pg_set_entry(&ptb_t2[1][pt32_get_idx(phys_t2)], PG_USR | PG_RW, page_get_nr(phys_t2));

	user_esp_t1 = phys_t1 + PAGE_SIZE;
	user_esp_t2 = phys_t2 + PAGE_SIZE;
	debug("T1 user stack: VA=PA=0x%x ESP=0x%x\n", phys_t1, user_esp_t1);
	debug("T2 user stack: VA=PA=0x%x ESP=0x%x\n", phys_t2, user_esp_t2);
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
	debug("TSS: SS0=0x%x ESP0=0x%x\n", tss.s0.ss, tss.s0.esp);
}

/*
	Setup shared page
*/
void setup_shared_page(void)
{
	uint32_t phys = (uint32_t)shared_page;

	// T1 : VA 0x007FE000 -> page physique shared_page
	pg_set_entry(&ptb_t1[1][1022], PG_USR | PG_RW, page_get_nr(phys));

	// T2 : VA 0x007FF000 -> page physique shared_page
	pg_set_entry(&ptb_t2[1][1023], PG_USR | PG_RW, page_get_nr(phys));
	debug("Shared page: PA=0x%x T1 VA=0x%x T2 VA=0x%x\n", phys, SHARED_VA_T1, SHARED_VA_T2);
}

/*
Set up context pour les taches
*/
void setup_task_contexts()
{
	debug("Initialisation des contextes des taches\n");
	context1 = (int_ctx_t *)(kernel_stack_t1 + PAGE_SIZE - sizeof(int_ctx_t));
	context1->eip.raw = (uint32_t)user1;
	context1->cs.raw = gdt_usr_seg_sel(3); // stack USR pour code
	context1->ss.raw = gdt_usr_seg_sel(4);
	context1->esp.raw = user_esp_t1;
	context1->eflags.raw = EFLAGS_IF | 0x2; // activer les interuption + bit set 1 reservée.
	debug("T1 context=%p EIP=0x%x ESP=0x%x CS=0x%x SS=0x%x EFLAGS=0x%x\n",
		  (void *)context1, context1->eip.raw, context1->esp.raw, context1->cs.raw, context1->ss.raw, context1->eflags.raw);

	context2 = (int_ctx_t *)(kernel_stack_t2 + PAGE_SIZE - sizeof(int_ctx_t));
	context2->eip.raw = (uint32_t)user2;
	context2->cs.raw = gdt_usr_seg_sel(3);
	context2->ss.raw = gdt_usr_seg_sel(4);
	context2->esp.raw = user_esp_t2;
	context2->eflags.raw = EFLAGS_IF | 0x2;
	debug("T2 context=%p EIP=0x%x ESP=0x%x CS=0x%x SS=0x%x EFLAGS=0x%x\n",
		  (void *)context2, context2->eip.raw, context2->esp.raw, context2->cs.raw, context2->ss.raw, context2->eflags.raw);
}

/*
ordonnanceur
*/
int_ctx_t *schedule(int_ctx_t *ctx)
{
	uint32_t ring = ctx->cs.raw & 3; // recuperer le ring qui tournait pendant l'interurptions
	// le cas ou 1er interruption, noyau actif
	if (current_task == 0 && ring == 0)
	{
		set_cr3((uint32_t)pgd_t1);							  // changer pgd vers T1
		tss.s0.esp = (uint32_t)(kernel_stack_t1 + PAGE_SIZE); // switch esp vers stack de T1
		current_task = 1;
		debug("Switch: kernel -> T1\n");
		return context1;
	}
	// le cas ou T1 interroppu passage ring3 -> ring0
	if (current_task == 1 && ring == 3)
	{
		// basculer vers noyaux
		context1 = ctx;
		set_cr3((uint32_t)pgd_t2);
		tss.s0.esp = (uint32_t)(kernel_stack_t2 + PAGE_SIZE);
		current_task = 2;
		debug("Switch: T1 -> T2\n");
		return context2;
	}
	// le cas T2 interrompu
	if (current_task == 2 && ring == 3)
	{
		context2 = ctx;
		set_cr3((uint32_t)pgd_t1);							  // changer pgd vers T1
		tss.s0.esp = (uint32_t)(kernel_stack_t1 + PAGE_SIZE); // switch esp vers stack de T1
		current_task = 1;
		debug("Switch: T2 -> T1\n");
		return context1;
	}
	return ctx;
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
	setup_tss_v1();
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
	setup_pagination_v1();
	setup_user_stacks();
	setup_task_contexts();
	setup_shared_page();
	set_cr3(pgd_t1);
	set_cr0(get_cr0() | CR0_PG);
	debug("pagination activé\n");
	debug("Active paging: CR3=0x%x CR0=0x%x\n", get_cr3(), get_cr0());
	debug("Activation des interruptions materielles\n");
	intr_init();
	force_interrupts_on();

	while (1) {}
}
