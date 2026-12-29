.section .vec,"ax"
.global _start
.align 4
_start: j 1f
.align 4
lsp: .word 0x63fffff0
lmain: .word main
.align 4
1: l32r a1, lsp
 movi a2, 0x20
 wsr a2, ps
 rsync
 l32r a0, lmain
 callx0 a0
 movi a3, 0
 movi a2, 1
 simcall
2: j 2b
.global sim_write
.section .text.sim_write,"ax"
.align 4
sim_write: mov a5, a3
 mov a4, a2
 movi a3, 1
 movi a2, 4
 simcall
 ret
