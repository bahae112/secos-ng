/* GPLv2 (c) Airbus */
#ifndef __SEGMEM_H__
#define __SEGMEM_H__

#include <types.h>
#include <gpr.h>

typedef struct descriptor_table_register
{
   uint16_t  limit;
   raw32_t   base;

} __attribute__((packed)) dt_reg_t;

/*
** Segment Selector
*/
#define SEG_SEL_GDT    0
#define SEG_SEL_LDT    1

#define SEG_SEL_KRN    0
#define SEG_SEL_USR    3

typedef union segment_selector
{
   struct
   {
      uint16_t    rpl:2;    /* bits 0-1  requested privilege level */
      uint16_t    ti:1;     /* bit  2    table indicator gdt(0) or ldt(1) */
      uint16_t    index:13; /* bits 3-15 index in descriptor table */

   } __attribute__((packed));

   uint16_t raw;

} __attribute__((packed)) seg_sel_t;

#define dt_seg_sel(idx,ti,rpl)      (((idx)<<3)|((ti)<<2)|(rpl))
#define gdt_seg_sel(idx,rpl)        dt_seg_sel(idx,SEG_SEL_GDT,rpl)
#define ldt_seg_sel(idx,rpl)        dt_seg_sel(idx,SEG_SEL_LDT,rpl)
#define gdt_krn_seg_sel(idx)        gdt_seg_sel(idx,SEG_SEL_KRN)
#define gdt_usr_seg_sel(idx)        gdt_seg_sel(idx,SEG_SEL_USR)

/*
** Segment Descriptor
*/
#define SEG_DESC_DATA_R             0x0
#define SEG_DESC_DATA_RA            0x1
#define SEG_DESC_DATA_RW            0x2
#define SEG_DESC_DATA_RWA           0x3
#define SEG_DESC_DATA_ER            0x4
#define SEG_DESC_DATA_ERA           0x5
#define SEG_DESC_DATA_ERW           0x6
#define SEG_DESC_DATA_ERWA          0x7

#define SEG_DESC_CODE_X             0x8
#define SEG_DESC_CODE_XA            0x9
#define SEG_DESC_CODE_XR            0xa
#define SEG_DESC_CODE_XRA           0xb
#define SEG_DESC_CODE_CX            0xc
#define SEG_DESC_CODE_CXA           0xd
#define SEG_DESC_CODE_CXR           0xe
#define SEG_DESC_CODE_CXRA          0xf

#define SEG_DESC_SYS_TSS_AVL_16     0x1
#define SEG_DESC_SYS_LDT            0x2
#define SEG_DESC_SYS_TSS_BUSY_16    0x3
#define SEG_DESC_SYS_CALL_GATE_16   0x4
#define SEG_DESC_SYS_TASK_GATE      0x5
#define SEG_DESC_SYS_INTR_GATE_16   0x6
#define SEG_DESC_SYS_TRAP_GATE_16   0x7
#define SEG_DESC_SYS_TSS_AVL_32     0x9
#define SEG_DESC_SYS_TSS_BUSY_32    0xb
#define SEG_DESC_SYS_CALL_GATE_32   0xc
#define SEG_DESC_SYS_INTR_GATE_32   0xe
#define SEG_DESC_SYS_TRAP_GATE_32   0xf

#define SEG_DESC_SYS_LDT_64         0x2
#define SEG_DESC_SYS_TSS_AVL_64     0x9
#define SEG_DESC_SYS_TSS_BUSY_64    0xb
#define SEG_DESC_SYS_CALL_GATE_64   0xc
#define SEG_DESC_SYS_INTR_GATE_64   0xe
#define SEG_DESC_SYS_TRAP_GATE_64   0xf

typedef union segment_descriptor
{
   struct
   {
      uint64_t    limit_1:16;    /* bits 00-15 of the segment limit */
      uint64_t    base_1:16;     /* bits 00-15 of the base address */
      uint64_t    base_2:8;      /* bits 16-23 of the base address */
      uint64_t    type:4;        /* segment type */
      uint64_t    s:1;           /* descriptor type */
      uint64_t    dpl:2;         /* descriptor privilege level */
      uint64_t    p:1;           /* segment present flag */
      uint64_t    limit_2:4;     /* bits 16-19 of the segment limit */
      uint64_t    avl:1;         /* available for fun and profit */
      uint64_t    l:1;           /* longmode */
      uint64_t    d:1;           /* default length, depend on seg type */
      uint64_t    g:1;           /* granularity */
      uint64_t    base_3:8;      /* bits 24-31 of the base address */

   } __attribute__((packed));

   raw64_t;

} __attribute__((packed)) seg_desc_t;

/*
** Global descriptor table
*/
typedef struct global_descriptor_table_register
{
   uint16_t            limit;           /* dt limit = size - 1 */
   union                                /* base address */
   {
      offset_t         addr;
      seg_desc_t       *desc;
   };

} __attribute__((packed)) gdt_reg_t;

/*
** Local descriptor table
*/
typedef struct local_descriptor_table_register
{
   seg_sel_t           sel;      /* segment selector */
   uint16_t            limit;    /* segment limit */
   union                         /* base address */
   {
      offset_t         addr;
      seg_desc_t       *desc;
   };

} __attribute__((packed)) ldt_reg_t;



/*
** Task state segment structures
*/
typedef struct task_state_segment_stack
{
   uint32_t esp;  /* Sommet de la pile a utiliser au changement de privilege */
   uint16_t ss;   /* Selecteur du segment de pile correspondant */
   uint16_t pad;  /* Bits reserves */

} __attribute__((packed)) tss_stack_t;

typedef struct task_state_segment_maps
{
   uint16_t addr;      /* Offset du bitmap d'E/S depuis la base de la TSS */
   uint8_t  intr[32];  /* Bitmap de redirection d'interruptions en mode virtual-8086 */
   uint8_t  io[8192];  /* Permissions des 65536 ports d'E/S (1 = interdit) */
   uint8_t  boundary;  /* Octet final du bitmap d'E/S, normalement 0xff */

} __attribute__((packed)) tss_maps_t;

typedef union task_state_segment_trap
{
   struct
   {
      uint16_t on:1;   /* Demande une exception #DB apres un changement de tache materiel */
      uint16_t pad:15; /* Bits reserves */

   } __attribute__((packed));

   uint16_t    raw; /* Valeur brute des 16 bits */

} __attribute__((packed)) tss_trap_t;

/*
** 32 bits TSS
*/
typedef struct task_state_segment
{
   uint16_t     back_link, r1; /* Selecteur de la TSS precedente, r1 reserve */

   tss_stack_t  s0; /* Pile ring 0 : SS0 et ESP0, utilises pour entrer dans le noyau */
   tss_stack_t  s1; /* Pile ring 1 : SS1 et ESP1 */
   tss_stack_t  s2; /* Pile ring 2 : SS2 et ESP2 */

   /* Contexte CPU utilise lors d'un changement de tache materiel. */
   uint32_t     cr3;     /* Adresse physique du repertoire de pages et ses flags */
   uint32_t     eip;     /* Adresse de l'instruction a executer */
   eflags_reg_t eflags;  /* Flags et etat du processeur */
   gpr_t        gpr;     /* Registres generaux : EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI */
   uint16_t     es, r5;  /* Selecteur de segment supplementaire, r5 reserve */
   uint16_t     cs, r6;  /* Selecteur du segment de code, r6 reserve */
   uint16_t     ss, r7;  /* Selecteur du segment de pile, r7 reserve */
   uint16_t     ds, r8;  /* Selecteur du segment de donnees, r8 reserve */
   uint16_t     fs, r9;  /* Selecteur de segment supplementaire, r9 reserve */
   uint16_t     gs, r10; /* Selecteur de segment supplementaire, r10 reserve */
   uint16_t     ldt, r11; /* Selecteur de la LDT, r11 reserve */

   tss_trap_t   trap; /* Controle de l'exception de debug lors d'un changement de tache */
   tss_maps_t   maps; /* Offset et bitmaps de permissions */

} __attribute__((packed)) tss_t;

/*
** Various segmentation related cpu instructions
*/
#define get_seg_sel(_reg_)                                              \
   ({                                                                   \
      uint16_t seg;                                                     \
      asm volatile ("movw %%"#_reg_", %%ax":"=a"(seg));                 \
      seg;                                                              \
   })

#define set_seg_sel(_sel_,_reg_)                        \
   asm volatile ("movw %%ax, %%"#_reg_ ::"a"(_sel_))

#define get_ss()     get_seg_sel(ss)
#define get_ds()     get_seg_sel(ds)
#define get_es()     get_seg_sel(es)
#define get_fs()     get_seg_sel(fs)
#define get_gs()     get_seg_sel(gs)

#define set_ss(v)    set_seg_sel(v,ss)
#define set_ds(v)    set_seg_sel(v,ds)
#define set_es(v)    set_seg_sel(v,es)
#define set_fs(v)    set_seg_sel(v,fs)
#define set_gs(v)    set_seg_sel(v,gs)


#define get_gdtr(aLocation)       \
   asm volatile ("sgdt %0"::"m"(aLocation):"memory")
#define get_ldtr(aLocation)       \
   asm volatile ("sldt %0"::"m"(aLocation):"memory")
#define get_tr(aLocation)         \
   asm volatile ("str   %0"::"m"(aLocation):"memory")

#define set_gdtr(val)             \
   asm volatile ("lgdt  %0"::"m"(val):"memory")
#define set_ldtr(val)             \
   asm volatile ("lldt  %0"::"m"(val):"memory")
#define set_tr(val)               \
   asm volatile ("ltr   %%ax"::"a"(val))

#define farjump(_fptr)            \
   asm volatile ("ljmp  *%0"::"m"(_fptr):"memory");
#define set_cs_eip(_cs,_eip)      \
   asm volatile ("ljmp  %0, %1"::"i"(_cs), "i"(_eip))
#define set_cs(_cs)               \
   asm volatile ("ljmp  %0, $1f ; 1:"::"i"(_cs))

#endif
