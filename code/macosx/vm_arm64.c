/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

// ARM64 (Apple Silicon) implementation of the Quake III virtual machine

#include "../qcommon/vm_local.h"

#ifdef __aarch64__

#include <sys/mman.h>
#include <unistd.h>

static int compiledOfs; // current size of compiled code
static byte *code;
static int pc;

#define FTOL_PTR

#define VM_X86_MMAP
#define VM_X86_MAX_CODE (1024*1024*16) // 16MB for compiled code

/*
==============
VM_Compile_ARM64

Compile the VM bytecode to ARM64 machine code
==============
*/
void VM_Compile_ARM64(vm_t *vm, vmHeader_t *header) {
    int op;
    int maxLength;
    int v;
    int i;

    // Allocate memory for compiled code
    maxLength = header->instructionCount * 32; // Conservative estimate
    
#ifdef VM_X86_MMAP
    // Memory map the code buffer
    code = mmap(NULL, maxLength + VM_X86_MAX_CODE, PROT_WRITE, MAP_SHARED|MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED) {
        Com_Error(ERR_FATAL, "VM_CompileX86: mmap failed");
    }
    vm->codeBase = code;
#else
    code = Z_Malloc(maxLength + VM_X86_MAX_CODE);
    vm->codeBase = code;
#endif

    // Clear stats
    vm->currentlyCompiledPC = 0;
    
    // Compile the header
    compiledOfs = 0;
    
    // Emit prologue
    EmitPrologue_ARM64();
    
    // Compile each instruction
    for (i = 0; i < header->instructionCount; i++) {
        op = vm->instructionPointers[i];
        
        switch (op & ~3) {
            case OP_UNDEF:
                EmitUndefined_ARM64();
                break;
            case OP_IGNORE:
                break;
            case OP_BREAK:
                EmitBreakpoint_ARM64();
                break;
            case OP_ENTER:
                EmitEnter_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_LEAVE:
                EmitLeave_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_CALL:
                EmitCall_ARM64();
                break;
            case OP_PUSH:
                EmitPush_ARM64();
                break;
            case OP_POP:
                EmitPop_ARM64();
                break;
            case OP_CONST:
                EmitConst_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_LOCAL:
                EmitLocal_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_JUMP:
                EmitJump_ARM64();
                break;
            case OP_EQ:
            case OP_NE:
            case OP_LTI:
            case OP_LEI:
            case OP_GTI:
            case OP_GEI:
            case OP_LTU:
            case OP_LEU:
            case OP_GTU:
            case OP_GEU:
                EmitCondJump_ARM64(op);
                break;
            case OP_LOAD1:
                EmitLoad_ARM64(1);
                break;
            case OP_LOAD2:
                EmitLoad_ARM64(2);
                break;
            case OP_LOAD4:
                EmitLoad_ARM64(4);
                break;
            case OP_STORE1:
                EmitStore_ARM64(1);
                break;
            case OP_STORE2:
                EmitStore_ARM64(2);
                break;
            case OP_STORE4:
                EmitStore_ARM64(4);
                break;
            case OP_ARG:
                EmitArg_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_BLOCK_COPY:
                EmitBlockCopy_ARM64(vm->instructionPointers[i+1]);
                i++;
                break;
            case OP_SEX8:
                EmitSEX8_ARM64();
                break;
            case OP_SEX16:
                EmitSEX16_ARM64();
                break;
            case OP_NEGI:
                EmitNEGI_ARM64();
                break;
            case OP_ADD:
                EmitADD_ARM64();
                break;
            case OP_SUB:
                EmitSUB_ARM64();
                break;
            case OP_DIVI:
                EmitDIVI_ARM64();
                break;
            case OP_DIVU:
                EmitDIVU_ARM64();
                break;
            case OP_MODI:
                EmitMODI_ARM64();
                break;
            case OP_MODU:
                EmitMODU_ARM64();
                break;
            case OP_MULI:
                EmitMULI_ARM64();
                break;
            case OP_MULU:
                EmitMULU_ARM64();
                break;
            case OP_BAND:
                EmitBAND_ARM64();
                break;
            case OP_BOR:
                EmitBOR_ARM64();
                break;
            case OP_BXOR:
                EmitBXOR_ARM64();
                break;
            case OP_BCOM:
                EmitBCOM_ARM64();
                break;
            case OP_LSH:
                EmitLSH_ARM64();
                break;
            case OP_RSHI:
                EmitRSHI_ARM64();
                break;
            case OP_RSHU:
                EmitRSHU_ARM64();
                break;
            case OP_NEGF:
                EmitNEGF_ARM64();
                break;
            case OP_ADDF:
                EmitADDF_ARM64();
                break;
            case OP_SUBF:
                EmitSUBF_ARM64();
                break;
            case OP_DIVF:
                EmitDIVF_ARM64();
                break;
            case OP_MULF:
                EmitMULF_ARM64();
                break;
            case OP_CVIF:
                EmitCVIF_ARM64();
                break;
            case OP_CVFI:
                EmitCVFI_ARM64();
                break;
            default:
                Com_Error(ERR_DROP, "VM_CompileX86: bad opcode %i", op);
        }
    }
    
    // Emit epilogue
    EmitEpilogue_ARM64();
    
    // Make code executable
#ifdef VM_X86_MMAP
    if (mprotect(code, compiledOfs, PROT_READ|PROT_EXEC)) {
        Com_Error(ERR_FATAL, "VM_CompileX86: mprotect failed");
    }
#endif

    vm->codeLength = compiledOfs;

    Com_Printf("VM file %s compiled to %i bytes of code\n", vm->name, compiledOfs);
}

/*
==============
VM_CallCompiled_ARM64

Call the compiled ARM64 code
==============
*/
int VM_CallCompiled_ARM64(vm_t *vm, int *args) {
    int stack[1024];
    int programCounter;
    int programStack;
    int stackOnEntry;
    byte *image;
    void *entryPoint;
    void *opStack;
    int (*systemCall)(int *parms);

    currentVM = vm;

    systemCall = (int (*)(int*))vm->systemCall;
    
    programStack = vm->programStack;
    programCounter = 0;

    programStack -= 48;

    // Set up the stack frame
    stackOnEntry = programStack;

    // Call the compiled code
    entryPoint = vm->codeBase;
    
    // ARM64 calling convention
    __asm__ volatile (
        "mov x0, %0\n\t"      // vm
        "mov x1, %1\n\t"      // args
        "mov x2, %2\n\t"      // programStack
        "mov x3, %3\n\t"      // systemCall
        "blr %4\n\t"          // call entryPoint
        : 
        : "r" (vm), "r" (args), "r" (programStack), "r" (systemCall), "r" (entryPoint)
        : "x0", "x1", "x2", "x3", "lr"
    );

    return stack[1];
}

// ARM64 instruction emitters
void EmitPrologue_ARM64(void) {
    // Function prologue for ARM64
    // stp x29, x30, [sp, #-16]!
    code[compiledOfs++] = 0xa9;
    code[compiledOfs++] = 0xbf;
    code[compiledOfs++] = 0x7f;
    code[compiledOfs++] = 0xfd;
}

void EmitEpilogue_ARM64(void) {
    // Function epilogue for ARM64
    // ldp x29, x30, [sp], #16
    code[compiledOfs++] = 0xa8;
    code[compiledOfs++] = 0xc1;
    code[compiledOfs++] = 0x7f;
    code[compiledOfs++] = 0xfd;
    // ret
    code[compiledOfs++] = 0xc0;
    code[compiledOfs++] = 0x03;
    code[compiledOfs++] = 0x5f;
    code[compiledOfs++] = 0xd6;
}

void EmitUndefined_ARM64(void) {
    // Emit undefined instruction for debugging
    code[compiledOfs++] = 0x00;
    code[compiledOfs++] = 0x00;
    code[compiledOfs++] = 0x00;
    code[compiledOfs++] = 0x00;
}

void EmitBreakpoint_ARM64(void) {
    // brk #0
    code[compiledOfs++] = 0x00;
    code[compiledOfs++] = 0x00;
    code[compiledOfs++] = 0x20;
    code[compiledOfs++] = 0xd4;
}

// Stub implementations for other emit functions
void EmitEnter_ARM64(int v) { /* TODO: implement */ }
void EmitLeave_ARM64(int v) { /* TODO: implement */ }
void EmitCall_ARM64(void) { /* TODO: implement */ }
void EmitPush_ARM64(void) { /* TODO: implement */ }
void EmitPop_ARM64(void) { /* TODO: implement */ }
void EmitConst_ARM64(int v) { /* TODO: implement */ }
void EmitLocal_ARM64(int v) { /* TODO: implement */ }
void EmitJump_ARM64(void) { /* TODO: implement */ }
void EmitCondJump_ARM64(int op) { /* TODO: implement */ }
void EmitLoad_ARM64(int size) { /* TODO: implement */ }
void EmitStore_ARM64(int size) { /* TODO: implement */ }
void EmitArg_ARM64(int v) { /* TODO: implement */ }
void EmitBlockCopy_ARM64(int size) { /* TODO: implement */ }
void EmitSEX8_ARM64(void) { /* TODO: implement */ }
void EmitSEX16_ARM64(void) { /* TODO: implement */ }
void EmitNEGI_ARM64(void) { /* TODO: implement */ }
void EmitADD_ARM64(void) { /* TODO: implement */ }
void EmitSUB_ARM64(void) { /* TODO: implement */ }
void EmitDIVI_ARM64(void) { /* TODO: implement */ }
void EmitDIVU_ARM64(void) { /* TODO: implement */ }
void EmitMODI_ARM64(void) { /* TODO: implement */ }
void EmitMODU_ARM64(void) { /* TODO: implement */ }
void EmitMULI_ARM64(void) { /* TODO: implement */ }
void EmitMULU_ARM64(void) { /* TODO: implement */ }
void EmitBAND_ARM64(void) { /* TODO: implement */ }
void EmitBOR_ARM64(void) { /* TODO: implement */ }
void EmitBXOR_ARM64(void) { /* TODO: implement */ }
void EmitBCOM_ARM64(void) { /* TODO: implement */ }
void EmitLSH_ARM64(void) { /* TODO: implement */ }
void EmitRSHI_ARM64(void) { /* TODO: implement */ }
void EmitRSHU_ARM64(void) { /* TODO: implement */ }
void EmitNEGF_ARM64(void) { /* TODO: implement */ }
void EmitADDF_ARM64(void) { /* TODO: implement */ }
void EmitSUBF_ARM64(void) { /* TODO: implement */ }
void EmitDIVF_ARM64(void) { /* TODO: implement */ }
void EmitMULF_ARM64(void) { /* TODO: implement */ }
void EmitCVIF_ARM64(void) { /* TODO: implement */ }
void EmitCVFI_ARM64(void) { /* TODO: implement */ }

// Main interface functions
void VM_Compile(vm_t *vm, vmHeader_t *header) {
    VM_Compile_ARM64(vm, header);
}

int VM_CallCompiled(vm_t *vm, int *args) {
    return VM_CallCompiled_ARM64(vm, args);
}

#else

// Fallback implementations for non-ARM64 architectures
void VM_Compile(vm_t *vm, vmHeader_t *header) {
    // Use interpreter mode
}

int VM_CallCompiled(vm_t *vm, int *args) {
    return 0;
}

#endif // __aarch64__