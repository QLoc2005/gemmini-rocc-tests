#ifndef GEMMINI_PFU2_ABI_H
#define GEMMINI_PFU2_ABI_H

/* PFU V2 commands and fields (spec V1.0, chapter 13 and 14.8). Include after gemmini.h with a generated header that
 * defines HAS_PFU2. Every command is a RoCC instruction to the Gemmini of XCUSTOM_ACC and goes to the StoreController
 * queue in program order with the store commands (spec 13.1). */

#include <stdint.h>

#define PFU2_LOAD_FUNCT7 0x1au
#define PFU2_CONFIG_FUNCT7 0x1bu
#define PFU2_SCALE_LOAD_FUNCT7 0x1cu
#define PFU2_SETB_FUNCT7 0x1du

/* Status codes of a job completion (spec table errtab). */
#define PFU2_STATUS_SUCCESS 0x00u
#define PFU2_STATUS_LOAD_DMA_ERROR 0x01u
#define PFU2_STATUS_LOAD_USED_BANK 0x02u

/* OP codes (spec table optab) and fields of PFU_CONFIG (spec table cfgtab). */
#define PFU2_OP_ACT 0u
#define PFU2_OP_SOFTMAX 1u
#define PFU2_OP_SOFTMAX_ATTN 2u
#define PFU2_OP_LOGSOFTMAX 3u
#define PFU2_OP_LAYERNORM 4u
#define PFU2_OP_RMSNORM 5u
#define PFU2_OP_L2NORM 6u
#define PFU2_OP_DFL 7u
#define PFU2_OP_ROWSCALE 8u
#define PFU2_OP_MEAN 9u
#define PFU2_OP_GROUPNORM 10u
#define PFU2_OP_MUL 11u
#define PFU2_OP_ROPE 13u
#define PFU2_PHASE_APPLY 0u
#define PFU2_PHASE_MAX 1u
#define PFU2_PHASE_SUM 2u
#define PFU2_PHASE_RESULT 3u
#define PFU2_DST_STORE 0u
#define PFU2_DST_COMPUTE 1u

/* PFU_CONFIG rs1 for the common case: bank, enable, destination, OP, phase. Other fields: see spec table cfgtab. */
#define PFU2_CONFIG_RS1(bank, enable, dst, op, phase) \
  (((uint64_t)(bank) & 1u) | (((uint64_t)(enable) & 1u) << 2) | (((uint64_t)(dst) & 1u) << 3) | \
   (((uint64_t)(op) & 15u) << 4) | (((uint64_t)(phase) & 3u) << 8))
/* PASS mode of one destination: ENABLE = 0, every other field 0 (spec 13.2). */
#define PFU2_CONFIG_PASS_RS1(dst) PFU2_CONFIG_RS1(0, 0, dst, 0, 0)

/* PFU_LOAD: rs1 image address (multiple of 64), rs2 bank and NREC = n_h + n_psi (spec 12.1). */
#define PFU2_LOAD_RS2(bank, nrec) (((uint64_t)(bank) & 1u) | (((uint64_t)(nrec) & 0xffffu) << 16))

/* PFU_SCALE_LOAD: rs1 address (multiple of 64), rs2 ROW0 and NROW >= 1; each row is 64 bytes, lane l at byte 8 l
 * (spec 14.8). */
#define PFU2_SCALE_LOAD_RS2(row0, nrow) (((uint64_t)(row0) & 0xffffu) | (((uint64_t)(nrow) & 0xffffu) << 16))
/* Rows of the scale table: PFU2_SCALE_ROWS of the generated Gemmini header (one definition, from the configuration). */
/* Entry of the scale table: scale word [31:0] (M [23:0], s [29:24]), GAM [49:32], BET [63:50]. */
#define PFU2_SCALE_ENTRY(m, s, gam, bet) \
  (((uint64_t)(m) & 0xffffffu) | (((uint64_t)(s) & 63u) << 24) | (((uint64_t)(gam) & 0x3ffffu) << 32) | \
   (((uint64_t)(bet) & 0x3fffu) << 50))

/* PFU_SETB: rs1 B_ADDR, rs2 B_STRIDE [15:0] and S_ADDR [63:32] (spec 13.3). */
#define PFU2_SETB_RS2(b_stride, s_addr) (((uint64_t)(b_stride) & 0xffffu) | ((uint64_t)(uint32_t)(s_addr) << 32))

/* Per-channel requant fields of a store (rs2[63:52]) and of the accumulator operands of a compute or preload, in the
 * rs that holds the operand address: A in rs1[63:52] and B in rs2[63:52] of the compute, D in rs1[63:52] of the
 * preload (spec 14.3 as amended in N1, G2 item 1): pc [63], chBlk [62:56], reserved [55:53], ch_ovf [52] (spec 14.8). */
#define PFU2_CH_FIELD(pc, chblk) ((((uint64_t)(pc) & 1u) << 63) | (((uint64_t)(chblk) & 0x7fu) << 56))

#define pfu2_load(image_addr, bank, nrec) \
  ROCC_INSTRUCTION_RS1_RS2(XCUSTOM_ACC, (uint64_t)(uintptr_t)(image_addr), PFU2_LOAD_RS2(bank, nrec), \
                           PFU2_LOAD_FUNCT7)
#define pfu2_config(rs1, rs2) ROCC_INSTRUCTION_RS1_RS2(XCUSTOM_ACC, (uint64_t)(rs1), (uint64_t)(rs2), PFU2_CONFIG_FUNCT7)
#define pfu2_scale_load(addr, row0, nrow) \
  ROCC_INSTRUCTION_RS1_RS2(XCUSTOM_ACC, (uint64_t)(uintptr_t)(addr), PFU2_SCALE_LOAD_RS2(row0, nrow), \
                           PFU2_SCALE_LOAD_FUNCT7)
#define pfu2_setb(b_addr, b_stride, s_addr) \
  ROCC_INSTRUCTION_RS1_RS2(XCUSTOM_ACC, (uint64_t)(uint32_t)(b_addr), PFU2_SETB_RS2(b_stride, s_addr), \
                           PFU2_SETB_FUNCT7)
/* Store of accumulator rows with the per-channel fields (gemmini_extended_mvout plus rs2[63:52]). */
#define pfu2_mvout_ch(dram_addr, spad_addr, cols, rows, pc, chblk) \
  ROCC_INSTRUCTION_RS1_RS2(XCUSTOM_ACC, dram_addr, \
    ((uint64_t)(rows) << (ADDR_LEN + 16)) | ((uint64_t)(cols) << ADDR_LEN) | (uint64_t)(spad_addr) | \
    PFU2_CH_FIELD(pc, chblk), k_MVOUT)

/* PFU V2 events of CounterFile (spec 13.7). */
#define PFU2_EVENT_BEATS_IN 45u
#define PFU2_EVENT_BUSY_CYCLES 46u
#define PFU2_EVENT_OUT_STALL_CYCLES 47u

#endif
