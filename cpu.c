#include "cpu_common.h"

/* 每个阶段通过 CPU 结构体中的暂存值传递数据。请补全以下六个阶段。 */
void fetch(CPU *cpu){
    uint64_t byte0 = read_mem(cpu, cpu->pc, 1);
    if (cpu->stat != AOK) return;
    cpu->icode = (int)(byte0 >> 4);
    cpu->ifun = (int)(byte0 & 15);
    cpu->rA = RNONE;
    cpu->rB = RNONE;
    cpu->valC = 0;
    int len = 1;
switch (cpu->icode) {
    case I_HALT:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        cpu->valP = cpu->pc + 1;
        cpu->stat = HLT;
        return;
    case I_NOP:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        cpu->valP = cpu->pc + 1;
        return;
    case I_RET:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        cpu->valP = cpu->pc + 1;
        return;

    case I_RRMOVQ:
        if (cpu->ifun > 6) { cpu->stat = INS; return; }
        len = 2;
        break;

    case I_IRMOVQ:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 10;
        break;

    case I_RMMOVQ:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 10;
        break;

    case I_MRMOVQ:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 10;
        break;

    case I_ALU:
        if (cpu->ifun > 3) { cpu->stat = INS; return; }
        len = 2;
        break;

    case I_JMP:
        if (cpu->ifun > 6) { cpu->stat = INS; return; }
        len = 9;
        break;

    case I_CALL:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 9;
        break;

    case I_PUSHQ:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 2;
        break;

    case I_POPQ:
        if (cpu->ifun != 0) { cpu->stat = INS; return; }
        len = 2;
        break;

    default:

    cpu->stat = INS;
    return;
    }


  if (cpu->icode == I_RRMOVQ || cpu->icode == I_IRMOVQ ||cpu->icode == I_RMMOVQ || cpu->icode == I_MRMOVQ ||
        cpu->icode == I_ALU || cpu->icode == I_PUSHQ  ||cpu->icode == I_POPQ) {
        uint64_t byte1 = read_mem(cpu, cpu->pc + 1, 1);
        if (cpu->stat != AOK) return;
        cpu->rA = (int)(byte1 >> 4);
        cpu->rB = (int)(byte1 & 15);
    switch (cpu->icode) {
        case I_RRMOVQ:
        case I_RMMOVQ:
        case I_MRMOVQ:
        case I_ALU:
            if (cpu->rA == RNONE || cpu->rB == RNONE) {    //源和目的都得是真寄存器
                cpu->stat = INS;
                return;
            }
            break;

        case I_IRMOVQ:
            if (cpu->rB == RNONE) {                        //立即数没有源寄存器，rA 一般是 RNONE
                cpu->stat = INS;
                return;
            }
            break;

        case I_PUSHQ:
        case I_POPQ:
            if (cpu->rA == RNONE) {                       //只操作一个寄存器
                cpu->stat = INS;
                return;
            }
            break;
        default:
            break;
        }
    }


    if (cpu->icode == I_IRMOVQ || cpu->icode == I_RMMOVQ ||cpu->icode == I_MRMOVQ) {
        cpu->valC = read_mem(cpu, cpu->pc + 2, 8);
        if (cpu->stat != AOK) return;
    } else if (cpu->icode == I_JMP || cpu->icode == I_CALL) {
        cpu->valC = read_mem(cpu, cpu->pc + 1, 8);
        if (cpu->stat != AOK) return;
    }
    cpu->valP = cpu->pc + len;
    cpu->stat = AOK;
}





void decode(CPU *cpu)
{
    /* TODO: 根据指令选择源寄存器，将读取的值写入 valA 和 valB。
       栈操作隐式使用 RSP，RNONE 对应的值为 0。 */
    if (cpu->stat != AOK) return;
    cpu->valA = (cpu->rA == RNONE) ? 0:cpu->reg[cpu->rA];
    cpu->valB = (cpu->rB == RNONE) ? 0:cpu->reg[cpu->rB];

switch (cpu->icode) {
    case I_PUSHQ:
    case I_POPQ:
    case I_CALL:
    case I_RET:
        cpu->valB = cpu->reg[RSP];
        break;
    default:
        break;
    }
}

void execute(CPU *cpu)
{
    /* TODO: 选择 ALU 操作数并计算 valE。OPq 更新 ZF、SF、OF。
       条件传送和跳转使用 check_cond 计算 cnd。使用无符号运算实现 64 位回绕。 */
    cpu->valE = 0;
    cpu->cnd = 0;
    if (cpu->stat != AOK) return;

switch (cpu->icode) {
    case I_HALT:
    case I_NOP:
        break;

    case I_RET:
        cpu->valE = cpu->valB + 8;
        break;

    case I_RRMOVQ:
        cpu->valE = cpu->valA;
        cpu->cnd = (cpu->ifun == 0) ? 1:check_cond(cpu, cpu->ifun);
        break;

    case I_IRMOVQ:
        cpu->valE = cpu->valC;
        break;

    case I_RMMOVQ:
    case I_MRMOVQ:
        cpu->valE = cpu->valB + cpu->valC;
        break;

    case I_ALU: {
        uint64_t a = cpu->valA;
        uint64_t b = cpu->valB;
        uint64_t res = 0;
        int of = 0;

        switch (cpu->ifun) {
        case 0: /* addq */
            res = b + a;
            of = (int)((~(a ^ b) & (a ^ res)) >> 63) & 1;
            break;
        case 1: /* subq */
            res = b - a;
            of = (int)(((b ^ a) & (b ^ res)) >> 63) & 1;
            break;
        case 2: /* andq */
            res = b & a;
            of = 0;
            break;
        case 3: /* xorq */
            res = b ^ a;
            of = 0;
            break;

        default:
            cpu->stat = INS;
            return;
        }

        cpu->valE = res;
        cpu->zf = (res == 0);
        cpu->sf = (int)((res >> 63) & 1);
        cpu->of = of;
        break;
    }

    case I_JMP:
        cpu->valE = cpu->valC;
        cpu->cnd = (cpu->ifun == 0) ? 1 : check_cond(cpu, cpu->ifun);
        break;

    case I_CALL:
    case I_PUSHQ:
        cpu->valE = cpu->valB - 8;
        break;

    case I_POPQ:
        cpu->valE = cpu->valB + 8;
        break;

    default:
        cpu->stat = INS;
        return;
    }
}

void memory_stage(CPU *cpu)
{
    /* TODO: 根据指令访问内存。pushq 写入 valA，call 写入 valP。
       读取操作将结果写入 valM，使用 read_mem 和 write_mem 检查地址。 */
    cpu->valM = 0;
     if (cpu->stat != AOK) return;
switch (cpu->icode) {
    case I_RMMOVQ:
        write_mem(cpu, cpu->valE, 8, cpu->valA);
        break;

    case I_MRMOVQ:
        cpu->valM = read_mem(cpu, cpu->valE, 8);
        break;

    case I_PUSHQ:
        write_mem(cpu, cpu->valE, 8, cpu->valA);
        break;

    case I_CALL:
        write_mem(cpu, cpu->valE, 8, cpu->valP);
        break;

    case I_POPQ:
        cpu->valM = read_mem(cpu, cpu->valB, 8);
        break;

    case I_RET:
        cpu->valM = read_mem(cpu, cpu->valB, 8);
        break;

    default:
        break;
    }
}

void write_back(CPU *cpu)
{
    /* TODO: 选择 dstE、dstM 并写入寄存器。
       若两者均为 RSP，valM 应覆盖 valE。 */
    if (cpu->stat != AOK && cpu->stat != ADR) return;
    int dstE = RNONE;
    int dstM = RNONE;

switch (cpu->icode) {
    case I_RRMOVQ:
        if (cpu->cnd) dstE = cpu->rB;
        break;

    case I_IRMOVQ:
        dstE = cpu->rB;
        break;

    case I_ALU:
        dstE = cpu->rB;
        break;

    case I_MRMOVQ:
        dstM = cpu->rA;
        break;

    case I_PUSHQ:
        dstE = RSP;
        break;

    case I_POPQ:
        dstE = RSP;
        dstM = cpu->rA;
        break;

    case I_CALL:
        dstE = RSP;
        break;

    case I_RET:
        dstE = RSP;
        break;

    default:
        break;
    }

    
    if (dstE != RNONE && dstM != RNONE &&          /* 若 dstE 与 dstM 均为 RSP，则 valM 覆盖 valE */
        dstE == RSP && dstM == RSP) {
        cpu->reg[RSP] = cpu->valM;
    } else {
        if (dstE != RNONE) cpu->reg[dstE] = cpu->valE;
        if (dstM != RNONE) cpu->reg[dstM] = cpu->valM;
    }
}

void update_pc(CPU *cpu)
{
    /* TODO: 按 call、条件跳转、ret 或顺序执行选择下一条指令的地址。 */
        if (cpu->stat != AOK) return;
switch (cpu->icode) {
    case I_CALL:
        cpu->pc = cpu->valC;
        break;

    case I_RET:
        cpu->pc = cpu->valM;
        break;

    case I_JMP:
        cpu->pc = cpu->cnd ? cpu->valC : cpu->valP;
        break;

    default:
        cpu->pc = cpu->valP;
        break;
    }
}
