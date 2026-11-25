# Collatz steps for 27 (= 111)
res n     500
res steps 501
res t     502

mov [n] $27
mov [steps] $0
tag loop
cmp [n] $1
je done
mov [t] [n]         # even?  (n & 1) == 0
and [t] $1
cmp [t] $0
je even
mul [n] $3          # odd: n = 3n + 1
add [n] $1
jmp next
tag even
shr [n] $1          # even: n = n / 2
tag next
add [steps] $1
jmp loop
tag done

mov [arg0] [steps]
cll print
