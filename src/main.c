#include <stdio.h>
#include <stdint.h>

#define NOB_STRIP_PREFIX
#include "../nob.h"

inline static uint32_t Opcode(uint32_t instruction){ return instruction & 0b1111111; }

inline static uint32_t R_funct7(uint32_t instruction){ return (instruction >> 25) & 0b1111111;}
inline static uint32_t R_rs2(uint32_t instruction){ return (instruction >> 20) & 0b11111;}
inline static uint32_t R_rs1(uint32_t instruction){ return (instruction >> 15) & 0b11111;}
inline static uint32_t R_funct3(uint32_t instruction){ return (instruction >> 12) & 0b111;}
inline static uint32_t R_rd(uint32_t instruction){ return (instruction >> 7) & 0b11111;}

inline static int32_t I_imm(uint32_t instruction){ return (int32_t)(instruction >> 20);}
inline static uint32_t I_rs1(uint32_t instruction){ return (instruction >> 15) & 0b11111;}
inline static uint32_t I_funct3(uint32_t instruction){ return (instruction >> 12) & 0b111;}
inline static uint32_t I_rd(uint32_t instruction){ return (instruction >> 7) & 0b11111;}

inline static int32_t S_imm(uint32_t instruction){
    uint32_t imm = (((instruction >> 25) & 0b1111111) << 5) | ((instruction >> 7) & 0b11111);

    if(imm & (1 << 11)) imm |= 0xFFFFF000;
    return (int32_t)imm;
}
inline static uint32_t S_rs2(uint32_t instruction){ return (instruction >> 20) & 0b11111;}
inline static uint32_t S_rs1(uint32_t instruction){ return (instruction >> 15) & 0b11111;}
inline static uint32_t S_funct3(uint32_t instruction){ return (instruction >> 12) & 0b111;}

inline static int32_t B_imm(uint32_t instruction){ 
    uint32_t bit11 = ((instruction >> 7) & 0b1) << 11;
    uint32_t bits4to1 = ((instruction >> 8) & 0b1111) << 1;
    uint32_t bits10to5 = ((instruction >> 25) & 0b111111) << 5;
    uint32_t bit12 = ((instruction >> 31) & 0b1) << 12;

    uint32_t imm = bit12 | bit11 | bits10to5 | bits4to1;

    if (imm & (1 << 12)) imm |= 0xFFFFE000; 
    return (int32_t)imm;
}
inline static uint32_t B_rs2(uint32_t instruction){ return (instruction >> 20) & 0b11111;}
inline static uint32_t B_rs1(uint32_t instruction){ return (instruction >> 15) & 0b11111;}
inline static uint32_t B_funct3(uint32_t instruction){ return (instruction >> 12) & 0b111;}

inline static uint32_t U_imm(uint32_t instruction){ return ((instruction >> 12) & 0b11111111111111111111) << 12;}
inline static uint32_t U_rd(uint32_t instruction){ return (instruction >> 7) & 0b11111;}

inline static int32_t J_imm(uint32_t instruction){ 
    uint32_t bits19to12 = ((instruction >> 12) & 0b11111111) << 12;
    uint32_t bit11 = ((instruction >> (20)) & 0b1) << 11;
    uint32_t bits10to1 = ((instruction >> (21)) & 0b1111111111) << 1;
    uint32_t bit20 = ((instruction >> 31) & 0b1) << 20;

    int32_t imm = bit20 | bits19to12 | bit11 | bits10to1;
    if (imm & (1 << 20)) imm |= 0xFFF00000;
    return imm;
}
inline static uint32_t J_rd(uint32_t instruction){ return (instruction >> 7) & 0b11111;}

//returns null on fail
const char* instruction_name(uint32_t instruction){
    uint32_t opcode = Opcode(instruction);

    if(opcode == 0b0110011) {
        uint32_t funct3 = R_funct3(instruction);
        uint32_t funct7 = R_funct7(instruction);

        if(funct3 == 0x0 && funct7 == 0x00) return "add";
        if(funct3 == 0x0 && funct7 == 0x20) return "sub";
        if(funct3 == 0x4 && funct7 == 0x00) return "xor";
        if(funct3 == 0x6 && funct7 == 0x00) return "or";
        if(funct3 == 0x7 && funct7 == 0x00) return "and";
        if(funct3 == 0x1 && funct7 == 0x00) return "sll";
        if(funct3 == 0x5 && funct7 == 0x00) return "srl";
        if(funct3 == 0x5 && funct7 == 0x20) return "sra";
        if(funct3 == 0x2 && funct7 == 0x00) return "slt";
        if(funct3 == 0x3 && funct7 == 0x00) return "sltu";
        return NULL;
    }

    if(opcode == 0b0010011){
        uint32_t funct3 = I_funct3(instruction);
        int32_t imm = I_imm(instruction);

        if(funct3 == 0x0) return "addi";
        if(funct3 == 0x4) return "xori";
        if(funct3 == 0x6) return "ori";
        if(funct3 == 0x7) return "andi";
        if(funct3 == 0x1 && (imm >> 5) == 0x00) return "slli";
        if(funct3 == 0x5 && (imm >> 5) == 0x00) return "srli";
        if(funct3 == 0x5 && (imm >> 5) == 0x00) return "srai";
        if(funct3 == 0x2) return "slti";
        if(funct3 == 0x3) return "sltiu";

        return NULL;
    } 

    if(opcode == 0b0000011){
        uint32_t funct3 = I_funct3(instruction);

        if(funct3 == 0x0) return "lb";
        if(funct3 == 0x1) return "lh";
        if(funct3 == 0x2) return "lw";
        if(funct3 == 0x4) return "lbu";
        if(funct3 == 0x5) return "lhu";
        return NULL;
    }

    if(opcode == 0b0100011){
        uint32_t funct3 = S_funct3(instruction);

        if(funct3 == 0x0) return "sb";
        if(funct3 == 0x1) return "sh";
        if(funct3 == 0x2) return "sw";
        return NULL;
    }

    if(opcode == 0b1100011){
        uint32_t funct3 = B_funct3(instruction);

        if(funct3 == 0x0) return "beq";
        if(funct3 == 0x1) return "bne";
        if(funct3 == 0x4) return "blt";
        if(funct3 == 0x5) return "bge";
        if(funct3 == 0x6) return "bltu";
        if(funct3 == 0x7) return "bgeu";
        return NULL;
    }

    if(opcode == 0b1101111) return "jal";
    if(opcode == 0b1100111) return "jalr";

    if(opcode == 0b1110011){
        uint32_t funct3 = I_funct3(instruction);
        int32_t imm = I_imm(instruction);

        if(funct3 == 0x0 && imm == 0x0) return "ecall";
        if(funct3 == 0x0 && imm == 0x1) return "ebreak";
        return NULL;
    }

    return NULL;
}

void dump_program(uint8_t* program, size_t program_size){
    printf("Dumping!\n");
    for(size_t i = 0; i < program_size/sizeof(uint32_t); i++){
        uint32_t instruction = ((uint32_t*)program)[i];
        const char* name = instruction_name(instruction);
        if(!name){
            printf("Unknown op %08X(%X) (probabbly end of .data) Stopping dup", instruction, Opcode(instruction));
            return;
        }
        printf("%4lx: %08x %s\n", i*sizeof(uint32_t),instruction,name);
    }
}

int main(int argc, char** argv){
    const char* program_name = shift_args(&argc, &argv);

    (void)program_name;

    if(argc == 0) {
        fprintf(stderr, "Provide filename\n");
        return 1;
    }

    const char* filepath = shift_args(&argc,&argv);

    String_Builder sb = {0};
    
    if(!read_entire_file(filepath, &sb)) {
        fprintf(stderr, "Couldn't open %s\n", filepath);
        return 1;
    }

    printf("Read %zu bytes!\n", sb.count);
    dump_program((uint8_t*)sb.items,sb.count);

    uint32_t regs[32] = {0};
    uint32_t pc = 0;

    return 0;
}
