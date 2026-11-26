# Prints the first 20 Fibonacci numbers
res a 500
res b 501
res t 502
res i 503

mov [a] $0
mov [b] $1
mov [i] $0
tag loop
cmp [i] $20
jge done
mov [arg0] [a]
cll print
mov [t] [a]         # t = a + b
add [t] [b]
mov [a] [b]
mov [b] [t]
add [i] $1
jmp loop
tag done
