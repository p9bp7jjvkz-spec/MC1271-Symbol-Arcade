 .intel_syntax noprefix
.text
.globl arcade_rng
.p2align 4
arcade_rng:
  mov eax, [rcx]
  mov edx, eax
  shl edx, 13
  xor eax, edx
  mov edx, eax
  shr edx, 17
  xor eax, edx
  mov edx, eax
  shl edx, 5
  xor eax, edx
  mov [rcx], eax
  ret
.globl arcade_overlap
.p2align 4
arcade_overlap:
  cmp ecx, r9d
  jge .no
  cmp edx, r8d
  jle .no
  mov eax, 1
  ret
.no:
  xor eax, eax
  ret
