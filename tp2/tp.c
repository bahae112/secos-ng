/* GPLv2 (c) Airbus */
#include <debug.h>
#include <intr.h>
void bp_handler() {  // sauvegardeer Eflags cs , eip 
   // TODO
   //uint32_t val;
   //asm volatile ("mov 4(%%ebp), %0":"=r"(val));
   //debug("la valeur de ebp - 4 :  0x%x \n",val);
   //debug("ceci est le handler de BP ");
   asm volatile ("pusha");  // on doit sauvegarder les registres generaux qui ne sont pas sauvegarde par le cpu
   debug("#BP handler\n");
   asm volatile("popa \n\t leave \n\t iret"); // leave fait esp = ebp et pop ebp 
}

void bp_trigger() {
	// TODOt
	asm volatile ("int3");
	
}

void tp() {
	// TODO print idtr
	intr_init();
	idt_reg_t idtr;
	get_idtr(idtr);
	printf("---------------------------Q1-------------------------------------\n");
	debug("IDT BASE   = 0x%x\n", (uint32_t)idtr.addr);
	debug("IDT LIMIT   = 0x%x\n", (uint32_t)idtr.limit);
	
	printf("---------------------------Q3-------------------------------------\n");
	//uint32_t bp_desc_inter = (uint32_t) (idtr.addr  + 3 *16 );
	int_desc_t *bp_desc = &idtr.desc[3];  // vecteur 3
	uint32_t addr = (uint32_t)bp_handler;
	bp_desc->offset_1 = ( addr & 0xFFFF );
	bp_desc->offset_2 = (( addr >> 16) & 0xFFFF );
	// TODO call bp_trigger
	bp_trigger();
	printf("---------------------------Q5-------------------------------------\n");
	// la derniere instruction c'est ret qui fait pop de return adresse qui instruction suivante 
	// le probleme avec ret dans la gestion des interruption ca restaure pas les Eflags et le cs et ca pop que le eip 
	// du coup ca jump en eip et n as pas le contexte et va executer aleatoirement 
	// IRET : restaure les registres stocke par le cpu automatiquement 
	// POPA : le noyau fait mannuellement popa pour restaurer les registres generaux 
	// il faut utiliser iret et pas ret cest elle qui restaure le contexte 
	printf("---------------------------Q7-------------------------------------\n");
	//  uint32_t val;
	// asm volatile ("mov 4(%%ebp), %0":"=r"(val));
	// la signification de la valeur de return adress apres lappel de linterruption dans trigger
	printf("---------------------------Q8-------------------------------------\n");
	//Qu'est-ce qui n'est pas stocké par le CPU à l'arrivée d'une interruption et qu'il est impératif de sauvegarder avant tout traitement de l'interruption ?
	// ce qui n'est pas stocke cest les registres generaux et c le kernel qui doit stocke ces informations 
	// le kernel doit stocke EAX , EBX , ECX , EDX , ESI , EDI ,EBP ...
	// LE CPU SAUVEGARDE : EFLAGS , CS , EIP , !(SS , ERROR CODE)
	printf("---------------------------Q9-------------------------------------\n");
	// asm volatile("popa \n\t leave \n\t iret"); 
   //bp_trigger();
}
