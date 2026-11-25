# Fills an array with i*i using a pointer and indirect writes, then dumps it
res p   500         # pointer
res i   501
res sq  502
res arr 600         # array start

mov [p] $[arr]      # p = address of arr   ($[name] = address as a value)
mov [i] $0
tag loop
cmp [i] $10
jge done
mov [sq] [i]
mul [sq] [i]
mov *[p] [sq]       # memory[p] = sq
add [p] $1
add [i] $1
jmp loop
tag done

mov [arg0] $[arr]   # cll dump: prints memory[arg0 .. arg0+arg1-1]
mov [arg1] $10
cll dump
