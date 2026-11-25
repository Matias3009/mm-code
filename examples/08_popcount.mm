# Number of 1 bits in 1000000 (0b11110100001001000000 -> 7)
res n 500
res c 501
res t 502

mov [n] $1000000
mov [c] $0
tag loop
cmp [n] $0
je done
mov [t] [n]
and [t] $1
add [c] [t]
shr [n] $1
jmp loop
tag done

mov [arg0] [c]
cll print
