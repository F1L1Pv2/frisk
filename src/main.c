#include <stdio.h>
#include <stdint.h>
#include <string.h>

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

inline static uint32_t U_imm(uint32_t instruction){ return (instruction >> 12) & 0b11111111111111111111;}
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
        if(funct3 == 0x5 && (imm >> 5) == 0x20) return "srai";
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

    if(opcode == 0b0110111) return "lui";
    if(opcode == 0b0010111) {
        uint32_t funct3 = I_funct3(instruction);
        if(funct3 == 0x0) return "auipc";
        return NULL;
    }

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

typedef enum{
    MEMCHUNK_MEM,
    MEMCHUNK_VIRT,
} MemchunkType;

typedef struct{
    void* mem;
}MemchunkMem;

typedef struct Memchunk Memchunk;

typedef struct{
    void(*store_byte)(Memchunk* header, uint32_t addr, uint8_t val);
    void(*store_half)(Memchunk* header, uint32_t addr, uint16_t val);
    void(*store_word)(Memchunk* header, uint32_t addr, uint32_t val);
    uint8_t(*read_byte)(Memchunk* header, uint32_t addr);
    uint16_t(*read_half)(Memchunk* header, uint32_t addr);
    uint32_t(*read_word)(Memchunk* header, uint32_t addr);
}MemchunkVirt;

struct Memchunk{
    uint32_t lower_bound;
    uint32_t upper_bound;
    MemchunkType type;
    union{
        MemchunkMem mem;
        MemchunkVirt virt;
    } as;
};

typedef struct{
    Memchunk* items;
    size_t count;
    size_t capacity;
} Memchunks;

typedef struct {
    uint32_t regs[32];
    uint32_t pc;
    Memchunks memory_layout;
} Maschine;

bool maschine_read_word(Maschine* maschine, uint32_t addr, uint32_t* out){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *out = *(uint32_t*)(chunk->as.mem.mem + addr - chunk->lower_bound);
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.read_word) return false;
            *out = chunk->as.virt.read_word(chunk, addr);
        }
        return true;
    }
    return false;
}

bool maschine_read_half(Maschine* maschine, uint32_t addr, uint16_t* out){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *out = *(uint16_t*)(chunk->as.mem.mem + addr - chunk->lower_bound);
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.read_half) return false;
            *out = chunk->as.virt.read_half(chunk, addr);
        }
        return true;
    }
    return false;
}

bool maschine_read_byte(Maschine* maschine, uint32_t addr, uint8_t* out){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *out = *(uint8_t*)(chunk->as.mem.mem + addr - chunk->lower_bound);
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.read_byte) return false;
            *out = chunk->as.virt.read_byte(chunk, addr);
        }
        return true;
    }
    return false;
}

bool maschine_store_word(Maschine* maschine, uint32_t addr, uint32_t in){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *(uint32_t*)(chunk->as.mem.mem + addr - chunk->lower_bound) = in;
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.store_word) return false;
            chunk->as.virt.store_word(chunk, addr, in);
        }
        return true;
    }
    return false;
}

bool maschine_store_half(Maschine* maschine, uint32_t addr, uint16_t in){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *(uint16_t*)(chunk->as.mem.mem + addr - chunk->lower_bound) = in;
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.store_half) return false;
            chunk->as.virt.store_half(chunk, addr, in);
        }
        return true;
    }
    return false;
}

bool maschine_store_byte(Maschine* maschine, uint32_t addr, uint8_t in){
    for(size_t i = 0; i < maschine->memory_layout.count; i++){
        Memchunk* chunk = &maschine->memory_layout.items[i];
        if(addr < chunk->lower_bound || addr > chunk->upper_bound) continue;
        if(chunk->type == MEMCHUNK_MEM){
            if(!chunk->as.mem.mem) return false;
            *(uint8_t*)(chunk->as.mem.mem + addr - chunk->lower_bound) = in;
        }else if(chunk->type == MEMCHUNK_VIRT){
            if(!chunk->as.virt.store_byte) return false;
            chunk->as.virt.store_byte(chunk, addr, in);
        }
        return true;
    }
    return false;
}

int maschine_step(Maschine* maschine){
    uint32_t instruction = 0;
    if(!maschine_read_word(maschine, maschine->pc, &instruction)) return -1;
    /*
    const char* name = instruction_name(instruction);
    printf("===========================\n");
    printf("%4lx: %08x %s\n", maschine->pc,instruction,name);
    printf("===========================\n");
    */
    uint32_t opcode = Opcode(instruction);
    maschine->regs[0] = 0;

    if(opcode == 0b0110011) {
        uint32_t funct3 = R_funct3(instruction);
        uint32_t funct7 = R_funct7(instruction);
        uint32_t rs1 = R_rs1(instruction);
        uint32_t rs2 = R_rs2(instruction);
        uint32_t rd = R_rd(instruction);

        if(funct3 == 0x0 && funct7 == 0x00){ //return "add";
            maschine->regs[rd] = maschine->regs[rs1] + maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x0 && funct7 == 0x20){ //return "sub";
            maschine->regs[rd] = maschine->regs[rs1] - maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x4 && funct7 == 0x00){ //return "xor";
            maschine->regs[rd] = maschine->regs[rs1] ^ maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x6 && funct7 == 0x00){ //return "or";
            maschine->regs[rd] = maschine->regs[rs1] | maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x7 && funct7 == 0x00){ //return "and";
            maschine->regs[rd] = maschine->regs[rs1] & maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x1 && funct7 == 0x00){ //return "sll";
            maschine->regs[rd] = maschine->regs[rs1] << maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x5 && funct7 == 0x00){ //return "srl";
            maschine->regs[rd] = maschine->regs[rs1] >> maschine->regs[rs2];
            return 0;
        }
        if(funct3 == 0x5 && funct7 == 0x20){ //return "sra";
            int32_t val = (int32_t)maschine->regs[rs1];
            uint32_t shamt = maschine->regs[rs2] & 0x1F;
            maschine->regs[rd] = (uint32_t)(val >> shamt);
            return 0;
        }
        if(funct3 == 0x2 && funct7 == 0x00){ //return "slt";
            maschine->regs[rd] = (maschine->regs[rs1] < maschine->regs[rs2]) ? 1 : 0;
            return 0;
        }
        if(funct3 == 0x3 && funct7 == 0x00){ //return "sltu";
            maschine->regs[rd] = ((int32_t)maschine->regs[rs1] < (int32_t)maschine->regs[rs2]) ? 1 : 0;
            return 0;
        }
        return -1;
    }

    if(opcode == 0b0010011){
        uint32_t funct3 = I_funct3(instruction);
        uint32_t rs1 = I_rs1(instruction);
        uint32_t rd = I_rd(instruction);
        int32_t imm = I_imm(instruction);

        if(funct3 == 0x0){ //return "addi";
           maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] + imm);
            return 0;
        }
        if(funct3 == 0x4){ //return "xori";
           maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] ^ imm);
            return 0;
        }
        if(funct3 == 0x6){ //return "ori";
           maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] | imm);
            return 0;
        }
        if(funct3 == 0x7){ //return "andi";
           maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] ^ imm);
            return 0;
        }
        if(funct3 == 0x1 && (imm >> 5) == 0x00){ //return "slli";
            uint32_t shamt = imm & 0x1F; // lower 5 bits
            maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] << shamt);
            return 0;
        }
        if(funct3 == 0x5 && (imm >> 5) == 0x00){ //return "srli";
            uint32_t shamt = imm & 0x1F; // lower 5 bits
            maschine->regs[rd] = (uint32_t)((int32_t)maschine->regs[rs1] >> shamt);
            return 0;
        }
        if(funct3 == 0x5 && (imm >> 5) == 0x20){ //return "srai";
            int32_t val = (int32_t)maschine->regs[rs1];
            uint32_t shamt = imm & 0x1F; // lower 5 bits
            maschine->regs[rd] = (uint32_t)(val >> shamt);
            return 0;
        }
        if(funct3 == 0x2){ //return "slti";
            maschine->regs[rd] = (maschine->regs[rs1] < (uint32_t)imm) ? 1 : 0;
            return 0;
        }
        if(funct3 == 0x3){ //return "sltiu";
            maschine->regs[rd] = ((int32_t)maschine->regs[rs1] < imm) ? 1 : 0;
            return 0;
        }
        return -1;
    } 

    if(opcode == 0b0000011){
        uint32_t funct3 = I_funct3(instruction);
        uint32_t rd = I_rd(instruction);
        uint32_t rs1 = I_rs1(instruction);
        int32_t imm = I_imm(instruction);

        if(funct3 == 0x0){ //return "lb";
            if(!maschine_read_byte(
                        maschine,
                        (uint32_t)((int32_t)maschine->regs[rs1]+imm),
                        (uint8_t*)&maschine->regs[rd]
            )) return -1;
            return 0;
        }
        if(funct3 == 0x1){ //return "lh";
            if(!maschine_read_half(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), (uint16_t*)&maschine->regs[rd])) return -1;
            return 0;
        }
        if(funct3 == 0x2){ //return "lw";
            if(!maschine_read_word(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), &maschine->regs[rd])) return -1;
            return 0;
        }
        if(funct3 == 0x4){ //return "lbu";
            if(!maschine_read_byte(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), (uint8_t*)&maschine->regs[rd])) return -1;
            return 0;
        }
        if(funct3 == 0x5){ //return "lhu";
            if(!maschine_read_half(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), (uint16_t*)&maschine->regs[rd])) return -1;
            return 0;
        }
        return -1;
    }

    if(opcode == 0b0100011){
        uint32_t funct3 = S_funct3(instruction);
        uint32_t rs1 = S_rs1(instruction);
        uint32_t rs2 = S_rs2(instruction);
        int32_t imm = S_imm(instruction);

        if(funct3 == 0x0){ //return "sb";
            if(!maschine_store_byte(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), (uint8_t)maschine->regs[rs2])) return -1;
            return 0;
        }
        if(funct3 == 0x1){ //return "sh";
            if(!maschine_store_half(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), (uint16_t)maschine->regs[rs2])) return -1;
            return 0;
        }
        if(funct3 == 0x2){ //return "sw";
            if(!maschine_store_word(maschine, (uint32_t)((int32_t)maschine->regs[rs1]+imm), maschine->regs[rs2])) return -1;
            return 0;
        }
        return -1;
    }

    if(opcode == 0b1100011){
        uint32_t funct3 = B_funct3(instruction);
        uint32_t rs1 = B_rs1(instruction);
        uint32_t rs2 = B_rs2(instruction);
        int32_t imm = B_imm(instruction);

        if(funct3 == 0x0){ //return "beq";
            if(maschine->regs[rs1] == maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        if(funct3 == 0x1){ //return "bne";
            if(maschine->regs[rs1] != maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        if(funct3 == 0x4){ //return "blt";
            if(maschine->regs[rs1] < maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        if(funct3 == 0x5){ //return "bge";
            if(maschine->regs[rs1] >= maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        if(funct3 == 0x6){ //return "bltu";
            if((int32_t)maschine->regs[rs1] < (int32_t)maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        if(funct3 == 0x7){ //return "bgeu";
            if((int32_t)maschine->regs[rs1] >= (int32_t)maschine->regs[rs2]) maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
            return 0;
        }
        return -1;
    }

    if(opcode == 0b1101111){ //return "jal";
        uint32_t rd = J_rd(instruction);
        int32_t imm = J_imm(instruction);
        maschine->regs[rd] = maschine->pc + 4;
        maschine->pc = (uint32_t)((int32_t)maschine->pc + imm);
        return 0;
    }
    if(opcode == 0b1100111){ //return "jalr";
        uint32_t rd = I_rd(instruction);
        int32_t imm = I_imm(instruction);
        uint32_t rs1 = I_rs1(instruction);
        uint32_t funct3 = I_funct3(instruction);
        if(funct3 != 0x0) return -1;

        maschine->regs[rd] = maschine->pc + 4;
        maschine->pc = (uint32_t)((int32_t)maschine->pc + (int32_t)maschine->regs[rs1] + imm);
        return 0;
    }

    if(opcode == 0b0110111){ //return "lui";
        uint32_t imm = U_imm(instruction);
        uint32_t rd = U_rd(instruction);
        maschine->regs[rd] = imm << 12;
        return 0;
    }
    if(opcode == 0b0010111){ //return "auipc";
        uint32_t imm = U_imm(instruction);
        uint32_t rd = U_rd(instruction);
        maschine->regs[rd] = maschine->pc + (imm << 12);
        return 0;
    }

    if(opcode == 0b1110011){
        uint32_t funct3 = I_funct3(instruction);
        int32_t imm = I_imm(instruction);

        if(funct3 == 0x0 && imm == 0x0) {
            printf("Ecall cool!\n");
            return 0;
        }
        if(funct3 == 0x0 && imm == 0x1) {
            printf("Ebreak cool!\n");
            return 0;
        };
        return -1;
    }

    return -1;
}

void dump_maschine(Maschine* maschine){
    printf("----------------------------\n");
    printf("PC: %X\n", maschine->pc);
    for(size_t i = 0; i < 32; i++){
        printf("x%zu: %04x\n", i, maschine->regs[i]);
    }
}

#define SERIAL_OUT 0x16969
#define EXIT       0x17000

void io_store(Memchunk* chunk, uint32_t addr, uint32_t val) {
    if(addr != SERIAL_OUT && addr != EXIT) return;

    if(addr == SERIAL_OUT){
        putc((char)val, stdout);
        return;
    }

    if(addr == EXIT){
        exit(val);
    }
}

void io_store_byte(Memchunk* chunk, uint32_t addr, uint8_t val){
    io_store(chunk, addr, val);
}

void io_store_half(Memchunk* chunk, uint32_t addr, uint16_t val){
    io_store(chunk, addr, val);
}

void io_store_word(Memchunk* chunk, uint32_t addr, uint32_t val){
    io_store(chunk, addr, val);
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
    //dump_program((uint8_t*)sb.items,sb.count);

    Maschine maschine = {0};
    
    //setting up memory layout
    Memchunk ram = {0};
    ram.lower_bound = 0x0;
    ram.upper_bound = 0xFFFF;
    ram.type = MEMCHUNK_MEM;
    ram.as.mem.mem = calloc(ram.upper_bound - ram.lower_bound, sizeof(uint8_t));

    //copying program to ram
    memcpy(ram.as.mem.mem, sb.items, sb.count);
    da_append(&maschine.memory_layout, ram);

    Memchunk io = {0};
    io.lower_bound = 0x10000;
    io.upper_bound = 0x1FFFF;
    io.type = MEMCHUNK_VIRT;
    io.as.virt.store_byte = io_store_byte;
    io.as.virt.store_half = io_store_half;
    io.as.virt.store_word = io_store_word;
    da_append(&maschine.memory_layout, io);

    while(true){
        if(maschine_step(&maschine) < 0) {
            fprintf(stderr, "ERROR!\n");
            return 1;
        }
        //dump_maschine(&maschine);
        maschine.pc += 4;
    }

    return 0;
}
