; G8RTOS_SchedulerASM.s
; Created: 2022-07-26
; Updated: 2022-07-26
; Contains assembly functions for scheduler.

	; Functions Defined
	.def G8RTOS_Start, PendSV_Handler

	; Dependencies
	.ref RunPt, G8RTOS_Scheduler

	.thumb		; Set to thumb mode
	.align 2	; Align by 2 bytes (thumb mode uses allignment by 2 or 4)
	.text		; Text section

; Need to have the address defined in file
; (label needs to be close enough to asm code to be reached with PC relative addressing)
RunningPtr: .field RunPt, 32

; G8RTOS_Start
;	Sets the first thread to be the currently running thread
;	Starts the currently running thread by setting Link Register to tcb's Program Counter
G8RTOS_Start:

	.asmfunc

	CPSID I

	LDR R0, RunningPtr 	; currently running thread

	LDR R1, [R0] 		; R1=value of RunPt

	LDR SP, [R1] 		; new thread SP; SP=RunPt->sp

	POP {R4-R11} 		; restore regs r4-r11

	POP {R0-R3} 		; restore regs r0-r3, r12

	POP {R12}

	ADD SP, SP, #4 		; discard LR from initial stack

	POP {LR} 				; start location

	ADD SP, SP, #4 		; discard PSR

	CPSIE I				; enable interrupts at processor level

	BX LR				; start first thread


	.endasmfunc

; PendSV_Handler
; - Performs a context switch in G8RTOS
; 	- Saves remaining registers into thread stack
;	- Saves current stack pointer to tcb
;	- Calls G8RTOS_Scheduler to get new tcb
;	- Set stack pointer to new stack pointer from new tcb
;	- Pops registers from thread stack
PendSV_Handler:

	.asmfunc
	; put your assembly code here!


	CPSID I 		; Disable Interrupts, to prevent interrupts during switch

	PUSH {R4-R11} 	; save remaining registers


	LDR R0, RunningPtr	; R0 = pointer to RunPt, old thread

	LDR R1, [R0] 		; R1 = RunPt
						; R0 holds the address of the global variable RunPt
						; [R0] dereferences it
						; R1 = load value stored at the address R0
						; value stored in RunPt is pointer to current thread's tcb

	STR SP, [R1]		; Save SP into TCB
						; Stores the current CPU stack pointer register into memory address
						; OF r1 + 0
						; first address of TCB is SP
						; with +1 offset it is prev pointer
						; with +2 offset it is the next pointer


	PUSH {LR}

	BL G8RTOS_Scheduler	; R1 = RunPt->next
						; R1 = pointer to TCB sp plus offset of 4 which is next pointer
						; LDR R1, [R1,#4]
	POP {LR}

	LDR R0, RunningPtr
	LDR R1, [R0]



	LDR SP, [R1]		; new thread SP; SP = RunPt->sp


	POP {R4-R11}		; restore regs r4-r11

	CPSIE I 			; tasks run with interrupts enabled
						; enable interrupts

	BX LR				; restores R0-R3,R12,LR,PC,PSR

	.endasmfunc

	.align
	.end
